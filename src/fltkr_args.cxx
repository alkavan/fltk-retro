// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file
 * @brief Command-line argument parsing for FLTK Retro.
 *
 * Flags, options with values, positional arguments, possible-value lists,
 * --help / --version, and help text, as used by FLTKRetro_Application.
 */

#include <FLTKRetro/fltkr_args.H>

#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace FLTKRetro {

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static bool args_eq(const char *a, const char *b)
{
    return a && b && std::strcmp(a, b) == 0;
}

static void set_err(char *err, const size_t err_size, const char *fmt, ...)
{
    if (!err || err_size == 0) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(err, err_size, fmt, ap);
    va_end(ap);
}

static bool takes_value(const ProgramArg *arg)
{
    if (!arg) {
        return false;
    }
    return arg->action == FLTKR_ARG_SET || arg->action == FLTKR_ARG_APPEND;
}

static const ArgMatch *match_of(const CmdMatches *matches, const char *id)
{
    if (!matches || !id) {
        return nullptr;
    }
    for (size_t i = 0; i < matches->n_items; ++i) {
        if (matches->items[i].spec && args_eq(matches->items[i].spec->id, id)) {
            return &matches->items[i];
        }
    }
    return nullptr;
}

static bool push_value(ArgMatch *match, const char *value)
{
    if (!match || !value) {
        return false;
    }
    if (match->n_values >= match->capacity) {
        const size_t cap = match->capacity ? match->capacity * 2 : 4;
        auto *nv = static_cast<const char **>(std::realloc(match->values, cap * sizeof(const char *)));
        if (!nv) {
            return false;
        }
        match->values = nv;
        match->capacity = cap;
    }
    match->values[match->n_values++] = value;
    return true;
}

static bool value_allowed(const ProgramArg *spec, const char *value)
{
    if (!spec || !spec->possible || !value) {
        return true;
    }
    for (const char *const *p = spec->possible; *p; ++p) {
        if (std::strcmp(*p, value) == 0) {
            return true;
        }
    }
    return false;
}

static void arg_label(const ProgramArg *spec, char *buf, const size_t size)
{
    if (!spec || !buf || size == 0) {
        return;
    }
    if (spec->positional) {
        const char *n = spec->value_name ? spec->value_name : (spec->id ? spec->id : "ARG");
        std::snprintf(buf, size, "<%s>", n);
    }
    else if (spec->long_name) {
        std::snprintf(buf, size, "--%s", spec->long_name);
    }
    else if (spec->short_name) {
        std::snprintf(buf, size, "-%c", spec->short_name);
    }
    else {
        std::snprintf(buf, size, "%s", spec->id ? spec->id : "arg");
    }
}

// ---------------------------------------------------------------------------
// Schema builders
// ---------------------------------------------------------------------------

static ProgramArg arg_blank()
{
    return ProgramArg{};
}

ProgramArg args_flag(const char *id, const char short_name, const char *long_name, const char *help)
{
    ProgramArg a = arg_blank();
    a.id = id;
    a.short_name = short_name;
    a.long_name = long_name;
    a.help = help;
    a.action = FLTKR_ARG_SET_TRUE;
    a.kind = FLTKR_VALUE_BOOL;
    return a;
}

ProgramArg args_option(const char *id, const char short_name, const char *long_name,
                       const char *help, const ArgValueKind kind)
{
    ProgramArg a = arg_blank();
    a.id = id;
    a.short_name = short_name;
    a.long_name = long_name;
    a.help = help;
    a.action = FLTKR_ARG_SET;
    a.kind = kind;
    return a;
}

ProgramArg args_positional(const char *id, const char *value_name, const char *help,
                           const ArgValueKind kind)
{
    ProgramArg a = arg_blank();
    a.id = id;
    a.value_name = value_name;
    a.help = help;
    a.action = FLTKR_ARG_SET;
    a.kind = kind;
    a.positional = true;
    return a;
}

ProgramArg args_count(const char *id, const char short_name, const char *long_name, const char *help)
{
    ProgramArg a = arg_blank();
    a.id = id;
    a.short_name = short_name;
    a.long_name = long_name;
    a.help = help;
    a.action = FLTKR_ARG_COUNT;
    a.kind = FLTKR_VALUE_U64;
    return a;
}

