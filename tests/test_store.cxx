// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Application data store: named key-value groups in store.prefs under
// Settings::data_path(), plus read/write helpers for data files. Independent
// of the framework settings file. (No display needed.)

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Settings.H>

#include <cstdlib>
#include <filesystem>
#include <string>

#include <sys/stat.h>

namespace {
bool exists(const std::string &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

std::string make_dir()
{
    return retro_test::make_temp_dir("FLTKRetro-store");
}
} // namespace

RETRO_TEST(store, keys)
{
    const std::string dir = make_dir();
    {
        FLTKRetro::Settings s(dir, "Vendor", "notes");
        CHECK(s.vendor() == "Vendor" && s.app() == "notes");
        CHECK(s.data_path() == dir + "/notes/");
        CHECK(s.store_path() == dir + "/notes/store.prefs");

        FLTKRetro::Store st = s.store("journal");
        CHECK(st.valid() && st.name() == "journal");
        CHECK(!st.has("current"));
        CHECK(st.get("current", "none") == "none");
        CHECK(st.get_int("current", -1) == -1);
        CHECK(!st.get_bool("flag", false));

        st.set("title", "Welcome");
        st.set_int("current", 3);
        st.set_bool("flag", true);
        CHECK(st.has("title") && st.get("title") == "Welcome");
        CHECK(st.get_int("current") == 3 && st.get_bool("flag"));
        const auto keys = st.keys();
        CHECK(keys.size() == 3);

        CHECK(st.erase("title") && !st.has("title"));
        CHECK(st.flush());
        CHECK(exists(s.store_path()));

        // A second group in the same file is independent.
        auto other = s.store("window");
        other.set("x", "10");
        CHECK(!other.has("current"));
        CHECK(s.flush_store());
    }
    {
        FLTKRetro::Settings s(dir, "Vendor", "notes");
        auto st = s.store("journal");
        CHECK(st.get("title", "gone") == "gone");
        CHECK(st.get_int("current") == 3 && st.get_bool("flag"));
        auto other = s.store("window");
        CHECK(other.get("x") == "10");

        st.clear();
        st.flush();
        CHECK(st.keys().empty());
        CHECK(other.get("x") == "10");
    }

    // Invalid names do nothing.
    {
        FLTKRetro::Settings s(dir, "Vendor", "notes");
        auto bad = s.store("a/b");
        CHECK(!bad.valid());
        bad.set("x", "1");
        CHECK(bad.get("x", "no") == "no");
        auto empty = s.store("");
        CHECK(!empty.valid());
    }

    // clear() of the framework settings leaves the store alone.
    {
        FLTKRetro::Settings s(dir, "Vendor", "notes");
        s.scheme = "turbo";
        s.store("journal").set_int("current", 7);
        s.flush_store();
        s.clear();
        CHECK(s.save());
        FLTKRetro::Settings r(dir, "Vendor", "notes");
        r.load();
        CHECK(r.scheme.empty());
        CHECK(r.store("journal").get_int("current") == 7);
    }

    std::filesystem::remove_all(dir);
}

RETRO_TEST(store, files)
{
    const std::string dir = make_dir();
    FLTKRetro::Settings s(dir, "Vendor", "notes");

    CHECK(s.data_file("journal/welcome.txt") == dir + "/notes/journal/welcome.txt");
    CHECK(s.data_file("").empty());
    CHECK(s.data_file("/etc/passwd").empty());
    CHECK(s.data_file("a/../../secret").empty());
    CHECK(s.data_file("..").empty());

    std::string err;
    CHECK(s.write_data("journal/welcome.txt", "Hello\n", &err));
    CHECK(exists(s.data_file("journal/welcome.txt")));

    std::string text;
    CHECK(s.read_data("journal/welcome.txt", text) && text == "Hello\n");

    // Overwrite is atomic: the destination path still holds a complete file.
    CHECK(s.write_data("journal/welcome.txt", "World\n"));
    CHECK(s.read_data("journal/welcome.txt", text) && text == "World\n");

    CHECK(s.remove_data("journal/welcome.txt"));
    CHECK(!exists(s.data_file("journal/welcome.txt")));
    CHECK(s.remove_data("journal/welcome.txt"));   // already gone
    CHECK(!s.read_data("journal/missing.txt", text, &err));
    CHECK(text == "World\n");   // unchanged on failure

    CHECK(!s.write_data("../outside.txt", "no", &err));
    CHECK(!err.empty());

    std::filesystem::remove_all(dir);
}
