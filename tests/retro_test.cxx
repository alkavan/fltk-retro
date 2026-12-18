// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#if !defined(_WIN32)
#include <unistd.h>   // mkdtemp(): in <stdlib.h> on glibc, only in <unistd.h> on macOS
#endif

namespace retro_test {

void pump()
{
    Fl::check();
    Fl::wait(0.05);
}

void show_and_pump(Fl_Window &win)
{
    win.show();
    pump();
}

namespace {

void cancel_modal_cb(void *data)
{
    Fl_Window *m = Fl::modal();
    if (!m) {
        Fl::repeat_timeout(0.05, cancel_modal_cb, data);
        return;
    }
    if (auto *d = dynamic_cast<FLTKRetro::Dialog *>(m)) {
        d->done(-1);
    }
    else {
        m->hide();
    }
}

} // namespace

void cancel_modal_soon(const double seconds)
{
    Fl::add_timeout(seconds, cancel_modal_cb);
}

namespace {

std::vector<Test> g_tests;
int g_failures = 0;   // CHECK/REQUIRE failures in the current test
int g_failed_tests = 0;
int g_passed_tests = 0;

struct Env {
    std::optional<std::string> home;
    std::optional<std::string> xdg_config_home;
};

std::optional<std::string> env_value(const char *name)
{
    const char *v = std::getenv(name);
    if (!v) {
        return std::nullopt;
    }
    return std::string(v);
}

void set_or_unset(const char *name, const std::optional<std::string> &value)
{
    if (value) {
        setenv(name, value->c_str(), 1);
    }
    else {
        unsetenv(name);
    }
}

Env capture_env()
{
    return {env_value("HOME"), env_value("XDG_CONFIG_HOME")};
}

void restore_env(const Env &e)
{
    set_or_unset("HOME", e.home);
    set_or_unset("XDG_CONFIG_HOME", e.xdg_config_home);
}

void reset_state(const Env &env)
{
    restore_env(env);
    FLTKRetro::form_hotkeys(false);
    FLTKRetro::set_schemes({});
    FLTKRetro::set_scheme("classic");
    FLTKRetro::metrics::set_grid(FLTKRetro::metrics::make_grid(8, 16));
    Fl::do_widget_deletion();
}

std::string full_name(const Test &t)
{
    return std::string(t.suite) + "." + t.name;
}

// glob: '*' any sequence, '?' one character; other characters are literal.
bool glob_match(std::string_view pat, std::string_view text)
{
    std::size_t p = 0, s = 0, star = std::string_view::npos, mark = 0;
    while (s < text.size()) {
        if (p < pat.size() && (pat[p] == '?' || pat[p] == text[s])) {
            ++p;
            ++s;
        }
        else if (p < pat.size() && pat[p] == '*') {
            star = p++;
            mark = s;
        }
        else if (star != std::string_view::npos) {
            p = star + 1;
            s = ++mark;
        }
        else {
            return false;
        }
    }
    while (p < pat.size() && pat[p] == '*') {
        ++p;
    }
    return p == pat.size();
}

bool has_glob_meta(std::string_view pat)
{
    return pat.find_first_of("*?") != std::string_view::npos;
}

bool matches(const Test &t, std::string_view pat, const bool exact)
{
    const std::string id = full_name(t);
    if (exact) {
        return id == pat;
    }
    if (has_glob_meta(pat)) {
        return glob_match(pat, id) || glob_match(pat, t.suite) || glob_match(pat, t.name);
    }
    return id.find(pat) != std::string::npos;
}

void usage(std::ostream &out, const char *argv0)
{
    out << "Usage: " << argv0 << " [options] [filter ...]\n"
        << "  --list, -l         list tests and exit\n"
        << "  --filter, -k PAT   run tests whose suite.name matches PAT\n"
        << "  --exact NAME       run the test whose suite.name is NAME\n"
        << "  --reverse          run in reverse name order\n"
        << "  --shuffle          run in shuffled order\n"
        << "  --seed N           seed for --shuffle (default: random)\n"
        << "  --help, -h         show this help\n"
        << "\n"
        << "PAT is a substring of suite.name, or a glob if it contains * or ?.\n"
        << "Several filters may be given; a test runs if any of them matches.\n";
}

} // namespace

void register_test(Test t)
{
    g_tests.push_back(t);
}

std::string make_temp_dir(const std::string &prefix)
{
    std::string tmpl = (std::filesystem::temp_directory_path() / (prefix + "-XXXXXX")).string();
    if (!mkdtemp(tmpl.data())) {
        throw std::runtime_error("mkdtemp failed: " + tmpl);
    }
    return tmpl;
}

namespace {

struct Exit_Dirs {
    std::vector<std::string> dirs;