void args_required(ProgramArg *arg, const bool required)
{
    if (arg) {
        arg->required = required;
    }
}

void args_default(ProgramArg *arg, const char *value)
{
    if (arg) {
        arg->default_value = value;
    }
}

void args_possible(ProgramArg *arg, const char *const *values)
{
    if (arg) {
        arg->possible = values;
    }
}

void args_conflicts(ProgramArg *arg, const char *id)
{
    if (arg) {
        arg->conflicts = id;
    }
}

void args_requires(ProgramArg *arg, const char *id)
{
    if (arg) {
        arg->requires_id = id;
    }
}

// ---------------------------------------------------------------------------
// Parsing
// ---------------------------------------------------------------------------

static const ProgramArg *find_long(const ProgramCmd *cmd, const char *name, const size_t len)
{
    if (!cmd || !name) {
        return nullptr;
    }
    for (size_t i = 0; i < cmd->n_args; ++i) {
        if (const char *ln = cmd->args[i].long_name;
            !cmd->args[i].positional && ln && std::strlen(ln) == len
            && std::strncmp(ln, name, len) == 0) {
            return &cmd->args[i];
        }
    }
    return nullptr;
}

static const ProgramArg *find_short(const ProgramCmd *cmd, const char c)
{
    if (!cmd || !c) {
        return nullptr;
    }
    for (size_t i = 0; i < cmd->n_args; ++i) {
        if (!cmd->args[i].positional && cmd->args[i].short_name == c) {
            return &cmd->args[i];
        }
    }
    return nullptr;
}

static bool user_has_short(const ProgramCmd *cmd, const char c)
{
    return find_short(cmd, c) != nullptr;
}

static bool user_has_long(const ProgramCmd *cmd, const char *name)
{
    return find_long(cmd, name, std::strlen(name)) != nullptr;
}

static ArgsStatus accept_value(ArgMatch *match, const char *value, char *err, const size_t err_size)
{
    if (!match || !match->spec || !value) {
        set_err(err, err_size, "internal: missing value");
        return FLTKR_ARGS_INVALID;
    }
    const ProgramArg *spec = match->spec;
    if (!value_allowed(spec, value)) {
        char label[64];
        arg_label(spec, label, sizeof label);
        set_err(err, err_size, "invalid value '%s' for %s", value, label);
        return FLTKR_ARGS_INVALID;
    }
    if (spec->action == FLTKR_ARG_SET) {
        // Replace previous value for SET
        if (match->values) {
            std::free(match->values);
            match->values = nullptr;
            match->n_values = 0;
            match->capacity = 0;
        }
    }
    if (!push_value(match, value)) {
        set_err(err, err_size, "out of memory");
        return FLTKR_ARGS_INVALID;
    }
    match->explicit_present = true;
    match->count = match->n_values;
    return FLTKR_ARGS_OK;
}

static ArgsStatus note_presence(ArgMatch *match)
{
    if (!match || !match->spec) {
        return FLTKR_ARGS_INVALID;
    }
    if (match->spec->action == FLTKR_ARG_HELP) {
        return FLTKR_ARGS_HELP;
    }
    if (match->spec->action == FLTKR_ARG_VERSION) {
        return FLTKR_ARGS_VERSION;
    }
    match->explicit_present = true;
    if (match->spec->action == FLTKR_ARG_COUNT) {
        match->count++;
    }
    else {
        match->count = 1;
    }
    return FLTKR_ARGS_OK;
}

