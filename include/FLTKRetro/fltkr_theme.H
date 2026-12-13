// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_theme.H
 * The theme: color roles, built-in schemes, the font, and Turbo Vision box and label types.
 *
 * A scheme maps each @ref FLTKRetro::Role (what a color is used for) to a @ref FLTKRetro::Color
 * in the 16-color palette. Six schemes are built in (`classic`, `turbo`,
 * `mono`, `synthwave84`, `phosphor-night`, `pink-kitty`); theme files
 * (@ref fltkr_theme_file.H) replace or add to them.
 *
 * @code
 * FLTKRetro::init_theme("classic");            // once, before creating windows
 * w->color(FLTKRetro::fl(FLTKRetro::Role::DialogBg));
 * FLTKRetro::style(widget);                    // theme a widget tree
 * FLTKRetro::set_scheme("turbo"); FLTKRetro::restyle_all();   // switch at runtime
 * @endcode
 */

#pragma once
#include <FLTKRetro/fltkr_palette.H>
#include <FLTKRetro/FLTKRetro_Rect.H>

#include <FL/Enumerations.H>

#include <string>
#include <vector>

class Fl_Menu_;
class Fl_Widget;

namespace FLTKRetro {

/**
 * Where a widget sits. Panes come in the three Turbo Vision window kinds:
 * document windows, tool windows, and gray dialog-like windows.
 */
enum class Surface {
    Window,  ///< Document windows (editor, output).
    Tool,    ///< Tool windows (project tree, lists).
    Dialog   ///< Dialogs and dialog-like panes.
};

/** A color role: what a palette color is used for in the current scheme. */
enum class Role {
    // Desktop (behind the panes)
    Desktop,             ///< Desktop background.
    DesktopDots,         ///< Desktop pattern dots.
    // Menu bar, pull-down menus and the status line
    MenuBg,              ///< Menu bar and pull-down background.
    MenuText,            ///< Menu item text.
    MenuHotkey,          ///< Menu hotkey letter.
    MenuSelBg,           ///< Selected menu item background.
    MenuSelText,         ///< Selected menu item text.
    MenuDisabled,        ///< Disabled menu item text.
    StatusBg,            ///< Status line background.
    StatusText,          ///< Status line text.
    StatusHotkey,        ///< Status line hotkey letter.
    // Document windows (editor, output)
    WinBg,               ///< Document window background.
    WinText,             ///< Document window text.
    WinFrame,            ///< Inactive document frame.
    WinFrameActive,      ///< Active document frame.
    WinTitle,            ///< Document title text.
    WinIcon,             ///< Document title-bar icons.
    WinSelBg,            ///< Document selection background.
    WinSelText,          ///< Document selection text.
    // Tool windows (project tree, lists)
    ToolBg,              ///< Tool window background.
    ToolText,            ///< Tool window text.
    ToolFrame,           ///< Inactive tool frame.
    ToolFrameActive,     ///< Active tool frame.
    ToolTitle,           ///< Tool title text.
    ToolIcon,            ///< Tool title-bar icons.
    ToolSelBg,           ///< Tool selection background.
    ToolSelText,         ///< Tool selection text.
    // Dialogs and gray panes
    DialogBg,            ///< Dialog background.
    DialogText,          ///< Dialog text.
    DialogFrame,         ///< Dialog frame.
    DialogTitle,         ///< Dialog title text.
    DialogIcon,          ///< Dialog title-bar icons.
    // Controls inside dialogs
    Hotkey,              ///< Form and label hotkey letter.
    ButtonFace,          ///< Raised button face.
    ButtonDown,          ///< Pressed button face.
    ButtonText,          ///< Button label text.
    ButtonHotkey,        ///< Button hotkey letter.
    ButtonDefaultFace,   ///< Default-button face.
    ButtonDefaultText,   ///< Default-button label text.
    ButtonDisabledText,  ///< Disabled button text.
    ButtonShadow,        ///< Button drop shadow.
    LampOn,              ///< Light-button lamp when on.
    InputBg,             ///< Input field background.
    InputText,           ///< Input field text.
    InputSelBg,          ///< Input selection background.
    InputSelText,        ///< Input selection text.
    ListBg,              ///< List background.
    ListText,            ///< List text.
    ListSelBg,           ///< List selection background.
    ListSelText,         ///< List selection text.
    ClusterBg,           ///< Check/radio cluster background.
    ClusterText,         ///< Check/radio label text.
    ClusterMark,         ///< Check mark or radio dot.
    ScrollTrack,         ///< Scrollbar track.
    ScrollKnob,          ///< Scrollbar knob and arrows.
    ProgressBg,          ///< Progress bar track.
    ProgressBar,         ///< Progress bar fill.
    TooltipBg,           ///< Tooltip background.
    TooltipText,         ///< Tooltip text.
    Disabled,            ///< Disabled control text.
    // Editor syntax colors (on WinBg)
    EditorText,          ///< Ordinary editor text.
    EditorKeyword,       ///< Editor keyword.
    EditorComment,       ///< Editor comment.
    EditorString,        ///< Editor string.
    EditorNumber,        ///< Editor number.
    EditorPreproc,       ///< Editor preprocessor directive.
    EditorSelBg,         ///< Editor selection background.
    // Output / messages view (on WinBg)
    MsgText,             ///< Ordinary log line.
    MsgError,            ///< Error log line.
    MsgWarning,          ///< Warning log line.
    MsgNote,             ///< Note log line.
    // Inline code (a badge on any surface)
    CodeBg,              ///< Inline code badge background.
    CodeText,            ///< Inline code badge text.
    Count                ///< Number of roles; not itself a color role.
};

constexpr int ROLE_COUNT = static_cast<int>(Role::Count);   ///< Number of real color roles.

/**
 * The identifier of @p r, e.g. `"MenuSelBg"`.
 * @param[in] r A color role.
 * @return A static string, or `"?"` if @p r is out of range.
 */
const char *role_name(Role r);

/**
 * The theme-file key of @p r, e.g. `"menu_sel_bg"`.
 * @param[in] r A color role.
 * @return The key in `snake_case`.
 */
std::string role_key(Role r);

/**
 * A short display label of @p r, e.g. `"Menu selected background"`.
 * @param[in] r A color role.
 * @return A capitalized phrase.
 */
std::string role_label(Role r);

/**
 * The group heading of @p r, e.g. `"Menus and status line"`.
 * @param[in] r A color role.
 * @return A static string.
 */
const char *role_group(Role r);

/**
 * Look up a role by key or name, any case, with `_` ignored (`"menu_sel_bg"`, `"MenuSelBg"`).
 * @param[in] key Theme-file key or @ref role_name.
 * @param[out] out Receives the role on success; must not be null then.
 * @return true if @p key matches a role.
 */
bool role_from_key(const std::string &key, Role *out);

/** A named mapping of every @ref Role to a @ref Color, plus optional palette RGB overrides. */
struct Scheme {
    std::string id;                        ///< For `--scheme` and the file name, e.g. `"classic"`.
    std::string name;                      ///< For menus, e.g. `"Borland Classic (blue)"`.
    std::string description;               ///< One-line description.
    std::string base;                      ///< Built-in scheme this one starts from.
    Color roles[ROLE_COUNT];               ///< Palette color for each role.
    unsigned palette[PALETTE_SIZE];        ///< `0xRRGGBB` of the 16 colors (the base's unless overridden).
};

/**
 * RGB of @p c in @p s's base scheme.
 *
 * That is the standard CGA value, except for a base such as `synthwave84`
 * that remaps the palette.
 * @param[in] s The scheme whose base is used.
 * @param[in] c A palette color.
 * @return `0xRRGGBB`.
 */
unsigned base_rgb(const Scheme &s, Color c);

/**
 * Whether @p s gives @p c a different RGB than @ref base_rgb.
 * @param[in] s The scheme to test.
 * @param[in] c A palette color.
 * @return true if the palette entry is overridden.
 */
bool palette_overridden(const Scheme &s, Color c);

/**
 * The six built-in schemes: `classic`, `turbo`, `mono`, `synthwave84`, `phosphor-night`, `pink-kitty`.
 * @return A reference to a static list.
 */
const std::vector<const Scheme *> &builtin_schemes();

/**
 * The built-in ids as a phrase: `"classic, turbo, mono, synthwave84, phosphor-night or pink-kitty"`.
 * @return A display string for help text.
 */
std::string builtin_ids();

/**
 * A built-in scheme by id, or nullptr.
 * @param[in] id Scheme id, e.g. `"classic"`.
 * @return A pointer into @ref builtin_schemes, or nullptr.
 */
const Scheme *builtin_scheme(const std::string &id);

/**
 * The schemes to choose from.
 *
 * The built-in ones, unless @ref set_schemes gave a theme of the same id,
 * then the other themes sorted by name. Pointers last until the next
 * @ref set_schemes.
 * @return The current choosable list.
 */
const std::vector<const Scheme *> &schemes();

/**
 * Replace the choosable list with the built-ins, overridden or extended by @p themes.
 *
 * An empty @p themes list leaves only the built-ins. Pointers previously
 * returned by @ref schemes or @ref find_scheme are then invalid; @ref scheme
 * itself stays valid.
 * @param[in] themes Theme-file schemes (may be empty).
 */
void set_schemes(const std::vector<Scheme> &themes);

/**
 * A choosable scheme by id, or nullptr.
 * @param[in] id Scheme id.
 * @return A pointer that lasts until the next @ref set_schemes, or nullptr.
 */
const Scheme *find_scheme(const std::string &id);

/**
 * The current scheme.
 *
 * The object stays valid across @ref set_schemes; @ref use_scheme and
 * @ref set_scheme replace its contents.
 * @return A reference to the current scheme.
 */
const Scheme &scheme();

/**
 * Whether every role in @p s has a color (none left unset).
 * @param[in] s The scheme to test.
 * @param[out] missing Optional name of the first unset role.
 * @return true if all @ref ROLE_COUNT roles are set.
 */
bool scheme_complete(const Scheme &s, std::string *missing = nullptr);

/**
 * Palette color of @p r in the current scheme.
 * @param[in] r A color role.
 * @return The mapped @ref Color.
 */
Color role(Role r);

/**
 * @c Fl_Color (colormap slot) of @p r in the current scheme.
 * @param[in] r A color role.
 * @return A colormap @c Fl_Color; valid after @ref init_theme or @ref install_palette.
 */
Fl_Color fl(Role r);

/**
 * Install the palette, box and label types, the font, and the scheme.
 *
 * Call once before creating windows. A null or empty @p scheme_id / @p font_id,
 * and a @p font_size of 0, select the defaults (classic, IBM VGA 8x16 at 16).
 * Returns false, with the reason in @p error, for an unknown scheme or a font
 * that cannot be used; the defaults are used instead.
 * @param[in] scheme_id Scheme id, or null/empty for classic.
 * @param[in] font_id Font id, or null/empty for the default VGA face.
 * @param[in] font_size Size in pixels, or 0 for the face's default.
 * @param[out] error Optional reason when the result is false.
 * @return true if the requested scheme and font were applied.
 * @see set_font, use_scheme
 */
bool init_theme(const char *scheme_id = nullptr, const char *font_id = nullptr, int font_size = 0,
                std::string *error = nullptr);

/**
 * Make the choosable scheme @p id current; then call @ref restyle_all.
 * @param[in] id Scheme id.
 * @return true if @p id was found and applied.
 */
bool set_scheme(const std::string &id);

/**
 * Apply any scheme, e.g. a preview: its roles and its palette.
 *
 * The standard colors are used unless the scheme overrides some. Then call
 * @ref restyle_all.
 * @param[in] s The scheme to apply.
 */
void use_scheme(const Scheme &s);

/**
 * Box type for a raised button: flat face, drop shadow below and right.
 * @return A registered @c Fl_Boxtype; valid after @ref init_theme.
 */
Fl_Boxtype BUTTON_BOX();

/**
 * Box type for a pressed button: the face moves onto the shadow.
 *
 * The hole the face leaves is filled with the parent color
 * (@ref button_behind).
 * @return A registered @c Fl_Boxtype; valid after @ref init_theme.
 */
Fl_Boxtype BUTTON_DOWN_BOX();

/**
 * Box type for a pull-down menu: single-line frame inside, plus a shadow.
 * @return A registered @c Fl_Boxtype; valid after @ref init_theme.
 */
Fl_Boxtype MENU_BOX();

/**
 * Down box of @c Fl_Check_Button: `"[X]"`.
 * @return A registered @c Fl_Boxtype; valid after @ref init_theme.
 */
Fl_Boxtype CHECK_BOX();

/**
 * Down box of @c Fl_Round_Button: `"(o)"`.
 * @return A registered @c Fl_Boxtype; valid after @ref init_theme.
 */
Fl_Boxtype RADIO_BOX();

/**
 * Light shade, the text-mode `"░"` (tracks, desktop).
 * @return A registered @c Fl_Boxtype; valid after @ref init_theme.
 */
Fl_Boxtype SHADE_BOX();

/**
 * Scroll bar knob and arrows: `"■"` with a track-colored rim.
 * @return A registered @c Fl_Boxtype; valid after @ref init_theme.
 */
Fl_Boxtype KNOB_BOX();

/**
 * The square lamp of an @c Fl_Light_Button, inset by half a cell from the face.
 *
 * The same margin is used above, below, and to the left. @c Fl_Light_Button
 * asks for a tall, narrow @c FL_THIN_DOWN_BOX; @ref is_lamp_box is true when
 * that box belongs to the face, including when the face has moved onto its
 * shadow (pressed). @ref lamp_rect is then the square; otherwise the groove
 * is left as asked.
 * @param[in] face The button face, in pixels.
 * @return The lamp rectangle, in pixels.
 */
Rect lamp_rect(const Rect &face);

/**
 * Whether the groove @c Fl_Light_Button asked for is the lamp of @p face.
 * @param[in] face The button face, in pixels.
 * @param[in] asked The rectangle FLTK asked to draw, in pixels.
 * @return true if @p asked should be drawn as the square lamp.
 * @see lamp_rect
 */
bool is_lamp_box(const Rect &face, const Rect &asked);

/**
 * The face inside a push, toggle, repeat, or default button's widget box.
 *
 * When @p down is false the face sits at the top-left; when true it has
 * moved onto the shadow by @ref metrics::shadow pixels. The label (and a
 * light-button lamp) sit on this rectangle.
 * @param[in] box The widget rectangle, in pixels.
 * @param[in] down Whether the face is in the pressed position.
 * @return The face rectangle, in pixels.
 */
Rect button_face(const Rect &box, bool down);

/**
 * Color of the hole around a pressed face.
 *
 * The first ancestor with a box other than @c FL_NO_BOX, or @ref Role::DialogBg
 * if there is none. The down box fills that hole itself, because FLTK often
 * redraws only the button.
 * @param[in] w The button (or a widget inside it); may be null (then DialogBg).
 * @return The color behind the face.
 */
Fl_Color button_behind(const Fl_Widget *w);

/**
 * Bounding box of the dotted focus ring: 1 px inside the face on every side.
 *
 * For a raised or pressed button. @c fl_focus_rect() gets
 * `(r.x, r.y, r.w - 1, r.h - 1)`, the same adjustment FLTK's default
 * box-focus path uses.
 * @param[in] box The widget rectangle, in pixels.
 * @param[in] down Whether the face is in the pressed position.
 * @return The ring's outer rectangle, in pixels.
 * @see button_face
 */
Rect button_focus_rect(const Rect &box, bool down);

/**
 * Turn form-widget hotkeys on or off (off by default).
 *
 * Menus and the status line always show and take their hotkeys. Form widgets
 * (buttons, check and radio buttons, field labels, choices, spinners, tabs)
 * do not by default: a `&` in their label is left out and Alt+letter does not
 * jump to them. @ref form_hotkeys "form_hotkeys(true)" turns them on
 * (@ref style or @ref restyle_all afterward applies it to existing widgets).
 *
 * Plain @c Fl_Tabs matches a page's `&` letter whatever the label flags say,
 * so while they are off @ref style takes the `&` out of its page labels
 * (`"&Lists"` reads back as `"Lists"`) and puts it back when they are turned on.
 * @param[in] on true to show and honor form hotkeys.
 */
void form_hotkeys(bool on);

/**
 * Whether form-widget hotkeys are on (they start off).
 * @return The current setting.
 */
bool form_hotkeys();

/**
 * Label type for menu items: `&x` draws x in the hotkey color instead of underlining it.
 *
 * Uses @ref Role::MenuHotkey, including for selected and disabled items.
 * @return A registered @c Fl_Labeltype; valid after @ref init_theme.
 */
Fl_Labeltype MENU_LABEL();

/**
 * Label type for push buttons (@ref Role::ButtonHotkey).
 *
 * The hotkey is shown only when @ref form_hotkeys is on.
 * @return A registered @c Fl_Labeltype; valid after @ref init_theme.
 */
Fl_Labeltype BUTTON_LABEL();

/**
 * Label type for labels, check/radio buttons, and tabs (@ref Role::Hotkey).
 *
 * The hotkey is shown only when @ref form_hotkeys is on.
 * @return A registered @c Fl_Labeltype; valid after @ref init_theme.
 */
Fl_Labeltype HOTKEY_LABEL();

/**
 * Label type for a counter, choice, or spinner on surface @p s.
 *
 * Drawn in the surface's text color, so @c labelcolor() can be the arrow
 * color. The hotkey is shown only when @ref form_hotkeys is on.
 * @param[in] s The surface the field sits on.
 * @return A registered @c Fl_Labeltype; valid after @ref init_theme.
 */
Fl_Labeltype FIELD_LABEL(Surface s);

/**
 * A widget that themes itself (custom views).
 *
 * @ref style calls @ref apply_theme instead of styling the widget, and does
 * not look at its children.
 */
class Themed {
public:
    virtual ~Themed() = default;   ///< Virtual destructor for subclasses.

