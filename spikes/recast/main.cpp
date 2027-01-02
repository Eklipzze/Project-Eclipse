// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

// Spike for #100: do Recast and Detour find paths, also between cells? Never merged

#include <eclipse/core/bounds.h>
#include <eclipse/core/math.h>
#include <eclipse/core/memory.h>
#include <eclipse/core/random.h>

#include <DetourAlloc.h>
#include <DetourCommon.h>
#include <DetourNavMesh.h>
#include <DetourNavMeshBuilder.h>
#include <DetourNavMeshQuery.h>
#include <Recast.h>
#include <RecastAlloc.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

using namespace eclipse::core;

namespace {

    constexpr float kCellSize = 64.0f;

    bool g_failed = false;

    void check(bool condition, const char* text)
    {
        std::printf("%s  %s\n", condition ? "ok    " : "FAILED", text);
        g_failed = g_failed || !condition;
    }

    template <typename Function>
    double milliseconds(Function function)
    {
        const auto start = std::chrono::steady_clock::now();
        function();
        return std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
    }

    // --- Memory ---------------------------------------------------------------------------
    // Like Jolt, both free memory without telling its size, so it is stored in front

    constexpr std::size_t kHeaderSize = alignof(std::max_align_t);

    void* take(std::size_t size)
    {
        size += kHeaderSize;
        auto* start = static_cast<std::byte*>(
            memory(MemoryCategory::Navigation).allocate(size, kHeaderSize));
        std::memcpy(start, &size, sizeof(size));
        return start + kHeaderSize;
    }

    void giveBack(void* place)
    {
        if (place == nullptr) {
            return;
        }
        auto* start = static_cast<std::byte*>(place) - kHeaderSize;
        std::size_t size = 0;
        std::memcpy(&size, start, sizeof(size));
        memory(MemoryCategory::Navigation).deallocate(start, size, kHeaderSize);
    }

    
    // --- The world ------------------------------------------------------------------------
    // Hills, with boxes as walls and houses. It starts at (0, 0) and goes to the right (+X) and
    // backward (+Z)

    struct World {
        int cells = 1; // in X
        int rows = 1;  // in Z
        std::vector<Box> boxes;
    };

    float groundHeight(float x, float z)
    {
        return 2.0f * std::sin(x * 0.08f) * std::cos(z * 0.06f);
    }

    struct Triangles {
        std::vector<glm::vec3> corners;
        std::vector<int> indices; // three for each triangle, counterclockwise from outside

        void addQuad(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                     const glm::vec3& d)
        {
            const int first = static_cast<int>(corners.size());
            corners.insert(corners.end(), {a, b, c, d});
            for (const int offset : {0, 1, 2, 0, 2, 3}) {
                indices.push_back(first + offset);
            }
        }
    };

    // The ground between two corners, and all the boxes
    Triangles createTriangles(const World& world, int minX, int minZ, int maxX, int maxZ)
    {
        const auto ground = [](int x, int z) {
            const glm::vec3 place(x, 0.0f, z);
            return glm::vec3(place.x, groundHeight(place.x, place.z), place.z);
        };

        Triangles result;
        for (int z = minZ; z < maxZ; ++z) {
            for (int x = minX; x < maxX; ++x) {
                result.addQuad(ground(x, z), ground(x, z + 1), ground(x + 1, z + 1),
                               ground(x + 1, z));
            }
        }
        for (const Box& box : world.boxes) {
            const glm::vec3 a = box.lowest;
            const glm::vec3 b = box.highest;
            result.addQuad({a.x, b.y, a.z}, {a.x, b.y, b.z}, {b.x, b.y, b.z}, {b.x, b.y, a.z});
            result.addQuad({a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z});
            result.addQuad({b.x, a.y, a.z}, {a.x, a.y, a.z}, {a.x, b.y, a.z}, {b.x, b.y, a.z});
            result.addQuad({b.x, a.y, b.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z});
            result.addQuad({a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}, {a.x, b.y, a.z});
        }
        return result;
    }

    
    // --- Recast: from triangles to a tile ---------------------------------------------------