static ArgsStatus finish_command(const CmdMatches *matches, char *err, const size_t err_size)
{
    if (!matches) {
        return FLTKR_ARGS_OK;
    }

    // Apply defaults for value-taking args that were not present
    for (size_t i = 0; i < matches->n_items; ++i) {
        ArgMatch *match = &matches->items[i];
        const ProgramArg *spec = match->spec;
        if (!spec || match->explicit_present || !spec->default_value || !takes_value(spec)) {
            continue;
        }
        if (!value_allowed(spec, spec->default_value)) {
            char label[64];
            arg_label(spec, label, sizeof label);
            set_err(err, err_size, "invalid default '%s' for %s", spec->default_value, label);
            return FLTKR_ARGS_INVALID;
        }
        if (!push_value(match, spec->default_value)) {
            set_err(err, err_size, "out of memory");
            return FLTKR_ARGS_INVALID;
        }
    }

    // Conflicts / requires / required
    for (size_t i = 0; i < matches->n_items; ++i) {
        const ArgMatch *match = &matches->items[i];
        const ProgramArg *spec = match->spec;
        if (!spec) {
            continue;
        }

        if (match->explicit_present && spec->conflicts) {
            if (const ArgMatch *other = match_of(matches, spec->conflicts);
                other && other->explicit_present) {
                char left[64], right[64];
                arg_label(spec, left, sizeof left);
                arg_label(other->spec, right, sizeof right);
                set_err(err, err_size, "argument %s conflicts with %s", left, right);
                return FLTKR_ARGS_CONFLICT;
            }
        }

        if (match->explicit_present && spec->requires_id) {
            if (const ArgMatch *other = match_of(matches, spec->requires_id);
                !other || !other->explicit_present) {
                char left[64], right[64];
                arg_label(spec, left, sizeof left);
                if (other) {
                    arg_label(other->spec, right, sizeof right);
                }
                else {
                    std::snprintf(right, sizeof right, "%s", spec->requires_id);
                }
                set_err(err, err_size, "argument %s requires %s", left, right);
                return FLTKR_ARGS_MISSING;
            }
        }

        if (spec->required && !match->explicit_present && match->n_values == 0) {
            char label[64];
            arg_label(spec, label, sizeof label);
            set_err(err, err_size, "missing required argument %s", label);
            return FLTKR_ARGS_MISSING;
        }
    }
    return FLTKR_ARGS_OK;
}

