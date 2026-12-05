// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause
//
// FLTKRetro-demo: the FLTKRetro framework as an IDE-like application.

#include "demo_app.h"

#include <FLTKRetro/FLTKRetro_Split_Tree.H>
#include <FLTKRetro/fltkr_version.H>

#include <string>

namespace {

// Four views: project on the left, editor and gallery side by side, messages below.
constexpr auto DEFAULT_LAYOUT = "cols(project, rows(cols(editor, gallery, 0.3), output, 0.74), 0.2)";

// A --layout is checked with the command line, before any window exists.
std::string check_layout(const FLTKRetro::Args &a)
{
    if (a.layout.empty()) {
        return "";
    }

    int next = 0;
    FLTKRetro::Split_Tree t;
    std::string error;
    const bool ok = t.parse(a.layout, [&](const std::string &name) {
        for (const char *v : {"editor", "gallery", "project", "output"}) {
            if (name == v) {
                return ++next;
            }
        }
        return 0;
    }, &error);

    return ok ? "" : "--layout: " + error + " (views: editor, gallery, project, output)";
}

} // namespace

int main(const int argc, char **argv)
{
    FLTKRetro::Application app({
        .name = "FLTKRetro-demo",
        .title = "FLTK Retro Demo",
        .version = FLTKRETRO_VERSION_STRING,
        .about = "An IDE-like demo of FLTK Retro: split panes, themed FLTK widgets, "
                 "color schemes and themes."});
    app.args().layout_example("cols(project, editor, 0.25)");
    app.args().check(check_layout);
    if (const int rc = app.start(argc, argv); rc >= 0) {
        return rc;
    }

    // The standard options hold the command line, else the saved settings.
    const FLTKRetro::Args &a = app.args();
    DemoApp demo(app, a.width ? a.width : 1280, a.height ? a.height : 800);
    if (a.layout.empty() || !demo.layout(a.layout)) {
        // a saved layout may name views no longer there
        demo.layout(DEFAULT_LAYOUT);
    }

    demo.show();
    return app.run();
}