    // Recast first turns the triangles into small blocks. All sizes below are in these blocks
    constexpr float kBlockWidth = 0.25f;
    constexpr float kBlockHeight = 0.1f;
    constexpr int kTileBlocks = 256;  // 64 m
    constexpr int kAgentRadius = 2;   // 0.5 m
    constexpr int kAgentHeight = 18;  // 1.8 m
    constexpr int kAgentClimb = 4;    // 0.4 m, the same as Jolt's character
    constexpr float kAgentSlope = 50.0f;

    // Recast also needs the ground around the tile, or the tile ends too early at its borders
    constexpr int kBorderBlocks = kAgentRadius + 3;
    constexpr int kBorderMeters = 2; // rounded up

    // Recast reports problems here
    class Context : public rcContext {
        void doLog(rcLogCategory category, const char* message, int) override
        {
            if (category != RC_LOG_PROGRESS) {
                std::printf("Recast: %s\n", message);
            }
        }
    };

    template <typename Type, void (*kFree)(Type*)>
    struct Free {
        void operator()(Type* thing) const { kFree(thing); }
    };
    template <typename Type, void (*kFree)(Type*)>
    using Owned = std::unique_ptr<Type, Free<Type, kFree>>;

    struct Tile {
        unsigned char* data = nullptr; // from Detour's allocator. The navmesh frees it
        int size = 0;
    };

    enum class Around { Included, Missing }; // the ground of the cells around this one

    // Returns an empty tile if it didn't work
    Tile createTile(const World& world, int cellX, int cellZ, Around around = Around::Included)
    {
        const int border = around == Around::Included ? kBorderMeters : 0;
        const int cell = static_cast<int>(kCellSize);
        const Triangles triangles = createTriangles(
            world, std::max(cellX * cell - border, 0), std::max(cellZ * cell - border, 0),
            std::min((cellX + 1) * cell + border, world.cells * cell),
            std::min((cellZ + 1) * cell + border, world.rows * cell));
        const float* corners = &triangles.corners.front().x;
        const int cornerCount = static_cast<int>(triangles.corners.size());
        const int count = static_cast<int>(triangles.indices.size()) / 3;

        const float borderSize = static_cast<float>(kBorderBlocks) * kBlockWidth;
        const int blocks = kTileBlocks + kBorderBlocks * 2;
        const glm::vec3 cellMin(static_cast<float>(cellX) * kCellSize, -10.0f,
                                static_cast<float>(cellZ) * kCellSize);
        const glm::vec3 min = cellMin - glm::vec3(borderSize, 0.0f, borderSize);
        const glm::vec3 max =
            cellMin + glm::vec3(kCellSize + borderSize, 40.0f, kCellSize + borderSize);

        // Turn the triangles into blocks, and keep the ones that somebody can stand on
        Context context;
        std::vector<unsigned char> areas(static_cast<std::size_t>(count), RC_NULL_AREA);
        rcMarkWalkableTriangles(&context, kAgentSlope, corners, cornerCount,
                                triangles.indices.data(), count, areas.data());
        const Owned<rcHeightfield, rcFreeHeightField> solid(rcAllocHeightfield());
        if (!rcCreateHeightfield(&context, *solid, blocks, blocks, &min.x, &max.x, kBlockWidth,
                                 kBlockHeight)
            || !rcRasterizeTriangles(&context, corners, cornerCount, triangles.indices.data(),
                                     areas.data(), count, *solid, kAgentClimb)) {
            return {};
        }
        rcFilterLowHangingWalkableObstacles(&context, kAgentClimb, *solid);
        rcFilterLedgeSpans(&context, kAgentHeight, kAgentClimb, *solid);
        rcFilterWalkableLowHeightSpans(&context, kAgentHeight, *solid);

        // Keep away from walls, and split the rest into regions
        const Owned<rcCompactHeightfield, rcFreeCompactHeightfield> open(
            rcAllocCompactHeightfield());
        if (!rcBuildCompactHeightfield(&context, kAgentHeight, kAgentClimb, *solid, *open)
            || !rcErodeWalkableArea(&context, kAgentRadius, *open)
            || !rcBuildDistanceField(&context, *open)
            || !rcBuildRegions(&context, *open, kBorderBlocks, 64, 400)) {
            return {};
        }

        // Turn the regions into polygons, and add the heights inside of them
        const Owned<rcContourSet, rcFreeContourSet> outlines(rcAllocContourSet());
        const Owned<rcPolyMesh, rcFreePolyMesh> polygons(rcAllocPolyMesh());
        const Owned<rcPolyMeshDetail, rcFreePolyMeshDetail> heights(rcAllocPolyMeshDetail());
        if (!rcBuildContours(&context, *open, 1.3f, 48, *outlines)
            || !rcBuildPolyMesh(&context, *outlines, DT_VERTS_PER_POLYGON, *polygons)
            || !rcBuildPolyMeshDetail(&context, *polygons, *open, 1.5f, 0.1f, *heights)) {
            return {};
        }

        // They start with no flags, and Detour ignores polygons without any
        std::fill_n(polygons->flags, polygons->npolys, static_cast<unsigned short>(1));

        dtNavMeshCreateParams params{};
        params.verts = polygons->verts;
        params.vertCount = polygons->nverts;
        params.polys = polygons->polys;
        params.polyAreas = polygons->areas;
        params.polyFlags = polygons->flags;
        params.polyCount = polygons->npolys;
        params.nvp = polygons->nvp;
        params.detailMeshes = heights->meshes;
        params.detailVerts = heights->verts;
        params.detailVertsCount = heights->nverts;
        params.detailTris = heights->tris;
        params.detailTriCount = heights->ntris;
        params.walkableHeight = static_cast<float>(kAgentHeight) * kBlockHeight;
        params.walkableRadius = static_cast<float>(kAgentRadius) * kBlockWidth;
        params.walkableClimb = static_cast<float>(kAgentClimb) * kBlockHeight;
        params.tileX = cellX;
        params.tileY = cellZ;
        dtVcopy(params.bmin, polygons->bmin);
        dtVcopy(params.bmax, polygons->bmax);
        params.cs = kBlockWidth;
        params.ch = kBlockHeight;
        params.buildBvTree = true;

        Tile tile;
        if (!dtCreateNavMeshData(&params, &tile.data, &tile.size)) {
            return {};
        }
        return tile;
    }

    
    // --- Detour: finding paths --------------------------------------------------------------