static ArgsStatus parse_command(const ProgramCmd *command, const int argc, char **argv, int index,
                                CmdMatches *matches, char *err, const size_t err_size)
{
    if (!command || !matches) {
        set_err(err, err_size, "internal error");
        return FLTKR_ARGS_INVALID;
    }

    matches->command = command;
    matches->n_items = command->n_args;
    if (command->n_args) {
        matches->items = static_cast<ArgMatch *>(std::calloc(command->n_args, sizeof(ArgMatch)));
        if (!matches->items) {
            set_err(err, err_size, "out of memory");
            return FLTKR_ARGS_INVALID;
        }
        for (size_t i = 0; i < command->n_args; ++i) {
            matches->items[i].spec = &command->args[i];
        }
    }

    bool options_done = false;
    size_t positional_cursor = 0;
    const ProgramArg *appending = nullptr;

    while (index < argc) {
        const char *token = argv[index];
        if (!token) {
            ++index;
            continue;
        }

        // End of options
        if (!options_done && std::strcmp(token, "--") == 0) {
            options_done = true;
            ++index;
            continue;
        }

        // Long option
        if (!options_done && token[0] == '-' && token[1] == '-' && token[2] != '\0') {
            const char *name = token + 2;
            const char *eq = std::strchr(name, '=');
            const size_t n_len = eq ? static_cast<size_t>(eq - name) : std::strlen(name);
            const char *inline_val = eq ? eq + 1 : nullptr;

            const ProgramArg *spec = find_long(command, name, n_len);

            // Built-in --help / --version when not overridden
            if (!spec && n_len == 4 && std::strncmp(name, "help", 4) == 0 && !user_has_long(command, "help")) {
                return FLTKR_ARGS_HELP;
            }

            if (!spec && n_len == 7 && std::strncmp(name, "version", 7) == 0 && command->version &&
                !user_has_long(command, "version")) {
                set_err(err, err_size, "%s", command->version);
                return FLTKR_ARGS_VERSION;
            }

            if (!spec) {
                set_err(err, err_size, "unknown option --%.*s", static_cast<int>(n_len), name);
                return FLTKR_ARGS_UNKNOWN;
            }

            ArgMatch *match = &matches->items[static_cast<size_t>(spec - command->args)];
            ++index;

            if (!takes_value(spec)) {
                if (inline_val) {
                    char label[64];
                    arg_label(spec, label, sizeof label);
                    set_err(err, err_size, "%s does not take a value", label);
                    return FLTKR_ARGS_INVALID;
                }
                if (const ArgsStatus st = note_presence(match); st != FLTKR_ARGS_OK) {
                    return st;
                }
                continue;
            }

            const char *val = inline_val;
            if (!val) {
                if (index >= argc) {
                    char label[64];
                    arg_label(spec, label, sizeof label);
                    set_err(err, err_size, "a value is required for %s but none was supplied", label);
                    return FLTKR_ARGS_INVALID;
                }
                val = argv[index++];
            }

            if (const ArgsStatus st = accept_value(match, val, err, err_size); st != FLTKR_ARGS_OK) {
                return st;
            }

            continue;
        }

        // Short option(s)
        if (!options_done && token[0] == '-' && token[1] != '\0' && token[1] != '-') {
            const char *cursor = token + 1;
            ++index;
            while (*cursor) {
                const char flag = *cursor;
                const ProgramArg *spec = find_short(command, flag);

                if (!spec && flag == 'h' && !user_has_short(command, 'h')) {
                    return FLTKR_ARGS_HELP;
                }

                if (!spec && flag == 'V' && command->version && !user_has_short(command, 'V')) {
                    set_err(err, err_size, "%s", command->version);
                    return FLTKR_ARGS_VERSION;
                }

                if (!spec) {
                    set_err(err, err_size, "unknown option -%c", flag);
                    return FLTKR_ARGS_UNKNOWN;
                }

                ArgMatch *match = &matches->items[static_cast<size_t>(spec - command->args)];
                ++cursor;

                if (!takes_value(spec)) {
                    if (const ArgsStatus st = note_presence(match); st != FLTKR_ARGS_OK) {
                        return st;
                    }
                    continue;
                }

                // Value attached to the short option or next argv
                const char *val = nullptr;
                if (*cursor != '\0') {
                    val = cursor;
                    cursor = ""; // consume rest
                }
                else {
                    if (index >= argc) {
                        char label[64];
                        arg_label(spec, label, sizeof label);
                        set_err(err, err_size, "a value is required for %s but none was supplied", label);
                        return FLTKR_ARGS_INVALID;
                    }
                    val = argv[index++];
                }

                if (const ArgsStatus st = accept_value(match, val, err, err_size); st != FLTKR_ARGS_OK) {
                    return st;
                }
                break; // short option with value ends the cluster
            }
            continue;
        }

        // Positional
        {
            const ProgramArg *spec = appending;
            if (!spec) {
                size_t seen = 0;
                for (size_t i = 0; i < command->n_args; ++i) {
                    if (!command->args[i].positional) {
                        continue;
                    }
                    if (seen == positional_cursor) {
                        spec = &command->args[i];
                        break;
                    }
                    ++seen;
                }
                if (!spec) {
                    set_err(err, err_size, "unexpected argument '%s'", token);
                    return FLTKR_ARGS_EXTRA;
                }
                if (spec->action == FLTKR_ARG_APPEND) {
                    appending = spec;
                }
                else {
                    ++positional_cursor;
                }
            }
            ArgMatch *match = &matches->items[static_cast<size_t>(spec - command->args)];
            if (const ArgsStatus st = accept_value(match, token, err, err_size); st != FLTKR_ARGS_OK) {
                return st;
            }
            ++index;
        }
    }

    return finish_command(matches, err, err_size);
}

ArgsStatus args_command_parse(const ProgramCmd *command, const int argc, char **argv,
                              CmdMatches *out, char *err, const size_t err_size)
{
    CmdMatches local{};

    if (out) {
        *out = CmdMatches{};
    }

    if (err && err_size) {
        err[0] = '\0';
    }

    if (!command) {
        set_err(err, err_size, "no command schema");
        return FLTKR_ARGS_INVALID;
    }

    if (const ArgsStatus status = parse_command(command, argc, argv, 1, &local, err, err_size);
        status != FLTKR_ARGS_OK) {
        args_matches_free(&local);
        return status;
    }

    if (out) {
        *out = local;
    }
    else {
        args_matches_free(&local);
    }

    return FLTKR_ARGS_OK;
}

// -----------------------------------------------------------------------------
// Help
// -----------------------------------------------------------------------------

static void write_row(FILE *out, const char *left, const char *right, const int left_width)
{
    if (!out) {
        return;
    }
    if (!left) {
        left = "";
    }
    if (!right) {
        right = "";
    }
    std::fprintf(out, "  %-*s  %s\n", left_width, left, right);
}

