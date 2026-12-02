// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// highlight_cpp(): one style character per byte.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Code_Editor.H>

#include <string>

namespace {
// The style of the first byte of word in text.
char style_of(const std::string &text, const std::string &word)
{
    const std::string s = FLTKRetro::highlight_cpp(text);
    const size_t at = text.find(word);
    return at == std::string::npos ? '?' : s[at];
}
} // namespace

RETRO_TEST(highlight, cpp)
{
    const std::string code = "#include <x.h>\n"
                             "int main() { // note\n"
                             "  return 42 + f(\"hi\"); /* block\n"
                             "  */ }\n";
    const std::string s = FLTKRetro::highlight_cpp(code);
    CHECK(s.size() == code.size());
    CHECK(style_of(code, "#include") == FLTKRetro::STYLE_PREPROC);
    CHECK(style_of(code, "int") == FLTKRetro::STYLE_KEYWORD);
    CHECK(style_of(code, "main") == FLTKRetro::STYLE_TEXT);
    CHECK(style_of(code, "// note") == FLTKRetro::STYLE_COMMENT);
    CHECK(style_of(code, "return") == FLTKRetro::STYLE_KEYWORD);
    CHECK(style_of(code, "42") == FLTKRetro::STYLE_NUMBER);
    CHECK(style_of(code, "\"hi\"") == FLTKRetro::STYLE_STRING);
    CHECK(style_of(code, "/* block") == FLTKRetro::STYLE_COMMENT);
    CHECK(s[code.find("*/ }")] == FLTKRetro::STYLE_COMMENT);   // a comment over two lines
    CHECK(s[code.rfind('}')] == FLTKRetro::STYLE_TEXT);
    CHECK(FLTKRetro::highlight_cpp("").empty());
    CHECK(style_of("x = 'a';", "'a'") == FLTKRetro::STYLE_STRING);
    CHECK(style_of("int returned;", "returned") == FLTKRetro::STYLE_TEXT);   // whole words only
}