    constexpr int kMostNodes = 2048; // how far one search can go

    enum class Found { Nothing, Part, All };

    struct Path {
        Found found = Found::Nothing;
        bool gaveUp = false; // the search reached its limit
        std::vector<glm::vec3> corners;

        float length() const
        {
            float sum = 0.0f;
            for (std::size_t i = 1; i < corners.size(); ++i) {
                sum += glm::distance(corners[i - 1], corners[i]);
            }
            return sum;
        }

        // Where it crosses a line that goes from front to back. Negative if it doesn't
        float crossing(float x) const
        {
            for (std::size_t i = 1; i < corners.size(); ++i) {
                const glm::vec3& a = corners[i - 1];
                const glm::vec3& b = corners[i];
                if (a.x < x && b.x >= x) {
                    return glm::mix(a.z, b.z, (x - a.x) / (b.x - a.x));
                }
            }
            return -1.0f;
        }
    };

    class Navigation {
    public:
        Navigation()
        {
            dtNavMeshParams params{};
            params.tileWidth = kCellSize;
            params.tileHeight = kCellSize;
            params.maxTiles = 128; // loaded at the same time
            params.maxPolys = 4096; // in each tile
            m_ready = dtStatusSucceed(m_mesh->init(&params))
                      && dtStatusSucceed(m_query->init(m_mesh.get(), kMostNodes));
        }

        bool ready() const { return m_ready; }

        bool add(const Tile& tile)
        {
            return tile.data != nullptr
                   && dtStatusSucceed(m_mesh->addTile(tile.data, tile.size, DT_TILE_FREE_DATA, 0,
                                                      nullptr));
        }

        bool remove(int cellX, int cellZ)
        {
            return dtStatusSucceed(
                m_mesh->removeTile(m_mesh->getTileRefAt(cellX, cellZ, 0), nullptr, nullptr));
        }

        bool knows(dtPolyRef polygon) const { return m_mesh->isValidPolyRef(polygon); }

        // The polygon at a place on the ground, or 0. Moves the place onto it
        dtPolyRef polygonAt(glm::vec3& place) const
        {
            const glm::vec3 reach(1.0f, 4.0f, 1.0f);
            const glm::vec3 center = place;
            dtPolyRef polygon = 0;
            m_query->findNearestPoly(&center.x, &reach.x, &m_filter, &polygon, &place.x);
            return polygon;
        }