void args_command_write_help(const ProgramCmd *command, FILE *out)
{
    if (!command || !out) {
        return;
    }

    // Title line
    if (command->title && command->title[0]) {
        if (command->version && command->version[0]) {
            std::fprintf(out, "%s %s\n\n", command->title, command->version);
        }
        else {
            std::fprintf(out, "%s\n\n", command->title);
        }
    }

    // Usage line
    std::fprintf(out, "Usage: %s", command->name ? command->name : "program");
    bool has_options = false;
    for (size_t i = 0; i < command->n_args; ++i) {
        if (!command->args[i].positional) {
            has_options = true;
            break;
        }
    }
    if (has_options) {
        std::fprintf(out, " [OPTIONS]");
    }
    for (size_t i = 0; i < command->n_args; ++i) {
        const ProgramArg &a = command->args[i];
        if (!a.positional) {
            continue;
        }
        const char *n = a.value_name ? a.value_name : (a.id ? a.id : "ARG");
        if (a.required) {
            std::fprintf(out, " <%s>", n);
        }
        else {
            std::fprintf(out, " [%s]", n);
        }
        if (a.action == FLTKR_ARG_APPEND) {
            std::fprintf(out, "...");
        }
    }
    std::fprintf(out, "\n");

    if (command->about && command->about[0]) {
        std::fprintf(out, "\n%s\n", command->about);
    }

    // Arguments
    bool any_pos = false;
    for (size_t i = 0; i < command->n_args; ++i) {
        if (command->args[i].positional) {
            any_pos = true;
            break;
        }
    }
    if (any_pos) {
        std::fprintf(out, "\nArguments:\n");
        for (size_t i = 0; i < command->n_args; ++i) {
            const ProgramArg &a = command->args[i];
            if (!a.positional) {
                continue;
            }
            const char *n = a.value_name ? a.value_name : (a.id ? a.id : "ARG");
            char left[80];
            std::snprintf(left, sizeof left, "<%s>", n);
            write_row(out, left, a.help ? a.help : "", 24);
        }
    }

    // Options
    std::fprintf(out, "\nOptions:\n");
    const bool has_help = user_has_short(command, 'h') || user_has_long(command, "help");
    const bool has_ver = user_has_short(command, 'V') || user_has_long(command, "version");
    if (!has_help) {
        write_row(out, "-h, --help", "Show this help and exit", 28);
    }
    if (command->version && !has_ver) {
        write_row(out, "-V, --version", "Show version and exit", 28);
    }

    for (size_t i = 0; i < command->n_args; ++i) {
        const ProgramArg &a = command->args[i];
        if (a.positional) {
            continue;
        }
        std::string left;
        if (a.short_name) {
            left += "-";
            left += a.short_name;
        }
        if (a.long_name) {
            if (!left.empty()) {
                left += ", ";
            }
            left += "--";
            left += a.long_name;
        }
        if (takes_value(&a)) {
            const char *vn = a.value_name ? a.value_name : (a.id ? a.id : "VALUE");
            left += " <";
            left += vn;
            left += ">";
        }
        std::string help = a.help ? a.help : "";
        if (a.default_value) {
            if (!help.empty()) {
                help += " ";
            }
            help += "(default: ";
            help += a.default_value;
            help += ")";
        }
        write_row(out, left.c_str(), help.c_str(), 28);
    }
    std::fprintf(out, "\n");
}

// ---------------------------------------------------------------------------
// Free / queries
// ---------------------------------------------------------------------------

void args_matches_free(CmdMatches *matches)
{
    if (!matches) {
        return;
    }
    if (matches->child) {
        args_matches_free(matches->child);
        std::free(matches->child);
        matches->child = nullptr;
    }
    if (matches->items) {
        for (size_t i = 0; i < matches->n_items; ++i) {
            if (matches->items[i].values) {
                std::free(matches->items[i].values);
            }
        }
        std::free(matches->items);
        matches->items = nullptr;
    }
    matches->n_items = 0;
    matches->command = nullptr;
    matches->subcommand = nullptr;
}

bool args_matches_present(const CmdMatches *matches, const char *id)
{
    const ArgMatch *m = match_of(matches, id);
    if (!m) {
        return false;
    }
    return m->explicit_present || m->n_values > 0;
}

