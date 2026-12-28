#include "file_name.h"

#include <doctest/doctest.h>

#include <string>

using namespace eclipse::platform;

TEST_CASE("File name check allows normal names")
{
    for (const char* name : {
             "settings.txt", "FrostPeaks/manifest.json", "a/b/c/d.txt", "no_extension",
             "My save 1.sav", "archive.tar.gz", ".hidden", "Fr\xC3\xB6st/\xE5\x86\xB0.txt"}) {
        CAPTURE(name);
        CHECK(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check allows an empty name for the folder itself")
{
    CHECK(checkFileName("").hasValue());
}

TEST_CASE("File name check refuses names that lead outside the folder")
{
    for (const char* name : {
             "..", ".", "../escape.txt", "../../escape.txt", "mods/../../escape.txt", "mods/..",
             "./settings.txt", "/etc/passwd", "C:/Windows/file.txt", "C:file.txt",
             "..\\escape.txt", "\\\\server\\file.txt"}) {
        CAPTURE(name);
        CHECK_FALSE(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check refuses empty parts")
{
    for (const char* name : {"/", "/a", "a/", "a//b"}) {
        CAPTURE(name);
        CHECK_FALSE(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check refuses characters that Windows does not allow")
{
    for (const char character : std::string("\\:<>\"|?*\n\t\x01\x1F") + '\0') {
        const std::string name = std::string("a") + character + "b";
        CAPTURE(static_cast<int>(character));
        CHECK_FALSE(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check refuses parts that end with a space or a dot")
{
    for (const char* name : {"a.txt.", "a.txt ", "folder./a.txt", "folder /a.txt",
                             "...", " "}) {
        CAPTURE(name);
        CHECK_FALSE(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check refuses Windows device names")
{
    for (const char* name : {
             "CON", "prn", "Aux", "NUL", "COM1", "com9", "LPT1", "lpt9", "nul.txt",
             "NUL.tar.gz", "nul .txt", "mods/con/a.txt"}) {
        CAPTURE(name);
        CHECK_FALSE(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check refuses names of unfinished files")
{
    CHECK_FALSE(checkFileName("quick.sav.tmp").hasValue());
    CHECK_FALSE(checkFileName("folder/quick.TMP").hasValue());
}

TEST_CASE("File name check allows names that only look similar to a refused one")
{
    for (const char* name : {
             "..a", "a..b", "...a", "CONfig.txt", "console", "COM10", "COM0", "com", "LPT",
             "my.con", "null.txt", "a.tmpl", "tmp"}) {
        CAPTURE(name);
        CHECK(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check says which name is wrong and why")
{
    const auto result = checkFileName("../../escape.txt");
    REQUIRE_FALSE(result.hasValue());
    CHECK(result.error().message
        == "Not a valid file name: ../../escape.txt (it cannot use . or .. as a folder)");
}
