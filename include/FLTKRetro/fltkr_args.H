// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_args.H
 * Low-level command-line parser used by @ref FLTKRetro::Args.
 *
 * The @ref FLTKRetro::ProgramArg / @ref FLTKRetro::ProgramCmd / @ref FLTKRetro::CmdMatches API is implemented
 * in C++. Schema structs are caller-owned and are not allocated by the
 * parser. Match results are owned by the parser; free them with
 * @ref FLTKRetro::args_matches_free.
 */

#pragma once

#include <cstddef>
#include <cstdio>
#include <cstdint>

namespace FLTKRetro {

/** What happens when an option is seen on the command line. */
enum ArgAction {
    FLTKR_ARG_SET = 0,     ///< Replace the option's value.
    FLTKR_ARG_APPEND,      ///< Append another value.
    FLTKR_ARG_SET_TRUE,    ///< Flag: present means true.
    FLTKR_ARG_SET_FALSE,   ///< Flag: present means false.
    FLTKR_ARG_COUNT,       ///< Count how many times the option appears.
    FLTKR_ARG_HELP,        ///< Print help and stop.
    FLTKR_ARG_VERSION      ///< Print the version and stop.
};

/** How an option value is interpreted. */
enum ArgValueKind {
    FLTKR_VALUE_STRING = 0,  ///< A string.
    FLTKR_VALUE_BOOL,        ///< A boolean (`1`/`true`/`yes`/`on` or `0`/`false`/`no`/`off`).
    FLTKR_VALUE_I64,         ///< A signed 64-bit integer.
    FLTKR_VALUE_U64,         ///< An unsigned 64-bit integer.
    FLTKR_VALUE_I32,         ///< A signed 32-bit integer.
    FLTKR_VALUE_U32,         ///< An unsigned 32-bit integer.
    FLTKR_VALUE_U16,         ///< An unsigned 16-bit integer.
    FLTKR_VALUE_F64          ///< A floating-point number.
};

/** Result of @ref FLTKRetro::args_command_parse. */
enum ArgsStatus {
    FLTKR_ARGS_OK = 0,     ///< Parsed successfully.
    FLTKR_ARGS_HELP,       ///< `--help` (or `-h`) was requested.
    FLTKR_ARGS_VERSION,    ///< `--version` (or `-V`) was requested.
    FLTKR_ARGS_MISSING,    ///< A required option or value was missing.
    FLTKR_ARGS_UNKNOWN,    ///< An unknown option was given.
    FLTKR_ARGS_INVALID,    ///< A value could not be parsed or was not in @ref ProgramArg::possible.
    FLTKR_ARGS_CONFLICT,   ///< Two options that @ref ProgramArg::conflicts forbids were both given.
    FLTKR_ARGS_EXTRA       ///< An unexpected positional argument was given.
};

/**
 * One option, flag, or positional argument in a @ref ProgramCmd schema.
 *
 * The struct and every string it points to are owned by the caller and must
 * outlive the parse call. Use @ref args_flag, @ref args_option,
 * @ref args_positional, or @ref args_count to fill one in.
 */
struct ProgramArg {
    const char *id = nullptr;              ///< Internal id used in match queries.
    char short_name = 0;                   ///< One-letter switch, or 0 for none.
    const char *long_name = nullptr;       ///< Long name without the leading dashes; may be null.
    const char *help = nullptr;            ///< Help text; may be null.
    const char *value_name = nullptr;      ///< Placeholder in the help, e.g. `"NAME"`; may be null.
    const char *default_value = nullptr;   ///< Default when the option is omitted; may be null.
    const char *const *possible = nullptr; ///< Allowed values, null-terminated; null means any.
    const char *conflicts = nullptr;       ///< Id of an option that cannot appear with this one.
    const char *requires_id = nullptr;     ///< Id of an option that must appear with this one.
    ArgAction action = FLTKR_ARG_SET;         ///< What to do when the option is seen.
    ArgValueKind kind = FLTKR_VALUE_STRING;   ///< How to interpret the value.
    bool required = false;                 ///< Whether the option or positional must be present.
    bool positional = false;               ///< True for a positional argument.
};

/**
 * A command schema: name, help text, and a table of @ref ProgramArg.
 *
 * The struct and the arrays it points to are owned by the caller and must
 * outlive the parse call. @ref subs is unused in this subset.
 */
struct ProgramCmd {
    const char *name = nullptr;            ///< Program name used in usage and version lines.
    const char *title = nullptr;           ///< Display name; the help starts with it and the version.
    const char *about = nullptr;           ///< One-line description for the help.
    const char *version = nullptr;         ///< Version string; also enables `-V` / `--version`.
    const ProgramArg *args = nullptr;      ///< Option table; may be null if @ref n_args is 0.
    size_t n_args = 0;                     ///< Number of entries in @ref args.
    const ProgramCmd *subs = nullptr;      ///< Subcommands; unused in this subset.
    size_t n_subs = 0;                     ///< Number of entries in @ref subs.
};

/**
 * One option's match: the schema entry, how often it appeared, and its values.
 *
 * Storage for @ref values is owned by the enclosing @ref CmdMatches.
 */
struct ArgMatch {
    const ProgramArg *spec = nullptr;      ///< Schema entry; points into the caller's @ref ProgramCmd.
    bool explicit_present = false;         ///< True if the option appeared on the command line.
    size_t count = 0;                      ///< Number of times it appeared (@ref FLTKR_ARG_COUNT).
    const char **values = nullptr;         ///< Value strings; owned by @ref CmdMatches.
    size_t n_values = 0;                   ///< Number of entries in @ref values.
    size_t capacity = 0;                   ///< Allocated length of @ref values.
};

/** Parse results for one @ref ProgramCmd; free with @ref FLTKRetro::args_matches_free. */
struct CmdMatches {
    const ProgramCmd *command = nullptr;     ///< The schema that was parsed.
    const ProgramCmd *subcommand = nullptr;  ///< Selected subcommand, if any (unused in this subset).
    CmdMatches *child = nullptr;             ///< Matches for @ref subcommand, if any.
    ArgMatch *items = nullptr;               ///< Per-option matches; owned by this struct.
    size_t n_items = 0;                      ///< Number of entries in @ref items.
};

/**
 * A boolean flag (`--long` / `-short`); @ref FLTKR_ARG_SET_TRUE, @ref FLTKR_VALUE_BOOL.
 * @param[in] id Internal id.
 * @param[in] short_name One-letter switch, or 0.
 * @param[in] long_name Long name without dashes; may be null.
 * @param[in] help Help text; may be null.
 * @return A filled @ref ProgramArg (caller-owned strings).
 */
ProgramArg args_flag(const char *id, char short_name, const char *long_name, const char *help);

/**
 * A value option (`--long VALUE` / `-short VALUE`); @ref FLTKR_ARG_SET.
 * @param[in] id Internal id.
 * @param[in] short_name One-letter switch, or 0.
 * @param[in] long_name Long name without dashes; may be null.
 * @param[in] help Help text; may be null.
 * @param[in] kind How to interpret the value.
 * @return A filled @ref ProgramArg (caller-owned strings).
 */
ProgramArg args_option(const char *id, char short_name, const char *long_name,
                       const char *help, ArgValueKind kind);

/**
 * A positional argument; @ref ProgramArg::positional is set.
 * @param[in] id Internal id.
 * @param[in] value_name Placeholder in the help; may be null.
 * @param[in] help Help text; may be null.
 * @param[in] kind How to interpret the value.
 * @return A filled @ref ProgramArg (caller-owned strings).
 */
ProgramArg args_positional(const char *id, const char *value_name, const char *help,
                           ArgValueKind kind);

/**
 * A counter option (`-vvv`); @ref FLTKR_ARG_COUNT, @ref FLTKR_VALUE_U64.
 * @param[in] id Internal id.
 * @param[in] short_name One-letter switch, or 0.
 * @param[in] long_name Long name without dashes; may be null.
 * @param[in] help Help text; may be null.
 * @return A filled @ref ProgramArg (caller-owned strings).
 */
ProgramArg args_count(const char *id, char short_name, const char *long_name, const char *help);

/**
 * Set whether @p arg is required. No-op if @p arg is null.
 * @param[in,out] arg The schema entry to update.
 * @param[in] required true if the option or positional must be present.
 */
void args_required(ProgramArg *arg, bool required);

/**
 * Set the default value string (caller-owned). No-op if @p arg is null.
 * @param[in,out] arg The schema entry to update.
 * @param[in] value Default text; may be null.
 */
void args_default(ProgramArg *arg, const char *value);

/**
 * Set the allowed values (null-terminated, caller-owned). No-op if @p arg is null.
 * @param[in,out] arg The schema entry to update.
 * @param[in] values Allowed strings, or null for any.
 */
void args_possible(ProgramArg *arg, const char *const *values);

/**
 * Set the id of an option that cannot appear with @p arg. No-op if @p arg is null.
 * @param[in,out] arg The schema entry to update.
 * @param[in] id Conflicting option id; may be null.
 */
void args_conflicts(ProgramArg *arg, const char *id);

/**
 * Set the id of an option that must appear with @p arg. No-op if @p arg is null.
 * @param[in,out] arg The schema entry to update.
 * @param[in] id Required option id; may be null.
 */
void args_requires(ProgramArg *arg, const char *id);

/**
 * Parse @p argv against a command schema.
 *
 * On @ref FLTKR_ARGS_OK, @p out owns match storage (release with
 * @ref args_matches_free). On any other status, @p out is zeroed and nothing
 * is owned. @p err receives a short message when it is not null and
 * @p err_size is greater than 0.
 *
 * `-h` / `--help` and, when @ref ProgramCmd::version is set, `-V` /
 * `--version` are recognized even if they are not in the schema.
 * @param[in] command The schema; must not be null.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector; @p argv[0] is the program name.
 * @param[out] out Receives matches on success; may be null (then they are discarded).
 * @param[out] err Optional error buffer, written on failure.
 * @param[in] err_size Size of @p err in bytes.
 * @return A status code; @ref FLTKR_ARGS_OK only when the command should run.
 */
ArgsStatus args_command_parse(const ProgramCmd *command, int argc, char **argv,
                              CmdMatches *out, char *err, size_t err_size);

/**
 * Write usage, about text, and option help for @p command to @p out.
 *
 * No-op if @p command or @p out is null. `-h` / `--help` (and `-V` /
 * `--version` when a version string is set) are listed unless the schema
 * already defines those names.
 * @param[in] command The schema.
 * @param[in] out Output stream.
 */
void args_command_write_help(const ProgramCmd *command, FILE *out);

/**
 * Free match storage in @p matches and zero its pointers. No-op if @p matches is null.
 * @param[in,out] matches The result of a successful @ref args_command_parse.
 */
void args_matches_free(CmdMatches *matches);

/**
 * Whether option @p id is present or has a default value.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @return true if the option appeared or has stored values.
 */
bool args_matches_present(const CmdMatches *matches, const char *id);

/**
 * How many times option @p id appeared (@ref FLTKR_ARG_COUNT).
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @return The count, or 0 if @p id was not found.
 */
size_t args_matches_count(const CmdMatches *matches, const char *id);

/**
 * The last string value of option @p id.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @return The last value, or nullptr if none.
 */
const char *args_matches_get(const CmdMatches *matches, const char *id);

/**
 * All string values of option @p id.
 *
 * The returned array is owned by @p matches and stays valid until
 * @ref FLTKRetro::args_matches_free.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] count Optional number of values; set to 0 when there are none.
 * @return The value array, or nullptr if none.
 */
const char *const *args_matches_values(const CmdMatches *matches, const char *id, size_t *count);

/**
 * Read option @p id as a boolean.
 *
 * For @ref FLTKR_ARG_SET_TRUE / @ref FLTKR_ARG_SET_FALSE this is whether the flag
 * was present (inverted for @ref FLTKR_ARG_SET_FALSE). Otherwise the last value
 * is parsed (`1`/`true`/`yes`/`on` or `0`/`false`/`no`/`off`).
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if a value was written.
 */
bool args_matches_get_bool(const CmdMatches *matches, const char *id, bool *out);

/**
 * Read the last value of @p id as a signed 64-bit integer.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if a value was written.
 */
bool args_matches_get_i64(const CmdMatches *matches, const char *id, int64_t *out);

/**
 * Read the last value of @p id as an unsigned 64-bit integer.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if a value was written.
 */
bool args_matches_get_u64(const CmdMatches *matches, const char *id, uint64_t *out);

/**
 * Read the last value of @p id as a signed 32-bit integer.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if a value was written.
 */
bool args_matches_get_i32(const CmdMatches *matches, const char *id, int32_t *out);

/**
 * Read the last value of @p id as an unsigned 32-bit integer.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if a value was written.
 */
bool args_matches_get_u32(const CmdMatches *matches, const char *id, uint32_t *out);

/**
 * Read the last value of @p id as an unsigned 16-bit integer.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if a value was written.
 */
bool args_matches_get_u16(const CmdMatches *matches, const char *id, uint16_t *out);

/**
 * Read the last value of @p id as a floating-point number.
 * @param[in] matches Parse results; may be null.
 * @param[in] id Option id.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if a value was written.
 */
bool args_matches_get_f64(const CmdMatches *matches, const char *id, double *out);

/**
 * The selected subcommand, if any (unused in this subset).
 * @param[in] matches Parse results; may be null.
 * @return The subcommand schema, or nullptr.
 */
const ProgramCmd *args_matches_subcommand(const CmdMatches *matches);

/**
 * Matches for the selected subcommand, if any (unused in this subset).
 * @param[in] matches Parse results; may be null.
 * @return The child matches, or nullptr.
 */
const CmdMatches *args_matches_child(const CmdMatches *matches);

} // namespace FLTKRetro

