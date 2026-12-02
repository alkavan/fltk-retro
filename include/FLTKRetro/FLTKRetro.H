// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro.H
 * Umbrella header that includes every public FLTK Retro header.
 */

#pragma once

// Function modules (fltkr_*)
#include <FLTKRetro/fltkr_palette.H>
#include <FLTKRetro/fltkr_theme.H>
#include <FLTKRetro/fltkr_theme_file.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_art.H>
#include <FLTKRetro/fltkr_theme_editor.H>
#include <FLTKRetro/fltkr_args.H>
#include <FLTKRetro/fltkr_version.H>

// Classes (FLTKRetro_*)
#include <FLTKRetro/FLTKRetro_Rect.H>
#include <FLTKRetro/FLTKRetro_Split_Tree.H>
#include <FLTKRetro/FLTKRetro_Pane.H>
#include <FLTKRetro/FLTKRetro_Desktop.H>
#include <FLTKRetro/FLTKRetro_Menu_Bar.H>
#include <FLTKRetro/FLTKRetro_Status_Line.H>
#include <FLTKRetro/FLTKRetro_Main_Window.H>
#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/FLTKRetro_Default_Button.H>
#include <FLTKRetro/FLTKRetro_Tabs.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/FLTKRetro_Code_Editor.H>
#include <FLTKRetro/FLTKRetro_Log_View.H>
#include <FLTKRetro/FLTKRetro_List_View.H>
#include <FLTKRetro/FLTKRetro_Memo_View.H>
#include <FLTKRetro/FLTKRetro_Settings.H>
#include <FLTKRetro/FLTKRetro_Application.H>

/**
 * A Turbo Vision style application framework for FLTK.
 *
 * Include this header for the whole public API, or a single header such as
 * fltkr_theme.H when you only need a part of it. Call @ref init_theme
 * once before creating windows, then @ref style (or @ref Dialog::run, which
 * does it for you) on each widget tree.
 * @namespace FLTKRetro
 */
namespace FLTKRetro {}
