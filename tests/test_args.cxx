// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Command line parsing: standard options, own options, --help / --version,
// and usage errors.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>

#include <cstdio>
#include <string>
#include <vector>

namespace {
FLTKRetro::App_Info info() { return {"tool", "Tool", "1.2.3", "A test tool."}; }

// Runs parse() over words; out and err collect what was printed.
int run(FLTKRetro::Args &a, std::vector<std::string> words, std::string *out = nullptr, std::string *err = nullptr)
{
    words.insert(words.begin(), "tool");
    std::vector<char *> argv;
    for (std::string &w : words) {
        argv.push_back(w.data());
    }
    argv.push_back(nullptr);
    FILE *o = std::tmpfile(), *e = std::tmpfile();
    const int rc = a.parse(static_cast<int>(words.size()), argv.data(), o, e);
    auto slurp = [](FILE *f) {
        std::string s;
        std::rewind(f);
        for (int c; (c = std::fgetc(f)) != EOF;) {
            s += static_cast<char>(c);
        }
        std::fclose(f);
        return s;
    };
    const std::string so = slurp(o), se = slurp(e);
    if (out) {
        *out = so;
    }
    if (err) {
        *err = se;
    }
    return rc;
}

RETRO_TEST(args, size)
{
    int w = 0, h = 0;
    CHECK(FLTKRetro::parse_size("1280x800", &w, &h) && w == 1280 && h == 800);
    CHECK(FLTKRetro::parse_size("1x1", &w, &h) && w == 1 && h == 1);
    const char *bad[] = {"", "1280", "x800", "1280x", "0x10", "10x0", "-5x10", "12x34x5", "axb", "99999x10", "10 x 10"};
    for (const char *s : bad) {
        CHECK(!FLTKRetro::parse_size(s, &w, &h));
    }
}

RETRO_TEST(args, font_size)
{
    int n = 0;
    CHECK(FLTKRetro::parse_font_size("16", &n) && n == 16);
    CHECK(FLTKRetro::parse_font_size("6", &n) && n == 6);
    CHECK(FLTKRetro::parse_font_size("64", &n) && n == 64);
    const char *bad[] = {"", "5", "65", "-16", "16px", "1.5", " 16", "abc"};
    for (const char *s : bad) {
        CHECK(!FLTKRetro::parse_font_size(s, &n));
    }
}

RETRO_TEST(args, font_options)
{
    std::string err;
    FLTKRetro::Args a(info());
    CHECK(run(a, {"--font", "vga9x16", "--font-size", "32"}) == -1);
    CHECK(a.font == "vga9x16" && a.font_size == 32);
    FLTKRetro::Args b(info());
    CHECK(run(b, {"-f", "courier"}) == -1);
    CHECK(b.font == "courier" && b.font_size == 0);   // 0: the face's own size
    FLTKRetro::Args c(info());
    CHECK(run(c, {"--font", "comic"}, nullptr, &err) == 1 && err.find("comic") != std::string::npos);
    FLTKRetro::Args d(info());
    CHECK(run(d, {"--font-size", "200"}, nullptr, &err) == 1 && err.find("--font-size") != std::string::npos);

    // Sizes that would blur an IBM face are a usage error that lists the sharp ones.
    FLTKRetro::Args e(info());
    CHECK(run(e, {"--font-size", "24"}, nullptr, &err) == 1);   // the default face, vga8x16
    CHECK(err.find("16, 32, 48, 64") != std::string::npos);
    FLTKRetro::Args g(info());
    CHECK(run(g, {"--font", "vga9x8", "--font-size", "24"}) == -1 && g.font_size == 24);
    FLTKRetro::Args h(info());
    CHECK(run(h, {"--font", "courier", "--font-size", "15"}) == -1 && h.font_size == 15);
}

RETRO_TEST(args, standard)
{
    FLTKRetro::Args a(info());
    CHECK(run(a, {"--scheme", "turbo", "--size", "800x600", "--layout", "cols(a, b)"}) == -1);
    CHECK(a.scheme == "turbo" && a.width == 800 && a.height == 600 && a.layout == "cols(a, b)");

    FLTKRetro::Args b(info());
    CHECK(run(b, {}) == -1);
    CHECK(b.scheme.empty() && b.width == 0 && b.height == 0 && b.layout.empty());
}

RETRO_TEST(args, own)
{
    FLTKRetro::Args a(info());
    a.flag("tour", 't', "tour", "Open every view");
    a.option("mode", 'm', "mode", "MODE", "Run mode", {"fast", "slow"});
    a.positional("file", "FILE", "A file to open");
    CHECK(run(a, {"-t", "--mode", "slow", "main.cpp"}) == -1);
    CHECK(a.has("tour") && a.get("mode") == "slow" && a.get("file") == "main.cpp");
    CHECK(!a.has("nothing") && a.get("nothing", "x") == "x");

    FLTKRetro::Args b(info());
    b.flag("tour", 't', "tour", "Open every view");
    b.option("mode", 'm', "mode", "MODE", "Run mode", {"fast", "slow"});
    std::string err;
    CHECK(run(b, {"--mode", "medium"}, nullptr, &err) == 1);
    CHECK(!err.empty());
}

RETRO_TEST(args, layout_example)
{
    // Help text only: the dialogs and --help output are checked by hand.
    using FLTKRetro::layout_option_help;
    const std::string def = layout_option_help("cols(a, b, 0.25)");
    CHECK_EQ(def, std::string("Pane layout of the application's views, e.g. \"cols(a, b, 0.25)\""));
    CHECK(def.find("project") == std::string::npos);

    const std::string custom = layout_option_help("rows(notes, preview, 0.3)");
    CHECK_EQ(custom, std::string("Pane layout of the application's views, e.g. \"rows(notes, preview, 0.3)\""));
    CHECK(custom.find("cols(a, b") == std::string::npos);
}

RETRO_TEST(args, repeatable)
{
    FLTKRetro::Args b(info());
    b.repeatable_option("eval", 'e', "eval", "EXPR", "Run an expression");
    b.option("mode", 'm', "mode", "MODE", "Run mode");
    CHECK(run(b, {"-e", "1+1", "--eval", "x", "-m", "a", "-m", "b", "-e", "3"}) == -1);
    CHECK((b.get_all("eval") == std::vector<std::string>{"1+1", "x", "3"}));
    CHECK_EQ(b.get("eval"), std::string("3"));
    CHECK(b.has("eval"));
    // A plain option keeps the last value.
    CHECK((b.get_all("mode") == std::vector<std::string>{"b"}));
    CHECK(b.get_all("nothing").empty());

    // Not given: empty, and a second parse starts over.
    FLTKRetro::Args c(info());
    c.repeatable_option("eval", 'e', "eval", "EXPR", "Run an expression");
    CHECK(run(c, {"-e", "x"}) == -1);
    CHECK(run(c, {}) == -1);
    CHECK(!c.has("eval") && c.get_all("eval").empty());

    // Allowed values apply to each one; the help says it can repeat.
    FLTKRetro::Args d(info());
    d.repeatable_option("tag", 't', "tag", "TAG", "Add a tag", {"red", "blue"});
    CHECK(run(d, {"-t", "red", "-t", "blue"}) == -1);
    CHECK_EQ(d.get_all("tag").size(), size_t(2));
    CHECK(run(d, {"-t", "red", "-t", "green"}) == 1);
    std::string out;
    CHECK(run(d, {"--help"}, &out) == 0);
    CHECK(out.find("Add a tag: red blue (can be repeated)") != std::string::npos);
}

RETRO_TEST(args, help_version_errors)
{
    std::string out, err;
    FLTKRetro::Args a(info());
    a.flag("tour", 't', "tour", "Open every view");
    CHECK(run(a, {"--help"}, &out) == 0);
    CHECK(out.find("--scheme") != std::string::npos);
    CHECK(out.find("--tour") != std::string::npos);
    CHECK(out.find("A test tool.") != std::string::npos);

    FLTKRetro::Args v(info());
    CHECK(run(v, {"--version"}, &out) == 0);
    CHECK(out.find("1.2.3") != std::string::npos);

    FLTKRetro::Args u(info());
    CHECK(run(u, {"--no-such-option"}, nullptr, &err) == 1 && !err.empty());
    FLTKRetro::Args s(info());
    CHECK(run(s, {"--size", "big"}, nullptr, &err) == 1 && !err.empty());
    FLTKRetro::Args m(info());
    CHECK(run(m, {"--scheme"}, nullptr, &err) == 1 && !err.empty());   // value missing
}

RETRO_TEST(args, help_title)
{
    // The title and version head the help; the usage line names the program.
    std::string out;
    FLTKRetro::Args a(info());
    CHECK(run(a, {"--help"}, &out) == 0);
    CHECK(out.rfind("Tool 1.2.3\n\nUsage: tool ", 0) == 0);
}

RETRO_TEST(args, checks)
{
    std::string err;
    FLTKRetro::Args a(info());
    a.check([](const FLTKRetro::Args &x) { return x.layout == "bad" ? std::string("--layout: no") : std::string(); });
    CHECK(run(a, {"--layout", "good"}) == -1);
    CHECK(run(a, {"--layout", "bad"}, nullptr, &err) == 1);
    CHECK(err.find("tool: --layout: no") != std::string::npos);
}
} // namespace
