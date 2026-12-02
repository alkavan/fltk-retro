// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/fltkr_version.H>

namespace FLTKRetro {

const char *version()
{
    return FLTKRETRO_VERSION_STRING;
}

int version_number()
{
    return FLTKRETRO_VERSION_NUMBER;
}

} // namespace FLTKRetro
