#include <eclipse/platform/window.h>

#include <algorithm>

namespace eclipse::platform {

    namespace {

        class PlaceholderWindow final : public Window {
        public:
            explicit PlaceholderWindow(const WindowSettings& settings) : m_settings(settings) {}

            void processEvents() override {}
            bool closeRequested() const override {  return false;  }
            void swapBuffers() override {}

            Size sizeInPixels() const override {  return m_settings.resolution;  }

            WindowMode mode() const override {  return m_settings.mode;  }

            Result<void> setMode(WindowMode mode) override
            {
                m_settings.mode = mode;
                return {};
            }

            std::vector<Size> availableResolutions() const override
            {
                return {{1280, 720}, {1920, 1080}, {2560, 1440}};
            }

            Result<void> setResolution(Size resolution) override
            {
                const std::vector<Size> available = availableResolutions();
                if (std::find(available.begin(), available.end(), resolution) == available.end())
                    return Error{"The display does not support this resolution"};
                
                m_settings.resolution = resolution;
                return {};
            }

            bool vsync() const override {  return m_settings.vsync;  }

            Result<void> setVsync(bool enabled) override
            {
                m_settings.vsync = enabled;
                return {};
            }

            GlLoader glLoader() const override {  return nullptr;  }

        private:
            WindowSettings m_settings;
        };
    } // namespace

    Result<std::unique_ptr<Window>> createPlaceholderWindow(const WindowSettings& settings)
    {
        if (settings.resolution.width <= 0 
        || settings.resolution.height <= 0) {
            return Error{"Window resolution must be positive"};
        }
        return std::unique_ptr<Window>(
            std::make_unique<PlaceholderWindow>(settings)
        );
    }
} // namespace eclipse::platform