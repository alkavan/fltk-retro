// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Log_View keeps a style for every character of its text; clear() empties both,
// and the view can be used again. The view is not shown.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Log_View.H>
#include <FLTKRetro/fltkr_theme.H>

#include <cstdlib>
#include <string>

using FLTKRetro::Log_View;
using FLTKRetro::Msg_Kind;

namespace {
std::string styles(const Log_View &log)
{
    char *s = log.style_buffer()->text();
    std::string out = s;
    std::free(s);
    return out;
}
} // namespace

RETRO_TEST(log_view, clear)
{
    FLTKRetro::init_theme();
    Log_View log(0, 0, 200, 120);
    log.append(Msg_Kind::Text, "one");
    log.append(Msg_Kind::Error, "two");
    CHECK_EQ(log.buffer()->length(), 8);
    CHECK_EQ(styles(log), std::string("AAAABBBB"));

    log.clear_log();
    CHECK_EQ(log.buffer()->length(), 0);
    CHECK(styles(log).empty());

    // Text and styles stay in step afterward.
    log.append(Msg_Kind::Warning, "again");
    CHECK_EQ(log.buffer()->length(), 6);
    CHECK_EQ(styles(log), std::string("CCCCCC"));
}