        Path findPath(glm::vec3 from, glm::vec3 to) const
        {
            constexpr int kMost = 512;
            const dtPolyRef start = polygonAt(from);
            const dtPolyRef goal = polygonAt(to);
            if (start == 0 || goal == 0) {
                return {};
            }

            // First the polygons, and then the corners of the shortest way through them
            std::vector<dtPolyRef> polygons(kMost);
            int polygonCount = 0;
            const dtStatus status = m_query->findPath(start, goal, &from.x, &to.x, &m_filter,
                                                      polygons.data(), &polygonCount, kMost);
            if (dtStatusFailed(status) || polygonCount == 0) {
                return {};
            }

            // If it only found a part, then go to the place that is the closest to the goal
            Path path;
            path.found = polygons[static_cast<std::size_t>(polygonCount) - 1] == goal ? Found::All
                                                                                      : Found::Part;
            path.gaveUp = dtStatusDetail(status, DT_OUT_OF_NODES);
            glm::vec3 end = to;
            if (path.found == Found::Part) {
                m_query->closestPointOnPoly(polygons[static_cast<std::size_t>(polygonCount) - 1],
                                            &to.x, &end.x, nullptr);
            }

            path.corners.resize(kMost);
            int cornerCount = 0;
            m_query->findStraightPath(&from.x, &end.x, polygons.data(), polygonCount,
                                      &path.corners.front().x, nullptr, nullptr, &cornerCount,
                                      kMost);
            path.corners.resize(static_cast<std::size_t>(cornerCount));
            return path;
        }

    private:
        Owned<dtNavMesh, dtFreeNavMesh> m_mesh{dtAllocNavMesh()};
        Owned<dtNavMeshQuery, dtFreeNavMeshQuery> m_query{dtAllocNavMeshQuery()};
        dtQueryFilter m_filter;
        bool m_ready = false;
    };

    
    glm::vec3 onGround(float x, float z)
    {
        return {x, groundHeight(x, z), z};
    }

    void checkPaths()
    {
        // Three cells in a row, with a wall in the first. Only its end at the back is open
        World world;
        world.cells = 3;
        world.boxes.push_back({{30.0f, -5.0f, 0.0f}, {31.0f, 5.0f, 50.0f}});

        const glm::vec3 start = onGround(10.0f, 10.0f);
        const glm::vec3 behindWall = onGround(50.0f, 10.0f);
        glm::vec3 inSecond = onGround(100.0f, 30.0f);
        const glm::vec3 inThird = onGround(160.0f, 30.0f);

        Navigation navigation;
        check(navigation.ready(), "the navmesh is created");

        check(navigation.add(createTile(world, 0, 0)), "the first cell is added");
        Path path = navigation.findPath(start, behindWall);
        check(path.found == Found::All, "a path is found in it");
        check(path.crossing(30.5f) > 50.0f, "and it goes around the wall");
        std::printf("        %.2f m, and %.2f m in a straight line\n", path.length(),
                    glm::distance(start, behindWall));

        check(navigation.add(createTile(world, 1, 0)), "the second cell is added");
        path = navigation.findPath(start, inSecond);
        check(path.found == Found::All && path.crossing(kCellSize) >= 0.0f,
              "a path goes from the first into the second");
        std::printf("        %.2f m, with %zu corners\n", path.length(), path.corners.size());

        check(navigation.add(createTile(world, 2, 0)), "the third cell is added");
        check(navigation.findPath(start, inThird).found == Found::All,
              "a path goes through all three");

        const dtPolyRef old = navigation.polygonAt(inSecond);
        check(navigation.remove(1, 0), "the second cell is removed");
        check(navigation.findPath(start, inSecond).found == Found::Nothing,
              "there is no path into it anymore");
        path = navigation.findPath(start, inThird);
        check(path.found == Found::Part, "and the path into the third is only a part");
        std::printf("        it ends at x = %.2f\n", path.corners.back().x);
        check(!navigation.knows(old), "an old polygon of it is refused");

        check(navigation.add(createTile(world, 1, 0)), "the second cell is added again");
        check(navigation.findPath(start, inThird).found == Found::All, "the path is back");
        check(!navigation.knows(old), "and the old polygon is still refused");

        // The same again, but each cell only knows its own ground
        Navigation alone;
        check(alone.add(createTile(world, 0, 0, Around::Missing))
                  && alone.add(createTile(world, 1, 0, Around::Missing)),
              "two cells are made without the ground around them");
        check(alone.findPath(start, inSecond).found != Found::All,
              "and no path goes from one into the other");
    }

    
    // --- Speed ------------------------------------------------------------------------------

