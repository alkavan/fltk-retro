// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// A small in-tree test runner for FLTKRetro. Test files include this header
// and define cases with RETRO_TEST(suite, name). The retro_tests executable
// lists and runs them; CTest drives one case at a time with --filter.
//
//   #include "retro_test.h"
//
//   RETRO_TEST(args, size)
//   {
//       int w = 0, h = 0;
//       CHECK(FLTKRetro::parse_size("1280x800", &w, &h));
//       CHECK_EQ(w, 1280);
//       REQUIRE(h == 800);   // on failure, the rest of this test is skipped
//   }
//
// CHECK records a failure and continues the test. REQUIRE does the same and
// then stops that test. The *_EQ forms print both values when they can be
// written to an ostream. An unexpected exception fails that test; the run
// continues with the next one.
//
// Between tests the runner restores the default scheme list and "classic"
// scheme, the 8x16 grid, form_hotkeys(false), HOME / XDG_CONFIG_HOME, and
// flushes deferred FLTK widget deletions.
//
// retro_tests [--list] [--filter PAT] [--exact NAME] [--reverse] [--shuffle]
//             [--seed N] [PAT ...]
// PAT is a substring of "suite.name", or a glob if it contains * or ?.

#pragma once

#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

class Fl_Window;

namespace retro_test {

struct Failure {};   // REQUIRE stops the current test by throwing this

using Fn = void (*)();

struct Test {
    const char *suite;
    const char *name;
    const char *file;
    int line;
    Fn fn;
};

void register_test(Test t);

// Show @p win, process pending events, and wait briefly so it is mapped and drawn.
void show_and_pump(Fl_Window &win);

// Process pending events and wait briefly.
void pump();

// Schedule a cancel of the modal dialog that is open (or opens shortly):
// the dialog ends with result -1, as if Esc or its close box were used.
void cancel_modal_soon(double seconds = 0.05);

// A new empty directory "<prefix>-XXXXXX" in the system temporary directory.
std::string make_temp_dir(const std::string &prefix);

// Removes @p dir and what is in it when the program ends, not before. Use it
// for a font file that was added to the process: fontconfig keeps the entry,
// and a missing file would break every later lookup of its family.
void remove_at_exit(const std::string &dir);

struct Registrar {
    Registrar(const char *suite, const char *name, const char *file, const int line, const Fn fn)
    {
        register_test({.suite = suite, .name = name, .file = file, .line = line, .fn = fn});
    }
};

void fail(const char *file, int line, const char *kind, const char *expr);
void fail_eq(const char *file, int line, const char *kind, const char *lhs_expr, const char *rhs_expr,
             const std::string &lhs, const std::string &rhs);

template <typename T, typename = void>
struct is_streamable : std::false_type {};

template <typename T>
struct is_streamable<T, std::void_t<decltype(std::declval<std::ostream &>() << std::declval<const T &>())>>
    : std::true_type {};

template <typename T>
std::string value_text(const T &v)
{
    if constexpr (is_streamable<T>::value) {
        std::ostringstream out;
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            out << std::boolalpha << v;
        }
        else if constexpr (std::is_same_v<std::decay_t<T>, char> ||
                           std::is_same_v<std::decay_t<T>, unsigned char> ||
                           std::is_same_v<std::decay_t<T>, signed char>) {
            out << static_cast<int>(v);
        }
        else {
            out << v;
        }
        return out.str();
    }
    else {
        return "?";
    }
}

template <typename A, typename B>
bool check_eq(const char *file, const int line, const char *kind, const char *lhs_expr, const char *rhs_expr,
              const A &lhs, const B &rhs, const bool fatal)
{
    if (lhs == rhs) {
        return true;
    }
    fail_eq(file, line, kind, lhs_expr, rhs_expr, value_text(lhs), value_text(rhs));
    if (fatal) {
        throw Failure{};
    }
    return false;
}

// The runner. Returns the number of failed tests (0 is a clean run).
int run(int argc, char **argv);

} // namespace retro_test

#define RETRO_TEST(suite, name)                                                                              \
    static void retro_test_fn_##suite##_##name();                                                            \
    static const ::retro_test::Registrar retro_test_reg_##suite##_##name(#suite, #name, __FILE__, __LINE__,  \
                                                                        &retro_test_fn_##suite##_##name);    \
    static void retro_test_fn_##suite##_##name()

#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            ::retro_test::fail(__FILE__, __LINE__, "CHECK", #cond);                                          \
        }                                                                                                    \
    } while (0)

#define REQUIRE(cond)                                                                                        \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            ::retro_test::fail(__FILE__, __LINE__, "REQUIRE", #cond);                                        \
            throw ::retro_test::Failure{};                                                                   \
        }                                                                                                    \
    } while (0)

#define CHECK_EQ(a, b)                                                                                       \
    ::retro_test::check_eq(__FILE__, __LINE__, "CHECK_EQ", #a, #b, (a), (b), false)

#define REQUIRE_EQ(a, b)                                                                                     \
    ::retro_test::check_eq(__FILE__, __LINE__, "REQUIRE_EQ", #a, #b, (a), (b), true)