    /** Apply the current scheme to this view (colors, style table, and so on). */
    virtual void apply_theme() = 0;

    /**
     * Copy user state from @p old when a view is replaced.
     *
     * @ref Desktop::rebuild (after a font change) replaces every view with a
     * new one of the same kind; the new view takes over what the user should
     * not lose from the old one (text, scroll position). Does nothing by default.
     * @param[in] old The widget being replaced; may be null or a different type.
     */
    virtual void take_over(Fl_Widget *old) { (void)old; }
};

/**
 * Theme a widget and its children for the surface they sit on.
 *
 * Panes and dialogs pass their own surface down. @c Fl_Menu_ items must be
 * added (not a const static array), because their label type is changed.
 * Must be called from the FLTK main thread.
 * @param[in] w Root of the tree; may be null (no-op).
 * @param[in] s Surface colors to apply.
 */
void style(Fl_Widget *w, Surface s = Surface::Dialog);

/**
 * Theme every open window, after @ref set_scheme or @ref use_scheme.
 *
 * Must be called from the FLTK main thread.
 */
void restyle_all();

/**
 * Set only the items' label type; safe to call inside @c draw().
 * @param[in] m A menu; may be null (no-op).
 */
void style_menu_items(const Fl_Menu_ *m);

/**
 * Background color of surface @p s (used by @ref style and views).
 * @param[in] s A surface.
 * @return A colormap @c Fl_Color.
 */
Fl_Color surface_bg(Surface s);

/**
 * Text color of surface @p s (used by @ref style and views).
 * @param[in] s A surface.
 * @return A colormap @c Fl_Color.
 */
Fl_Color surface_text(Surface s);

} // namespace FLTKRetro