    ~Exit_Dirs()
    {
        for (const std::string &d : dirs) {
            std::error_code ec;
            std::filesystem::remove_all(d, ec);
        }
    }
};

Exit_Dirs g_exit_dirs;

} // namespace

void remove_at_exit(const std::string &dir)
{
    g_exit_dirs.dirs.push_back(dir);
}

void fail(const char *file, int line, const char *kind, const char *expr)
{
    ++g_failures;
    std::fprintf(stderr, "%s:%d: %s failed: %s\n", file, line, kind, expr);
}

void fail_eq(const char *file, int line, const char *kind, const char *lhs_expr, const char *rhs_expr,
             const std::string &lhs, const std::string &rhs)
{
    ++g_failures;
    std::fprintf(stderr, "%s:%d: %s failed: %s == %s\n  left:  %s\n  right: %s\n", file, line, kind, lhs_expr,
                 rhs_expr, lhs.c_str(), rhs.c_str());
}

int run(int argc, char **argv)
{
    bool list_only = false;
    bool reverse = false;
    bool shuffle = false;
    bool have_seed = false;
    std::uint32_t seed = 0;
    std::vector<std::string> filters;
    bool exact = false;

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto need = [&](const char *opt) -> const char * {
            if (i + 1 >= argc) {
                std::cerr << "retro_tests: " << opt << " needs a value\n";
                std::exit(2);
            }
            return argv[++i];
        };
        if (a == "--help" || a == "-h") {
            usage(std::cout, argv[0]);
            return 0;
        }
        if (a == "--list" || a == "-l") {
            list_only = true;
            continue;
        }
        if (a == "--filter" || a == "-k") {
            filters.push_back(need(a.c_str()));
            continue;
        }
        if (a == "--exact") {
            exact = true;
            filters.push_back(need(a.c_str()));
            continue;
        }
        if (a == "--reverse") {
            reverse = true;
            continue;
        }
        if (a == "--shuffle") {
            shuffle = true;
            continue;
        }
        if (a == "--seed") {
            have_seed = true;
            seed = static_cast<std::uint32_t>(std::strtoul(need(a.c_str()), nullptr, 10));
            continue;
        }
        if (!a.empty() && a[0] == '-') {
            std::cerr << "retro_tests: unknown option " << a << "\n";
            usage(std::cerr, argv[0]);
            return 2;
        }
        filters.push_back(a);
    }

    std::vector<Test> pick;
    for (const Test &t : g_tests) {
        if (filters.empty()) {
            pick.push_back(t);
            continue;
        }
        bool ok = false;
        for (const std::string &pat : filters) {
            if (matches(t, pat, exact)) {
                ok = true;
                break;
            }
        }
        if (ok) {
            pick.push_back(t);
        }
    }

    std::sort(pick.begin(), pick.end(), [](const Test &a, const Test &b) {
        const int c = std::strcmp(a.suite, b.suite);
        return c != 0 ? c < 0 : std::strcmp(a.name, b.name) < 0;
    });

    if (shuffle) {
        if (!have_seed) {
            seed = std::random_device{}();
        }
        std::mt19937 rng(seed);
        std::shuffle(pick.begin(), pick.end(), rng);
        std::cerr << "shuffle seed " << seed << "\n";
    }
    else if (reverse) {
        std::reverse(pick.begin(), pick.end());
    }

    if (list_only) {
        for (const Test &t : pick) {
            std::cout << full_name(t) << "\n";
        }
        return 0;
    }

    if (pick.empty()) {
        std::cerr << "retro_tests: no tests matched\n";
        return 1;
    }

    const Env original = capture_env();
    // Every test runs with HOME and XDG_CONFIG_HOME in a temporary folder, so
    // settings and themes never land in the user's own folders (on macOS,
    // ~/Library/Preferences).
    const std::string home = make_temp_dir("FLTKRetro-tests-home");
    const Env env{.home = home, .xdg_config_home = home + "/.config"};
    g_failed_tests = 0;
    g_passed_tests = 0;

    for (const Test &t : pick) {
        reset_state(env);
        g_failures = 0;
        try {
            t.fn();
        }
        catch (const Failure &) {
            // Already reported.
        }
        catch (const std::exception &ex) {
            ++g_failures;
            std::fprintf(stderr, "%s:%d: unexpected exception: %s\n", t.file, t.line, ex.what());
        }
        catch (...) {
            ++g_failures;
            std::fprintf(stderr, "%s:%d: unexpected non-standard exception\n", t.file, t.line);
        }
        reset_state(env);

        const std::string id = full_name(t);
        if (g_failures) {
            ++g_failed_tests;
            std::printf("FAIL  %s  (%d)\n", id.c_str(), g_failures);
        }
        else {
            ++g_passed_tests;
            std::printf("PASS  %s\n", id.c_str());
        }
        std::fflush(stdout);
    }

    const int total = g_passed_tests + g_failed_tests;
    std::printf("%d passed, %d failed (%d tests)\n", g_passed_tests, g_failed_tests, total);
    restore_env(original);
    std::error_code ec;
    std::filesystem::remove_all(home, ec);
    return g_failed_tests ? 1 : 0;
}

} // namespace retro_test