size_t args_matches_count(const CmdMatches *matches, const char *id)
{
    const ArgMatch *m = match_of(matches, id);
    return m ? m->count : 0;
}

const char *args_matches_get(const CmdMatches *matches, const char *id)
{
    const ArgMatch *m = match_of(matches, id);
    if (!m || m->n_values == 0) {
        return nullptr;
    }
    return m->values[m->n_values - 1];
}

const char *const *args_matches_values(const CmdMatches *matches, const char *id, size_t *count)
{
    const ArgMatch *m = match_of(matches, id);
    if (!m || m->n_values == 0) {
        if (count) {
            *count = 0;
        }
        return nullptr;
    }
    if (count) {
        *count = m->n_values;
    }
    return m->values;
}

// Typed getters (string-based; sufficient for the application)
static bool parse_bool(const char *s, bool *out)
{
    if (!s || !out) {
        return false;
    }
    if (std::strcmp(s, "1") == 0 || std::strcmp(s, "true") == 0 || std::strcmp(s, "yes") == 0 ||
        std::strcmp(s, "on") == 0) {
        *out = true;
        return true;
    }
    if (std::strcmp(s, "0") == 0 || std::strcmp(s, "false") == 0 || std::strcmp(s, "no") == 0 ||
        std::strcmp(s, "off") == 0) {
        *out = false;
        return true;
    }
    return false;
}

bool args_matches_get_bool(const CmdMatches *matches, const char *id, bool *out)
{
    const ArgMatch *m = match_of(matches, id);
    if (!m || !out) {
        return false;
    }
    if (m->spec && m->spec->action == FLTKR_ARG_SET_TRUE) {
        *out = m->explicit_present;
        return true;
    }
    if (m->spec && m->spec->action == FLTKR_ARG_SET_FALSE) {
        *out = !m->explicit_present;
        return true;
    }
    const char *s = args_matches_get(matches, id);
    return parse_bool(s, out);
}

bool args_matches_get_i64(const CmdMatches *matches, const char *id, int64_t *out)
{
    const char *s = args_matches_get(matches, id);
    if (!s || !out) {
        return false;
    }
    char *end = nullptr;
    const long long v = std::strtoll(s, &end, 10);
    if (end == s || *end != '\0') {
        return false;
    }
    *out = static_cast<int64_t>(v);
    return true;
}

bool args_matches_get_u64(const CmdMatches *matches, const char *id, uint64_t *out)
{
    const char *s = args_matches_get(matches, id);
    if (!s || !out) {
        return false;
    }
    char *end = nullptr;
    const unsigned long long v = std::strtoull(s, &end, 10);
    if (end == s || *end != '\0') {
        return false;
    }
    *out = static_cast<uint64_t>(v);
    return true;
}

bool args_matches_get_i32(const CmdMatches *matches, const char *id, int32_t *out)
{
    int64_t v;
    if (!args_matches_get_i64(matches, id, &v) || !out) {
        return false;
    }
    *out = static_cast<int32_t>(v);
    return true;
}

bool args_matches_get_u32(const CmdMatches *matches, const char *id, uint32_t *out)
{
    uint64_t v;
    if (!args_matches_get_u64(matches, id, &v) || !out) {
        return false;
    }
    *out = static_cast<uint32_t>(v);
    return true;
}

bool args_matches_get_u16(const CmdMatches *matches, const char *id, uint16_t *out)
{
    uint64_t v;
    if (!args_matches_get_u64(matches, id, &v) || !out) {
        return false;
    }
    *out = static_cast<uint16_t>(v);
    return true;
}

bool args_matches_get_f64(const CmdMatches *matches, const char *id, double *out)
{
    const char *s = args_matches_get(matches, id);
    if (!s || !out) {
        return false;
    }

    char *end = nullptr;
    const double v = std::strtod(s, &end);
    if (end == s || *end != '\0') {
        return false;
    }
    *out = v;

    return true;
}

const ProgramCmd *args_matches_subcommand(const CmdMatches *matches)
{
    return matches ? matches->subcommand : nullptr;
}

const CmdMatches *args_matches_child(const CmdMatches *matches)
{
    return matches ? matches->child : nullptr;
}

} // namespace FLTKRetro
