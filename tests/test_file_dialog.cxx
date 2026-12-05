// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// needs_overwrite_confirm() is the save-dialog decision: ask only when this
// is a save, confirmation is on, and the path already exists. The dialogs
// themselves are checked by hand.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Dialog.H>

RETRO_TEST(file_dialog, needs_overwrite_confirm)
{
    using FLTKRetro::needs_overwrite_confirm;

    // An existing file in a save dialog, with confirmation on.
    CHECK(needs_overwrite_confirm(true, true, true));

    // A new name, or confirmation turned off, is accepted without a question.
    CHECK(!needs_overwrite_confirm(true, true, false));
    CHECK(!needs_overwrite_confirm(true, false, true));
    CHECK(!needs_overwrite_confirm(true, false, false));

    // An open dialog never asks, whether the path exists or not.
    CHECK(!needs_overwrite_confirm(false, true, true));
    CHECK(!needs_overwrite_confirm(false, true, false));
    CHECK(!needs_overwrite_confirm(false, false, true));
    CHECK(!needs_overwrite_confirm(false, false, false));
}
