// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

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
             "NUL.tar.gz", "nul .txt", "mods/con/a.txt", "CONIN$", "conout$.txt",
             "COM\xC2\xB9", "lpt\xC2\xB2.txt", "com\xC2\xB3"}) {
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
             "my.con", "null.txt", "a.tmpl", "tmp", "conin", "COM\xC2\xB4", "COM1\xC2\xB9"}) {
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

TEST_CASE("File name check allows letters of every length in UTF-8")
{
    // Two, three and four bytes: the letter o with dots, a Chinese character and an emoji
    for (const char* name : {"\xC3\xB6.txt", "\xE5\x86\xB0.txt", "\xF0\x9F\x90\x89.txt"}) {
        CAPTURE(name);
        CHECK(checkFileName(name).hasValue());
    }
}

TEST_CASE("File name check refuses broken UTF-8")
{
    for (const char* name : {
             "save\xFF.sav",             // never used in UTF-8
             "a\xC3", "a\xE5\x86", "a\xF0\x9F\x90", // cut off
             "\xC3/a.txt",               // cut off by the slash
             "\x80.txt",                 // starts in the middle of a character
             "\xC0\xAF",                 // a slash written with too many bytes
             "\xE0\x80\xAF", "\xF0\x80\x80\xAF",
             "\xED\xA0\x80",             // half of a pair from UTF-16
             "\xF4\x90\x80\x80", "\xF8\x88\x80\x80\x80"}) { // after the end of Unicode
        const auto result = checkFileName(name);
        REQUIRE_FALSE(result.hasValue());
        CHECK(result.error().message.ends_with("(it is not valid UTF-8 text)"));
    }

    CHECK(checkFileName("save\xFF.sav").error().message
        == "Not a valid file name: save?.sav (it is not valid UTF-8 text)");
}

TEST_CASE("File name check refuses names that are too long")
{
    const std::string part(100, 'a');
    CHECK(checkFileName(part).hasValue());
    CHECK_FALSE(checkFileName(part + "a").hasValue());
    CHECK_FALSE(checkFileName("folder/" + part + "a/b.txt").hasValue());

    const std::string name = part + "/" + std::string(79, 'b');
    REQUIRE(name.size() == 180);
    CHECK(checkFileName(name).hasValue());
    CHECK_FALSE(checkFileName(name + "b").hasValue());

    // The limit is in bytes, and this letter has two
    std::string letters;
    for (int i = 0; i < 51; ++i) {
        letters += "\xC3\xB6";
    }
    CHECK_FALSE(checkFileName(letters).hasValue());
}