    void measure()
    {
        constexpr int kSide = 5;
        constexpr int kPaths = 1000;

        World world;
        world.cells = kSide;
        world.rows = kSide;
        const float size = kCellSize * static_cast<float>(kSide);
        Random random(1);
        for (int i = 0; i < kSide * kSide * 40; ++i) { // 40 houses, trees and walls in each cell
            const float x = random.fraction() * size;
            const float z = random.fraction() * size;
            const float width = random.fraction() * 6.0f + 0.5f;
            const float depth = random.fraction() * 6.0f + 0.5f;
            world.boxes.push_back({{x, -5.0f, z}, {x + width, 6.0f, z + depth}});
        }

        const CountedMemory& used = memory(MemoryCategory::Navigation);
        Navigation navigation;
        const std::size_t before = used.current();
        std::vector<double> builds;
        std::vector<double> adds;
        for (int i = 0; i < kSide * kSide; ++i) {
            Tile tile;
            bool added = false;
            builds.push_back(milliseconds([&] { tile = createTile(world, i % kSide, i / kSide); }));
            adds.push_back(milliseconds([&] { added = navigation.add(tile); }));
            if (!added) {
                check(false, "a cell with many boxes is added");
            }
        }
        const std::size_t tiles = used.current() - before;

        std::vector<double> times;
        int all = 0;
        int inBox = 0;
        int gaveUp = 0;
        for (int i = 0; i < kPaths; ++i) {
            const float x = random.fraction() * size;
            const float z = random.fraction() * size;
            const glm::vec3 from = onGround(x, z);
            const float goalX = random.fraction() * size;
            const float goalZ = random.fraction() * size;
            const glm::vec3 to = onGround(goalX, goalZ);
            Path path;
            const double time = milliseconds([&] { path = navigation.findPath(from, to); });
            if (path.found == Found::Nothing) {
                continue; // nobody can stand at one of the two places
            }
            times.push_back(time);
            gaveUp += path.gaveUp ? 1 : 0;
            if (path.found == Found::All) {
                ++all;
            } else if (std::any_of(world.boxes.begin(), world.boxes.end(), [&](const Box& box) {
                           return box.contains(from) || box.contains(to);
                       })) {
                ++inBox;
            }
        }
        std::sort(builds.begin(), builds.end());
        std::sort(adds.begin(), adds.end());
        std::sort(times.begin(), times.end());

        std::printf("making one cell: %.1f ms (slowest %.1f ms)\n", builds[builds.size() / 2],
                    builds.back());
        std::printf("adding one cell: %.3f ms (slowest %.3f ms)\n", adds[adds.size() / 2],
                    adds.back());
        std::printf("one path: %.3f ms (slowest %.3f ms)\n", times[times.size() / 2], times.back());
        std::printf("%zu paths: %d complete, %d start or end inside of a box, %d others\n",
                    times.size(), all, inBox, static_cast<int>(times.size()) - all - inBox);
        std::printf("%d of them gave up at the limit of %d nodes\n", gaveUp, kMostNodes);
        std::printf("memory: %zu KB for each cell, %zu KB for the rest, %zu KB at most\n",
                    tiles / (kSide * kSide) / 1024, before / 1024, used.highest() / 1024);
    }
} // namespace

int main()
{
    // Before anything else of them
    rcAllocSetCustom([](std::size_t size, rcAllocHint) { return take(size); }, giveBack);
    dtAllocSetCustom([](std::size_t size, dtAllocHint) { return take(size); }, giveBack);

    checkPaths();
    measure();

    const CountedMemory& used = memory(MemoryCategory::Navigation);
    check(used.highest() > 0, "the memory is counted in our category");
    check(used.current() == 0, "and all of it is freed");
    return g_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}