/* ================================================================ modules & settings
 * Everything the user can change is a Setting that belongs to a Module. Real modules (FPS, Zoom...) show in the
 * module grid; "settings pages" (General, Themes, Fonts...) are hidden modules shown in the Settings Center. That
 * way every option gets the same widgets, search, reset, favorites, profiles and persistence for free. */
enum { ST_BOOL, ST_SLIDER, ST_CHOICE, ST_COLOR, ST_KEY, ST_TEXT, ST_HEADER, ST_FONT };
typedef struct Setting {
    const char *name; int type; float v, def, mn, mx, step; const char *const *opts; int nopt; const char *fmt;
    uint32_t c, cdef; char str[48], strdef[48]; const char *desc;
    unsigned char hidden, fav;
    struct Setting *dep; float depneed;       /* row is only active while dep's value == depneed */
} Setting;
enum { CAT_ALL, CAT_HUD, CAT_RENDER, CAT_UTIL, CAT_SYS, CAT_OPT, NCAT, CAT_SET = 9 };
static const char *const cat_names[NCAT] = {"All modules", "HUD", "Render", "Utility", "System", "Optimization"};
#define MAXS 48
typedef struct {
    const char *id, *name, *desc; int cat, toggleable, hud, on, def_on, extra;
    float x, y, dx, dy;
    float bx, by, bw, bh;
    float t_on, t_list, t_hover, t_vis;
    int ns, style, z, lock, held;
    Setting s[MAXS];
} Module;

#define S_BOOL(n, d, ds) {.name = n, .type = ST_BOOL, .v = d, .def = d, .mx = 1, .step = 1, .desc = ds}
#define S_SLIDER(n, d, a, b, st, f, ds) {.name = n, .type = ST_SLIDER, .v = d, .def = d, .mn = a, .mx = b, .step = st, .fmt = f, .desc = ds}
#define S_CHOICE(n, d, o, ds) {.name = n, .type = ST_CHOICE, .v = d, .def = d, .mx = (float)(sizeof(o) / sizeof(*o) - 1), .step = 1, .opts = o, .nopt = (int)(sizeof(o) / sizeof(*o)), .desc = ds}
#define S_COLOR(n, d, ds) {.name = n, .type = ST_COLOR, .c = d, .cdef = d, .desc = ds}
#define S_KEY(n, d, ds) {.name = n, .type = ST_KEY, .v = d, .def = d, .mx = 511, .step = 1, .desc = ds}
#define S_TEXT(n, d, ds) {.name = n, .type = ST_TEXT, .str = d, .strdef = d, .desc = ds}
#define S_FONT(n, ds) {.name = n, .type = ST_FONT, .desc = ds}
#define S_HEADER(n) {.name = n, .type = ST_HEADER}

static const char *const fps_fmt[] = {"FPS 60", "60 FPS", "60"};
static const char *const fps_extra[] = {"None", "Min / max", "1% low"};
static const char *const cps_fmt[] = {"CPS 7 | 3", "7 | 3 CPS", "7 | 3"};
static const char *const cross_styles[] = {"Cross", "Dot", "Circle", "Cross + dot", "T-shape", "Square"};
static const char *const sort_modes[] = {"By length", "A to Z"};
static const char *const case_modes[] = {"Normal", "lowercase", "UPPERCASE"};
static const char *const side_modes[] = {"Auto", "Left", "Right"};
static const char *const stat_layouts[] = {"Column", "Row"};
static const char *const date_fmts[] = {"Off", "DD/MM", "MM/DD", "YYYY-MM-DD", "Weekday", "Weekday DD/MM"};
static const char *const key_modes[] = {"Toggle", "Hold"};
static const char *const key_layouts[] = {"WASD", "Arrow keys"};
static const char *const anchor_x[] = {"Auto", "Left", "Center", "Right"};
static const char *const anchor_y[] = {"Auto", "Top", "Center", "Bottom"};
static const char *const aligns[] = {"Left", "Center", "Right"};
static const char *const theme_names[] = {"Ember Default", "AMOLED Black", "Midnight Blue", "Crimson", "Purple Neon", "Emerald",
                                          "Arctic", "Sunset", "Cyberpunk", "Monochrome", "Retro", "Custom"};
static const char *const grad_dirs[] = {"Horizontal", "Vertical", "Diagonal"};
static const char *const anim_presets[] = {"Smooth", "Fast", "Bouncy", "Elastic", "Fade", "Slide", "Scale", "Minimal", "None", "Custom"};
static const char *const open_anims[] = {"Fade", "Slide up", "Slide down", "Scale", "Pop", "None"};
static const char *const easings[] = {"Smooth", "Ease out", "Back", "Elastic", "Linear"};
static const char *const side_anims[] = {"Slide", "Fade", "None"};
static const char *const card_anims[] = {"Stagger", "Fade", "None"};
static const char *const hover_anims[] = {"Lift", "Glow", "Brighten", "None"};
static const char *const smooth_instant[] = {"Smooth", "Instant"};
static const char *const notif_anims[] = {"Slide", "Fade", "Pop"};
static const char *const wm_anims[] = {"Pulse", "Glow", "Gradient flow", "None"};
static const char *const notif_pos[] = {"Bottom right", "Bottom left", "Top right", "Top left", "Top center", "Bottom center"};
static const char *const cursor_styles[] = {"Arrow", "Dot", "Ring"};
static const char *const shot_dirs[] = {"Ember folder", "Pictures/Ember"};
static const char *const chime_every[] = {"Hour", "Half hour", "Quarter hour"};
static const char *const cb_types[] = {"Protanopia (red)", "Deuteranopia (green)", "Tritanopia (blue)"};
static const char *const cb_modes[] = {"Correct", "Simulate"};
static const char *const night_sched[] = {"Always", "Between hours"};
static const char *const horror_tints[] = {"Washed out", "Blood red", "Night vision", "Cold blue"};
static const char *const screen_filters[] = {"Grayscale", "Sepia", "Invert", "Night vision", "Handheld green", "Thermal", "Posterize",
                                              "Vaporwave", "Noir", "Cartoon"};
static const char *const bar_ratios[] = {"2.39:1 (cinema)", "2:1", "1.85:1", "21:9"};
static const char *const grid_types[] = {"Rule of thirds", "Center cross", "Grid"};

enum { M_GENERAL, M_APPEAR, M_THEME, M_GUI, M_HUDG, M_FONTS, M_ANIM, M_EFFECTS, M_NOTIF, M_ACCESS, M_PERF, M_ADV,
       M_WATERMARK, M_MODLIST, M_FPS, M_CPS, M_KEYS, M_CLOCK, M_SESSION, M_STATS, M_GRAPH, M_FPSREC, M_BATTERY, M_TEXT, M_TEXT2, M_TEXT3,
       M_TEXT4, M_INFO, M_CROSS, M_ZOOM, M_BRIGHT, M_COLOR, M_BLUR, M_VIGNETTE,
       M_STOPWATCH, M_TIMER, M_POMO, M_KEYHIST, M_MOUSE, M_APM, M_AFK, M_CLICKS, M_GOAL, M_COUNTDOWN, M_CALENDAR, M_NOTE, M_MVIS, M_TICKER,
       M_NET, M_TEMP, M_SYSINFO, M_PROC,
       M_SHOT, M_LIMIT, M_BREAK, M_CHIME, M_LOWFPS, M_ALARM, M_BATALERT,
       M_SHARPEN, M_CHROMA, M_PIXEL, M_GRAIN, M_CRT, M_CBLIND, M_NIGHT, M_SFILTER, M_BARS, M_GRID, M_TINT,
       M_UNCAP, M_GLTHREAD, M_NOERR, M_GBOOST,
       M_DEEPFRY, M_CLEARWATER, M_HURTCOL, M_HORROR, M_SMOOTH, M_COUNT };
#define M_FIRSTMOD M_WATERMARK
#define K_RSHIFT (16 | 256)
#define MOD(id_, name_, desc_, cat_, tog_, hud_, on_, x_, y_, ...) \
    {.id = id_, .name = name_, .desc = desc_, .cat = cat_, .toggleable = tog_, .hud = hud_, .on = on_, .x = x_, .y = y_, .style = -1, .s = {__VA_ARGS__}}
#define PAGE(id_, name_, desc_, ...) MOD(id_, name_, desc_, CAT_SET, 0, 0, 1, 0, 0, __VA_ARGS__)
#define TOGGLE S_KEY("Toggle key", 0, "Press this key in game to turn the module on or off"), \
               S_CHOICE("Key mode", 0, key_modes, "Toggle: each press flips it. Hold: on only while the key is held")
#define TEXTMOD(id_, name_, x_, y_, ex) {.id = id_, .name = name_, .desc = "Show any text on screen", .cat = CAT_HUD, .toggleable = 1, \
    .hud = 1, .x = x_, .y = y_, .style = -1, .extra = ex, .s = {S_TEXT("Text", "gg", "What to show. Up to 47 characters"), TOGGLE}}

static Module mods[M_COUNT] = {
    [M_GENERAL] = PAGE("general", "General", "Keys, behaviour and saving",
        S_HEADER("Keys"),
        S_KEY("Menu key", K_RSHIFT, "Opens and closes the Ember menu"),
        S_KEY("Settings key", 0, "Opens the Settings Center directly"),
        S_KEY("HUD editor key", 0, "Opens the HUD layout editor directly"),
        S_KEY("Next profile key", 0, "Switches to the next profile while playing"),
        S_KEY("Previous profile key", 0, "Switches to the previous profile while playing"),
        S_HEADER("Behaviour"),
        S_BOOL("Card click toggles module", 1, "On: clicking a module card toggles it. Off: clicking opens its settings"),
        S_BOOL("Remember last page", 1, "Reopen the menu on the page you were last on"),
        S_BOOL("Confirm before deleting", 1, "Ask again before deleting profiles, themes or layouts"),
        S_BOOL("Show tooltips", 1, "Show a description when you hover a setting"),
        S_SLIDER("Tooltip delay", 0.45f, 0, 2, 0.05f, "s", "How long to hover before the tooltip appears"),
        S_BOOL("Show setting descriptions", 1, "Show a short line under each setting explaining it"),
        S_HEADER("Saving"),
        S_BOOL("Autosave", 1, "Save changes automatically. Off: use the Save button at the bottom of the menu"),
        S_SLIDER("Autosave delay", 1.5f, 0.2f, 10, 0.1f, "s", "Wait this long after the last change before saving"),
        S_BOOL("Show save indicator", 1, "Show 'Saved' / 'Unsaved changes' at the bottom of the menu")),
    [M_APPEAR] = PAGE("appearance", "Appearance", "Scale, opacity and shadows",
        S_HEADER("Scale"),
        S_SLIDER("Menu scale", 1, 0.6f, 1.6f, 0.05f, "x", "Size of the whole menu"),
        S_SLIDER("Global HUD scale", 1, 0.5f, 2, 0.05f, "x", "Multiplies the size of every HUD element"),
        S_HEADER("Opacity"),
        S_SLIDER("Background dim", 0.55f, 0, 0.95f, 0.05f, "%", "How much the game is darkened behind the menu"),
        S_SLIDER("Window opacity", 1, 0.4f, 1, 0.05f, "%", "Opacity of the menu window background"),
        S_SLIDER("Sidebar opacity", 1, 0, 1, 0.05f, "%", "Opacity of the sidebar"),
        S_SLIDER("Card opacity", 1, 0.2f, 1, 0.05f, "%", "Opacity of module cards and setting rows"),
        S_SLIDER("Border opacity", 1, 0, 1, 0.05f, "%", "Opacity of card and field borders"),
        S_HEADER("Depth"),
        S_SLIDER("Shadow strength", 0.7f, 0, 1, 0.05f, "%", "Darkness of the shadow around the menu and popups"),
        S_SLIDER("Shadow size", 28, 0, 60, 1, "", "How far the shadow spreads (its blur)"),
        S_BOOL("Accent gradients", 1, "Use the theme gradient on sliders, the logo and highlights"),
        S_CHOICE("Cursor style", 0, cursor_styles, "The cursor Ember draws while the menu is open")),
    [M_THEME] = PAGE("theme", "Colors", "Every color in Ember",
        S_HEADER("Backgrounds"),
        S_COLOR("Main background", 0xFF111318, "Background of the menu window"),
        S_COLOR("Secondary background", 0xFF15171C, "Inputs, dropdowns and inset areas"),
        S_COLOR("Sidebar background", 0xFF0B0D11, "The menu's left sidebar"),
        S_COLOR("Panel background", 0xFF14161B, "Popups, the color picker and editor panels"),
        S_COLOR("Card background", 0xFF181B22, "Module cards and setting rows"),
        S_COLOR("Card hover", 0xFF1F232B, "Cards and rows under the mouse"),
        S_COLOR("Button background", 0xFF1C1F26, "Normal buttons"),
        S_COLOR("Button hover", 0xFF262A33, "Buttons under the mouse"),
        S_HEADER("Accents & text"),
        S_COLOR("Primary accent", 0xFFFF6A2B, "The main highlight color"),
        S_COLOR("Secondary accent", 0xFFFFB347, "Second highlight color, used in gradients"),
        S_COLOR("Text primary", 0xFFE9EBEF, "Titles and setting names"),
        S_COLOR("Text secondary", 0xFF8B909B, "Descriptions and values"),
        S_COLOR("Muted text", 0xFF5D626C, "Hints and placeholders"),
        S_COLOR("Borders", 0xFF23272F, "Borders of fields and panels"),
        S_COLOR("Separators", 0xFF262A33, "Divider lines"),
        S_HEADER("Controls"),
        S_COLOR("Enabled module", 0xFFFF6A2B, "Border and tint of enabled module cards"),
        S_COLOR("Disabled module", 0xFF20242C, "Border of disabled module cards"),
        S_COLOR("Toggle enabled", 0xFFFF6A2B, "Switch track when on"),
        S_COLOR("Toggle disabled", 0xFF2A2E37, "Switch track when off"),
        S_COLOR("Slider fill", 0xFFFF6A2B, "Filled part of sliders (when accent gradients are off)"),
        S_COLOR("Slider background", 0xFF2A2E37, "Empty part of sliders"),
        S_COLOR("Scrollbar", 0x50FFFFFF, "Scrollbar thumb"),
        S_COLOR("Tooltip background", 0xF2202329, "Tooltips"),
        S_COLOR("Tooltip text", 0xFFE9EBEF, "Tooltip text"),
        S_COLOR("Search field", 0xFF15171C, "Search and text fields"),
        S_COLOR("Notification background", 0xF2111318, "Notifications (when they use theme colors)"),
        S_HEADER("HUD"),
        S_COLOR("HUD background", 0x990B0D11, "Background of HUD elements that use theme colors"),
        S_COLOR("HUD text", 0xFFE9EBEF, "Text of HUD elements that use theme colors"),
        S_COLOR("HUD borders", 0x55FFFFFF, "Borders of HUD elements that use theme colors"),
        S_HEADER("Gradient"),
        S_SLIDER("Gradient stops", 2, 2, 4, 1, "", "How many colors the gradient blends"),
        S_COLOR("Gradient color 1", 0xFFFF6A2B, 0), S_COLOR("Gradient color 2", 0xFFFFB347, 0),
        S_COLOR("Gradient color 3", 0xFFFF3D6E, 0), S_COLOR("Gradient color 4", 0xFFFFE08A, 0),
        S_CHOICE("Gradient direction", 0, grad_dirs, "Direction of gradient fills"),
        S_SLIDER("Gradient animation", 0, 0, 10, 0.5f, "", "How fast the gradient flows. 0 = still"),
        S_TEXT("Theme name", "Ember Default", 0)),
    [M_GUI] = PAGE("gui", "GUI Customization", "Sizes and spacing of the menu",
        S_HEADER("Dimensions"),
        S_SLIDER("Menu width", 780, 560, 1400, 10, "", "Width of the menu window (before scaling)"),
        S_SLIDER("Menu height", 500, 380, 900, 10, "", "Height of the menu window (before scaling)"),
        S_SLIDER("Sidebar width", 182, 140, 280, 2, "", "Width of the left sidebar"),
        S_SLIDER("Card width", 170, 130, 320, 5, "", "Minimum module card width. Columns are added as space allows"),
        S_SLIDER("Card height", 96, 72, 150, 2, "", "Height of module cards"),
        S_SLIDER("Card spacing", 12, 4, 28, 1, "", "Gap between module cards"),
        S_SLIDER("Panel padding", 22, 10, 40, 1, "", "Space between the window edge and its content"),
        S_SLIDER("Corner radius", 16, 0, 28, 1, "", "Roundness of the window. Cards and buttons follow it"),
        S_SLIDER("Border thickness", 1.3f, 0, 4, 0.1f, "", "Width of card and field borders"),
        S_SLIDER("Search bar height", 34, 24, 48, 1, "", "Height of the search field"),
        S_HEADER("Controls"),
        S_SLIDER("Toggle size", 1, 0.7f, 1.6f, 0.05f, "x", "Size of on/off switches"),
        S_SLIDER("Slider height", 4, 2, 12, 1, "", "Thickness of slider tracks"),
        S_SLIDER("Button height", 38, 24, 50, 1, "", "Height of large buttons"),
        S_SLIDER("Setting row height", 46, 34, 64, 1, "", "Height of each setting row"),
        S_SLIDER("Sidebar item height", 36, 24, 48, 1, "", "Height of sidebar entries"),
        S_SLIDER("Scrollbar width", 3, 2, 12, 1, "", "Width of scrollbars")),
    [M_HUDG] = PAGE("hud", "HUD Customization", "HUD behaviour and the layout editor",
        S_HEADER("HUD"),
        S_BOOL("Hide HUD while menu is open", 0, "Hide Ember's HUD elements while the menu is open"),
        S_BOOL("Hide HUD with F1", 1, "F1 hides Ember's HUD together with the game's"),
        S_HEADER("Layout editor"),
        S_SLIDER("Grid size", 10, 4, 40, 1, "", "Spacing of the snapping grid"),
        S_SLIDER("Snap distance", 8, 0, 24, 1, "", "How close an element must be to a guide before it snaps. 0 = off"),
        S_BOOL("Snap to other elements", 1, "Align edges and centers with other HUD elements"),
        S_BOOL("Show alignment guides", 1, "Draw lines when an element snaps"),
        S_SLIDER("Editor background dim", 0.33f, 0, 0.8f, 0.05f, "%", "Darken the game while editing")),
    [M_FONTS] = PAGE("fonts", "Fonts", "Typefaces and text styling",
        S_HEADER("Menu text"),
        S_FONT("GUI font", "Font for the menu. Put .ttf/.otf files in the ember/fonts folder to add more"),
        S_BOOL("GUI bold", 0, "Thicker menu text (synthetic bold)"),
        S_BOOL("GUI italic", 0, "Slanted menu text (synthetic italic)"),
        S_SLIDER("GUI letter spacing", 0, -1, 3, 0.1f, "", "Extra space between characters"),
        S_BOOL("GUI text shadow", 0, "Drop shadow under menu text"),
        S_HEADER("HUD text"),
        S_FONT("HUD font", "Default font for HUD elements. Each element can override it"),
        S_BOOL("HUD bold", 0, "Thicker HUD text (synthetic bold)"),
        S_BOOL("HUD italic", 0, "Slanted HUD text (synthetic italic)"),
        S_SLIDER("HUD letter spacing", 0, -1, 3, 0.1f, "", "Extra space between characters"),
        S_SLIDER("HUD line spacing", 1.35f, 0.9f, 2.2f, 0.05f, "x", "Space between lines in multi-line elements"),
        S_SLIDER("HUD shadow opacity", 0.55f, 0, 1, 0.05f, "%", "Darkness of HUD text shadows"),
        S_BOOL("HUD text outline", 0, "Outline around HUD text (replaces the shadow)"),
        S_COLOR("HUD outline color", 0xE0000000, "Color of the outline")),
    [M_ANIM] = PAGE("animations", "Animations", "Motion everywhere in Ember",
        S_CHOICE("Preset", 0, anim_presets, "Sets all the options below at once"),
        S_SLIDER("Speed", 1, 0.25f, 3, 0.05f, "x", "Higher is faster"),
        S_SLIDER("Intensity", 1, 0, 2, 0.05f, "x", "How far things slide, scale and bounce"),
        S_HEADER("Menu"),
        S_CHOICE("Open animation", 1, open_anims, "How the menu appears"),
        S_CHOICE("Close animation", 0, open_anims, "How the menu disappears"),
        S_CHOICE("Easing", 0, easings, "The curve open and close animations follow"),
        S_CHOICE("Sidebar animation", 0, side_anims, "Switching between the module and settings sidebars"),
        S_CHOICE("Page transition", 0, side_anims, "Changing pages"),
        S_CHOICE("Module cards", 0, card_anims, "How cards appear when a page opens"),
        S_CHOICE("Card hover", 0, hover_anims, "What cards do under the mouse"),
        S_CHOICE("Toggle animation", 0, smooth_instant, "On/off switches"),
        S_CHOICE("Button hover", 0, smooth_instant, "Buttons under the mouse"),
        S_HEADER("HUD"),
        S_BOOL("HUD transitions", 1, "Fade HUD elements in and out and slide module list entries"),
        S_CHOICE("Watermark animation", 0, wm_anims, "Animation of the watermark logo")),
    [M_EFFECTS] = PAGE("effects", "Effects", "Blur, glow and depth",
        S_BOOL("Background blur", 0, "Blur the game behind the menu"),
        S_SLIDER("Blur strength", 6, 1, 14, 0.5f, "", "Blur radius"),
        S_BOOL("Menu glow", 0, "Soft accent glow around the menu window"),
        S_SLIDER("Glow strength", 0.35f, 0.05f, 1, 0.05f, "%", "Brightness of the glow"),
        S_BOOL("Enabled card tint", 1, "Tint enabled module cards with the accent"),
        S_BOOL("Logo glow", 1, "Glow behind the Ember logo"),
        S_BOOL("Card shadows", 0, "Shadows under module cards")),
    [M_NOTIF] = PAGE("notifications", "Notifications", "Pop-up messages",
        S_BOOL("Notifications", 1, "Show pop-up notifications"),
        S_CHOICE("Position", 0, notif_pos, "Screen corner for notifications"),
        S_SLIDER("Duration", 2.2f, 0.8f, 8, 0.1f, "s", "How long each notification stays"),
        S_CHOICE("Animation", 0, notif_anims, "How notifications appear"),
        S_SLIDER("Opacity", 1, 0.2f, 1, 0.05f, "%", "Opacity of notifications"),
        S_SLIDER("Max visible", 4, 1, 6, 1, "", "Older ones are removed beyond this"),
        S_BOOL("Use theme colors", 1, "Use the theme's notification colors"),
        S_COLOR("Background", 0xF2111318, "Notification background"),
        S_COLOR("Text color", 0xFFE9EBEF, "Notification text"),
        S_BOOL("Color dot", 1, "Small colored dot showing the kind of message"),
        S_HEADER("Show notifications for"),
        S_BOOL("Module toggled", 1, 0), S_BOOL("Profile changes", 1, 0), S_BOOL("Theme changes", 1, 0),
        S_BOOL("Settings saved", 0, "Manual saves always notify"), S_BOOL("Import & export", 1, 0), S_BOOL("Errors", 1, 0)),
    [M_ACCESS] = PAGE("accessibility", "Accessibility", "Readability and comfort",
        S_BOOL("Reduced motion", 0, "Turns off sliding, scaling and bouncing. Only short fades remain"),
        S_BOOL("High contrast", 0, "Brighter text and stronger borders in the menu"),
        S_SLIDER("UI text size", 1, 0.85f, 1.35f, 0.05f, "x", "Size of text in the menu"),
        S_BOOL("ON/OFF labels", 0, "Write ON or OFF next to every switch"),
        S_SLIDER("Cursor size", 1, 0.6f, 2.5f, 0.1f, "x", "Size of the menu cursor"),
        S_BOOL("Color-blind friendly", 0, "Use blue/orange instead of green/red for good/bad values")),
    [M_PERF] = PAGE("performance", "Performance", "Keep Ember light",
        S_BOOL("Reduce effects", 0, "Turns off background blur, glows and large shadows"),
        S_SLIDER("Auto-reduce below FPS", 0, 0, 60, 5, "", "Reduce effects automatically while FPS is below this. 0 = never"),
        S_BOOL("Animate rainbow & gradients", 1, "Off: rainbow and gradient colors stay still"),
        S_SLIDER("Stats sample interval", 1, 0.5f, 5, 0.25f, "s", "How often CPU/GPU/RAM/battery are read from the system")),
    [M_ADV] = PAGE("advanced", "Advanced", "Backups, recovery and debugging",
        S_BOOL("Backup on startup", 1, "Copy all profiles to a backup slot every time the game starts"),
        S_SLIDER("Backups to keep", 5, 1, 10, 1, "", "Older backups are replaced"),
        S_BOOL("Debug input logging", 0, "Write every key and click to the launcher log")),

    [M_WATERMARK] = MOD("watermark", "Watermark", "Client logo in the corner", CAT_HUD, 1, 1, 1, 0.008f, 0.012f,
        S_TEXT("Text", "Ember", "Text next to the logo"), S_BOOL("Show version", 1, 0), S_BOOL("Show logo", 1, 0),
        S_BOOL("Gradient text", 1, "Color the text with the theme gradient"), TOGGLE),
    [M_MODLIST] = MOD("modlist", "Module List", "Shows your enabled modules", CAT_HUD, 1, 1, 1, 1, 0.012f,
        S_CHOICE("Sort", 0, sort_modes, 0), S_CHOICE("Text case", 0, case_modes, 0), S_CHOICE("Side", 0, side_modes, "Which side entries line up on"),
        S_SLIDER("Row spacing", 0, 0, 10, 1, "", 0), S_BOOL("Gradient", 1, "Color rows from the first to the second accent"),
        S_BOOL("Show render modules", 1, 0), S_BOOL("Show HUD modules", 1, 0), TOGGLE),
    [M_FPS] = MOD("fps", "FPS", "Frames per second counter", CAT_HUD, 1, 1, 1, 0.008f, 0.085f,
        S_CHOICE("Format", 0, fps_fmt, 0), S_SLIDER("Update interval", 0.5f, 0.1f, 2, 0.05f, "s", "How often the number refreshes"),
        S_BOOL("Show frame time", 0, "Average milliseconds per frame"), S_CHOICE("Extra statistics", 0, fps_extra, "Lowest/highest FPS or the 1% low of the last interval"),
        S_BOOL("Color by FPS", 0, "Green when smooth, yellow when okay, red when low"),
        S_SLIDER("Good FPS", 60, 30, 240, 5, "", "At or above this is shown as good"), S_SLIDER("Low FPS", 30, 10, 120, 5, "", "Below this is shown as low"), TOGGLE),
    [M_CPS] = MOD("cps", "CPS", "Clicks per second + click limiter", CAT_HUD, 1, 1, 1, 0.008f, 0.135f,
        S_BOOL("Left CPS", 1, 0), S_BOOL("Right CPS", 1, 0), S_CHOICE("Format", 0, cps_fmt, 0),
        S_SLIDER("Update interval", 0, 0, 1, 0.05f, "s", "0 = live"), S_BOOL("CPS graph", 0, "Small graph of your left CPS over the last 5 seconds"),
        S_BOOL("CPS limiter", 0, "Ignore left clicks above the limit (some servers kick for high CPS)"), S_SLIDER("Max CPS", 15, 5, 30, 1, "", 0), TOGGLE),
    [M_KEYS] = MOD("keystrokes", "Keystrokes", "WASD, mouse and space overlay", CAT_HUD, 1, 1, 1, 0.008f, 0.6f,
        S_CHOICE("Layout", 0, key_layouts, "Which movement keys to show"),
        S_BOOL("Mouse buttons", 1, 0), S_BOOL("Space bar", 1, 0), S_BOOL("CPS on buttons", 1, 0), S_BOOL("Press counters", 0, "How many times each key was pressed this session"),
        S_SLIDER("Key size", 1, 0.6f, 1.6f, 0.05f, "x", 0), S_SLIDER("Key gap", 3, 0, 12, 1, "", 0), S_SLIDER("Press fade speed", 22, 4, 40, 1, "", "How fast keys light up and fade"),
        S_BOOL("Theme pressed color", 1, "Pressed keys use the accent color"), S_COLOR("Pressed color", 0xFFFFFFFF, 0), S_COLOR("Pressed text color", 0xFF111318, 0), TOGGLE),
    [M_CLOCK] = MOD("clock", "Clock", "Real-world time and date", CAT_HUD, 1, 1, 0, 0.008f, 0.185f,
        S_BOOL("24-hour", 1, 0), S_BOOL("Seconds", 0, 0), S_CHOICE("Date", 0, date_fmts, 0), S_BOOL("Show timezone", 0, "Time zone name or UTC offset"), TOGGLE),
    [M_SESSION] = MOD("session", "Session Timer", "How long you've been playing", CAT_HUD, 1, 1, 0, 0.008f, 0.235f,
        S_TEXT("Label", "Session", 0), S_BOOL("Show seconds", 1, 0), S_BOOL("Hide zero hours", 0, "Show 12:34 instead of 0:12:34"), TOGGLE),
    [M_STATS] = MOD("stats", "System Stats", "CPU, GPU and RAM usage", CAT_SYS, 1, 1, 0, 0.008f, 0.285f,
        S_BOOL("CPU", 1, 0), S_BOOL("GPU", 1, "Needs a GPU driver that reports usage (AMD does)"), S_BOOL("RAM (game)", 1, 0),
        S_CHOICE("Layout", 0, stat_layouts, 0), S_BOOL("Usage graphs", 0, "Small graph next to CPU and GPU"),
        S_SLIDER("Update interval", 1, 0.5f, 5, 0.25f, "s", 0), TOGGLE),
    [M_GRAPH] = MOD("framegraph", "Frame Graph", "Frame time graph", CAT_SYS, 1, 1, 0, 0.008f, 0.42f,
        S_SLIDER("Width", 170, 80, 400, 5, "", 0), S_SLIDER("Height", 46, 20, 140, 2, "", 0), S_SLIDER("Samples", 120, 40, 240, 10, "", "How many frames are shown"),
        S_BOOL("Show numbers", 1, 0), S_BOOL("Filled", 1, 0), S_BOOL("60 FPS line", 1, "Reference line at 16.7 ms"), TOGGLE),
    [M_FPSREC] = MOD("fpsrecords", "FPS Records", "Peak, low and average FPS", CAT_HUD, 1, 1, 0, 0.008f, 0.345f,
        S_BOOL("Show peak", 1, "Highest recorded FPS"), S_BOOL("Show low", 1, "Lowest recorded FPS"),
        S_BOOL("Show average", 0, "Average recorded FPS"), TOGGLE),
    [M_BATTERY] = MOD("battery", "Battery", "Laptop battery level", CAT_SYS, 1, 1, 0, 1, 1,
        S_BOOL("Show charging", 1, 0), S_BOOL("Battery icon", 1, 0), S_SLIDER("Low battery level", 20, 5, 50, 5, "p", "Below this the icon turns red"), TOGGLE),
    [M_TEXT] = TEXTMOD("customtext", "Custom Text", 0.5f, 0.012f, 0),
    [M_TEXT2] = TEXTMOD("customtext2", "Custom Text 2", 0.5f, 0.07f, 1),
    [M_TEXT3] = TEXTMOD("customtext3", "Custom Text 3", 0.5f, 0.13f, 1),
    [M_TEXT4] = TEXTMOD("customtext4", "Custom Text 4", 0.5f, 0.19f, 1),
    [M_INFO] = MOD("infoscreen", "Info Screen", "F3-style debug info", CAT_HUD, 1, 1, 0, 0.3f, 0.05f,
        S_BOOL("Renderer & GL", 1, 0), S_BOOL("System usage", 1, 0), S_BOOL("Battery line", 1, 0), S_BOOL("Input", 1, 0),
        S_BOOL("Session & time", 1, 0), S_BOOL("Ember overlay cost", 1, "Time Ember spends per frame"),
        S_KEY("Toggle key", 114, "Press this key in game to show or hide it"), S_CHOICE("Key mode", 0, key_modes, 0)),
    [M_CROSS] = MOD("crosshair", "Crosshair", "Custom crosshair overlay", CAT_RENDER, 1, 0, 0, 0, 0,
        S_CHOICE("Style", 0, cross_styles, 0), S_SLIDER("Size", 7, 2, 24, 1, "", 0), S_SLIDER("Thickness", 2, 1, 6, 0.5f, "", 0),
        S_SLIDER("Gap", 3, 0, 12, 1, "", 0), S_COLOR("Color", 0xFFFFFFFF, 0), S_SLIDER("Opacity", 1, 0.1f, 1, 0.05f, "%", 0), S_BOOL("Rainbow", 0, 0),
        S_BOOL("Outline", 1, 0), S_COLOR("Outline color", 0xC0000000, 0), S_BOOL("Expand on click", 1, "Gap widens briefly when you click"),
        S_BOOL("Hide in menus", 1, "Only show while the mouse is captured by the game"), TOGGLE),
    [M_ZOOM] = MOD("zoom", "Zoom", "Hold a key to zoom in", CAT_RENDER, 1, 0, 1, 0, 0,
        S_KEY("Zoom key", 'C', "Hold to zoom"), S_SLIDER("Zoom", 4, 1.5f, 12, 0.5f, "x", 0), S_BOOL("Smooth", 1, 0),
        S_SLIDER("Smoothness", 14, 4, 30, 1, "", "Higher is snappier"), S_BOOL("Scroll to adjust", 1, "Scroll while zooming to zoom further"), TOGGLE),
    [M_BRIGHT] = MOD("fullbright", "Fullbright", "Brightens dark caves and nights", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Brightness", 1.8f, 1.1f, 3, 0.05f, "", "Gamma boost applied to the game image"), TOGGLE),
    [M_COLOR] = MOD("colorfilter", "Color Filter", "Saturation, contrast and color grading", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Saturation", 1.3f, 0, 2, 0.05f, "x", 0), S_SLIDER("Vibrance", 0.2f, -1, 1, 0.05f, "", "Boosts dull colors more than vivid ones"),
        S_SLIDER("Contrast", 1.1f, 0.5f, 1.6f, 0.05f, "x", 0), S_SLIDER("Brightness", 1, 0.5f, 1.5f, 0.05f, "x", 0),
        S_SLIDER("Gamma", 1, 0.5f, 2, 0.05f, "", "Above 1 lifts shadows"), S_SLIDER("Temperature", 0, -1, 1, 0.05f, "", "Negative is cooler (blue), positive warmer"),
        S_SLIDER("Tint", 0, -1, 1, 0.05f, "", "Negative is magenta, positive green"), TOGGLE),
    [M_BLUR] = MOD("motionblur", "Motion Blur", "Smooth trails when you turn", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Strength", 0.5f, 0.1f, 0.9f, 0.05f, "%", 0), S_BOOL("Only while turning", 0, "Blur scales with how fast you move the mouse"),
        S_SLIDER("Turn sensitivity", 1, 0.2f, 3, 0.1f, "x", 0), S_BOOL("Smooth transitions", 1, "Fade the blur in and out instead of switching instantly"), TOGGLE),
    [M_VIGNETTE] = MOD("vignette", "Vignette", "Darkens the screen edges", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Strength", 0.55f, 0.1f, 1, 0.05f, "%", 0), S_SLIDER("Size", 0.3f, 0.1f, 0.6f, 0.02f, "%", 0), S_COLOR("Color", 0xFF000000, 0), TOGGLE),

    /* ---- more HUD */
    [M_STOPWATCH] = MOD("stopwatch", "Stopwatch", "Start, pause and reset with keys", CAT_HUD, 1, 1, 0, 0.5f, 0.2f,
        S_TEXT("Label", "Stopwatch", 0), S_BOOL("Show tenths", 1, "Tenths of a second"),
        S_KEY("Start/pause key", 0, "Starts or pauses the stopwatch while playing"), S_KEY("Reset key", 0, "Sets it back to zero"),
        S_BOOL("Start when enabled", 1, "Starts counting as soon as the module turns on"), TOGGLE),
    [M_TIMER] = MOD("timer", "Countdown Timer", "Counts down and alerts you", CAT_HUD, 1, 1, 0, 0.5f, 0.26f,
        S_TEXT("Label", "Timer", 0), S_SLIDER("Minutes", 5, 0, 180, 1, "", 0), S_SLIDER("Seconds", 0, 0, 59, 1, "", 0),
        S_KEY("Start/pause key", 0, "Starts or pauses the timer while playing"), S_KEY("Reset key", 0, "Back to the full time"),
        S_BOOL("Start when enabled", 1, 0), S_BOOL("Alert when done", 1, "Notification and banner when it reaches zero"),
        S_BOOL("Progress bar", 1, 0), S_BOOL("Repeat", 0, "Start again automatically when it ends"), TOGGLE),
    [M_POMO] = MOD("pomodoro", "Pomodoro", "Focus and break timer", CAT_HUD, 1, 1, 0, 0.5f, 0.33f,
        S_SLIDER("Focus minutes", 25, 1, 90, 1, "", 0), S_SLIDER("Break minutes", 5, 1, 30, 1, "", 0),
        S_SLIDER("Long break minutes", 15, 1, 60, 1, "", 0), S_SLIDER("Long break every", 4, 2, 8, 1, "", "Focus sessions before a long break"),
        S_KEY("Pause key", 0, "Pauses or resumes while playing"), S_BOOL("Alerts", 1, "Notification and banner when a phase ends"),
        S_BOOL("Progress bar", 1, 0), TOGGLE),
    [M_KEYHIST] = MOD("keyhistory", "Key History", "Shows the keys you just pressed", CAT_HUD, 1, 1, 0, 0.75f, 0.6f,
        S_SLIDER("Keys shown", 5, 1, 12, 1, "", 0), S_SLIDER("Fade after", 2.5f, 0.5f, 10, 0.5f, "s", 0),
        S_BOOL("Include mouse buttons", 1, 0), S_BOOL("Merge repeats", 1, "Show W x3 instead of three W"),
        S_BOOL("Only while playing", 1, "Ignore keys typed in chat and menus"), S_BOOL("Newest on top", 1, 0), TOGGLE),
    [M_MOUSE] = MOD("mousestats", "Mouse Stats", "Mouse speed, distance and scrolling", CAT_HUD, 1, 1, 0, 0.008f, 0.7f,
        S_BOOL("Speed", 1, "Mouse counts per second"), S_BOOL("Distance", 1, "Total movement this session (mouse counts)"),
        S_BOOL("Scroll count", 0, 0), S_BOOL("Peak speed", 0, 0), S_KEY("Reset key", 0, "Resets distance, scrolls and peak"), TOGGLE),
    [M_APM] = MOD("inputstats", "Input Stats", "Actions per minute and key totals", CAT_HUD, 1, 1, 0, 0.008f, 0.78f,
        S_BOOL("Actions per minute", 1, "Key presses and clicks in the last 60 seconds"), S_BOOL("Total key presses", 1, 0),
        S_BOOL("Total clicks", 0, 0), S_BOOL("Most used key", 0, 0), TOGGLE),
    [M_AFK] = MOD("afk", "AFK Timer", "How long since your last input", CAT_HUD, 1, 1, 0, 0.5f, 0.53f,
        S_TEXT("Label", "AFK", 0), S_SLIDER("Show after", 30, 0, 600, 5, "s", "Hidden until you are idle this long. 0 = always"),
        S_SLIDER("Alert after", 0, 0, 60, 1, "", "Minutes idle before an alert. 0 = off"), TOGGLE),
    [M_CLICKS] = MOD("clickcounter", "Click Counter", "Total clicks this session", CAT_HUD, 1, 1, 0, 0.008f, 0.86f,
        S_TEXT("Label", "Clicks", 0), S_BOOL("Left", 1, 0), S_BOOL("Right", 1, 0), S_KEY("Reset key", 0, "Back to zero"), TOGGLE),
    [M_GOAL] = MOD("playgoal", "Play Goal", "Progress towards a session length", CAT_HUD, 1, 1, 0, 0.5f, 0.4f,
        S_TEXT("Label", "Goal", 0), S_SLIDER("Goal minutes", 60, 5, 480, 5, "", 0), S_BOOL("Show percentage", 1, 0),
        S_BOOL("Alert when reached", 1, 0), TOGGLE),
    [M_COUNTDOWN] = MOD("eventcountdown", "Event Countdown", "Time left until a time of day", CAT_HUD, 1, 1, 0, 0.5f, 0.47f,
        S_TEXT("Label", "Event", "Name of the event"), S_SLIDER("Hour", 20, 0, 23, 1, "", 0), S_SLIDER("Minute", 0, 0, 59, 1, "", 0),
        S_BOOL("Show seconds", 1, 0), S_BOOL("Alert when it starts", 1, 0), TOGGLE),
    [M_CALENDAR] = MOD("calendar", "Calendar", "This month with today marked", CAT_HUD, 1, 1, 0, 0.992f, 0.3f,
        S_BOOL("Week starts Monday", 1, 0), S_BOOL("Show month name", 1, 0), S_BOOL("Highlight weekends", 1, 0), TOGGLE),
    [M_NOTE] = MOD("stickynote", "Sticky Note", "A few lines of your own notes", CAT_HUD, 1, 1, 0, 0.992f, 0.55f,
        S_TEXT("Title", "Notes", 0), S_TEXT("Line 1", "Find diamonds", 0), S_TEXT("Line 2", "Build a farm", 0),
        S_TEXT("Line 3", "", 0), S_TEXT("Line 4", "", 0), S_BOOL("Show title", 1, 0), TOGGLE),
    [M_MVIS] = MOD("mousevisualizer", "Mouse Visualizer", "Shows which way the mouse is moving", CAT_HUD, 1, 1, 0, 0.2f, 0.75f,
        S_SLIDER("Size", 40, 20, 120, 2, "", 0), S_SLIDER("Sensitivity", 1, 0.2f, 5, 0.1f, "x", 0),
        S_BOOL("Trail", 1, 0), S_SLIDER("Smoothing", 12, 2, 30, 1, "", "Higher follows the mouse faster"), TOGGLE),
    [M_TICKER] = MOD("ticker", "Ticker", "Scrolling text banner", CAT_HUD, 1, 1, 0, 0.5f, 0.95f,
        S_TEXT("Text", "Welcome to Ember Client", "Up to 47 characters"), S_SLIDER("Width", 220, 80, 600, 10, "", 0),
        S_SLIDER("Speed", 60, 10, 300, 5, "", "Pixels per second"), TOGGLE),
    /* ---- system */
    [M_NET] = MOD("network", "Network", "Download and upload speed", CAT_SYS, 1, 1, 0, 0.008f, 0.35f,
        S_BOOL("Download", 1, 0), S_BOOL("Upload", 1, 0), S_BOOL("Wi-Fi signal", 0, "Signal strength of the wireless connection"),
        S_BOOL("Bits instead of bytes", 0, "Mb/s like internet plans use"), S_CHOICE("Layout", 0, stat_layouts, 0), TOGGLE),
    [M_TEMP] = MOD("temperatures", "Temperatures", "CPU and GPU temperature", CAT_SYS, 1, 1, 0, 0.008f, 0.45f,
        S_BOOL("CPU", 1, 0), S_BOOL("GPU", 1, "AMD and Intel GPUs report this, NVIDIA's driver usually does not"),
        S_BOOL("Fahrenheit", 0, 0), S_SLIDER("Warn above", 85, 50, 105, 1, "", "Degrees Celsius"),
        S_BOOL("Alert when hot", 1, "Notification when a temperature passes the warning level"), S_BOOL("Color by temperature", 1, 0), TOGGLE),
    [M_SYSINFO] = MOD("systeminfo", "System Info", "Your hardware and system", CAT_SYS, 1, 1, 0, 0.992f, 0.8f,
        S_BOOL("CPU model", 1, 0), S_BOOL("GPU", 1, 0), S_BOOL("Kernel", 0, 0), S_BOOL("Uptime", 1, 0),
        S_BOOL("Load average", 0, 0), S_BOOL("Resolution", 1, 0), TOGGLE),
    [M_PROC] = MOD("process", "Process Monitor", "How much Minecraft itself uses", CAT_SYS, 1, 1, 0, 0.008f, 0.52f,
        S_BOOL("Game CPU", 1, 0), S_BOOL("Memory", 1, 0), S_BOOL("Threads", 0, 0),
        S_BOOL("Divide by cores", 0, "Show CPU as a share of the whole processor instead of one core"), TOGGLE),
    /* ---- utility */
    [M_SHOT] = MOD("screenshot", "Screenshot", "Save PNG screenshots with a key", CAT_UTIL, 1, 0, 1, 0, 0,
        S_KEY("Screenshot key", 113, "Takes a screenshot while playing"), S_BOOL("Include HUD", 0, "Off saves just the game image"),
        S_CHOICE("Save to", 0, shot_dirs, "Ember folder is always writable. Pictures needs home folder access"),
        S_BOOL("Flash", 1, 0), S_BOOL("Notification", 1, 0)),
    [M_LIMIT] = MOD("fpslimiter", "FPS Limiter", "Caps the frame rate to save power and heat", CAT_UTIL, 1, 0, 0, 0, 0,
        S_SLIDER("FPS cap", 144, 20, 360, 5, "", 0), S_BOOL("Separate menu cap", 1, "Use a lower cap while the mouse is free (menus, inventory)"),
        S_SLIDER("Menu FPS cap", 60, 10, 240, 5, "", 0), TOGGLE),
    [M_BREAK] = MOD("breakreminder", "Break Reminder", "Reminds you to take breaks", CAT_UTIL, 1, 0, 0, 0, 0,
        S_SLIDER("Every", 45, 5, 180, 5, "", "Minutes between reminders"), S_TEXT("Message", "Time for a short break!", 0),
        S_BOOL("Big banner", 1, "Also show the message in the middle of the screen"), TOGGLE),
    [M_CHIME] = MOD("hourlychime", "Hourly Chime", "Shows the time every hour", CAT_UTIL, 1, 0, 0, 0, 0,
        S_CHOICE("Every", 0, chime_every, 0), S_BOOL("Big banner", 0, 0), TOGGLE),
    [M_LOWFPS] = MOD("lowfpsalert", "Low FPS Alert", "Warns you when FPS drops", CAT_UTIL, 1, 0, 0, 0, 0,
        S_SLIDER("Below", 30, 5, 120, 5, "", "FPS threshold"), S_SLIDER("For at least", 3, 1, 20, 1, "s", 0),
        S_SLIDER("Cooldown", 60, 10, 600, 10, "s", "Minimum time between alerts"), S_BOOL("Big banner", 0, 0), TOGGLE),
    [M_ALARM] = MOD("alarm", "Alarm", "Alert at a time of day", CAT_UTIL, 1, 0, 0, 0, 0,
        S_SLIDER("Hour", 23, 0, 23, 1, "", 0), S_SLIDER("Minute", 0, 0, 59, 1, "", 0), S_TEXT("Message", "Time to stop playing", 0),
        S_BOOL("Big banner", 1, 0), TOGGLE),
    [M_BATALERT] = MOD("batteryalert", "Battery Alert", "Warns when the laptop battery is low", CAT_UTIL, 1, 0, 0, 0, 0,
        S_SLIDER("Warn at", 20, 5, 50, 1, "p", 0), S_SLIDER("Critical at", 8, 1, 20, 1, "p", 0),
        S_BOOL("Tell me when full", 0, 0), S_BOOL("Big banner", 1, 0), TOGGLE),
    /* ---- screen effects */
    [M_SHARPEN] = MOD("sharpen", "Sharpen", "Crisper textures and edges", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Strength", 0.5f, 0.1f, 2, 0.05f, "x", 0), TOGGLE),
    [M_CHROMA] = MOD("chromatic", "Chromatic Aberration", "Splits colors like a camera lens", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Strength", 0.4f, 0.05f, 2, 0.05f, "x", 0), S_BOOL("Only at the edges", 1, "Center stays sharp"), TOGGLE),
    [M_PIXEL] = MOD("pixelate", "Pixelate", "Big chunky pixels", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Pixel size", 4, 2, 24, 1, "", 0), TOGGLE),
    [M_GRAIN] = MOD("filmgrain", "Film Grain", "Subtle film noise", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Strength", 0.08f, 0.01f, 0.4f, 0.01f, "%", 0), S_BOOL("Animated", 1, 0), TOGGLE),
    [M_CRT] = MOD("crt", "CRT Scanlines", "Old monitor look", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Darkness", 0.35f, 0.05f, 0.9f, 0.05f, "%", 0), S_SLIDER("Line spacing", 3, 2, 8, 1, "", 0), TOGGLE),
    [M_CBLIND] = MOD("colorblind", "Color Blind Assist", "Makes colors easier to tell apart", CAT_RENDER, 1, 0, 0, 0, 0,
        S_CHOICE("Type", 1, cb_types, 0), S_CHOICE("Mode", 0, cb_modes, "Correct shifts colors to help. Simulate shows how it looks"),
        S_SLIDER("Strength", 1, 0, 1, 0.05f, "%", 0), TOGGLE),
    [M_NIGHT] = MOD("nightlight", "Night Light", "Warmer colors, less blue light", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Warmth", 0.5f, 0.1f, 1, 0.05f, "%", 0), S_CHOICE("Schedule", 0, night_sched, 0),
        S_SLIDER("From hour", 20, 0, 23, 1, "", 0), S_SLIDER("To hour", 7, 0, 23, 1, "", 0), TOGGLE),
    [M_SFILTER] = MOD("screenfilter", "Screen Filter", "Grayscale, sepia, thermal, vaporwave and more", CAT_RENDER, 1, 0, 0, 0, 0,
        S_CHOICE("Filter", 0, screen_filters, 0), S_SLIDER("Strength", 1, 0.05f, 1, 0.05f, "%", 0), TOGGLE),
    [M_BARS] = MOD("cinematicbars", "Cinematic Bars", "Movie-style black bars", CAT_RENDER, 1, 0, 0, 0, 0,
        S_CHOICE("Aspect", 0, bar_ratios, 0), S_COLOR("Color", 0xFF000000, 0), S_BOOL("Only while zooming", 0, 0),
        S_BOOL("Slide in", 1, 0), TOGGLE),
    [M_GRID] = MOD("buildergrid", "Builder Grid", "Composition lines for building and screenshots", CAT_RENDER, 1, 0, 0, 0, 0,
        S_CHOICE("Type", 0, grid_types, 0), S_SLIDER("Grid cells", 8, 2, 32, 1, "", 0), S_COLOR("Color", 0xFFFFFFFF, 0),
        S_SLIDER("Opacity", 0.35f, 0.05f, 1, 0.05f, "%", 0), S_BOOL("Hide in menus", 1, 0), TOGGLE),
    [M_TINT] = MOD("screentint", "Screen Tint", "Colors the whole screen", CAT_RENDER, 1, 0, 0, 0, 0,
        S_COLOR("Color", 0xFFFF6A2B, 0), S_SLIDER("Opacity", 0.12f, 0.02f, 0.8f, 0.02f, "%", 0), S_BOOL("Pulse", 0, 0), TOGGLE),
    /* ---- optimization */
    [M_UNCAP] = MOD("fpsunlock", "FPS Unlock", "Removes the launcher's 60 FPS VSync cap (after a restart)", CAT_OPT, 1, 0, 0, 0, 0,
        S_HEADER("Turns off VSync in the launcher. Restart Minecraft after changing it")),
    [M_GLTHREAD] = MOD("glthreading", "GL Threading", "Moves OpenGL driver work to its own CPU thread (Mesa)", CAT_OPT, 1, 0, 0, 0, 0,
        S_HEADER("Takes effect after restarting Minecraft")),
    [M_NOERR] = MOD("noglerrors", "Skip GL Error Checks", "Driver skips error checking on every GL call (Mesa)", CAT_OPT, 1, 0, 0, 0, 0,
        S_HEADER("Takes effect after restarting Minecraft")),
    [M_GBOOST] = MOD("graphicsboost", "Graphics Boost", "Faster game graphics settings, your own are restored when off", CAT_OPT, 1, 0, 0, 0, 0,
        S_BOOL("Lower render distance", 1, 0), S_SLIDER("Render distance", 4, 2, 24, 1, "", "Chunks. Only ever lowers yours, never raises it. The biggest FPS gain in most worlds"),
        S_BOOL("Turn off anti-aliasing", 1, "MSAA and texel anti-aliasing"), S_BOOL("Fast leaves", 1, "Solid leaves instead of see-through"),
        S_BOOL("Turn off smooth lighting", 1, 0), S_BOOL("Simple sky", 1, "Turns off fancy skies"),
        S_BOOL("Turn off in-game VSync", 1, "Also removes the game's own frame cap"),
        S_BOOL("Turn off file watcher", 1, "A developer option that keeps checking resource files for changes"),
        S_BOOL("Multithreaded renderer", 1, "Makes sure the game renders on more than one CPU thread"),
        S_HEADER("Changes apply the next time Minecraft starts")),
    [M_SMOOTH] = MOD("smoothframes", "Smooth Frames", "Fixed frame timer. Not synced to your screen, so VSync usually looks smoother", CAT_OPT, 1, 0, 0, 0, 0,
        S_SLIDER("Target FPS", 60, 30, 240, 1, "", "Set this to your monitor's refresh rate (yours is 60 Hz)"),
        S_BOOL("Precise timing", 1, "Waits out the last millisecond exactly for perfectly even frames")),
    /* ---- visual fun and game resource tweaks */
    [M_DEEPFRY] = MOD("deepfry", "Deepfry", "Blown-out colors, crunchy contrast and JPEG blocks", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Intensity", 0.7f, 0.1f, 1, 0.05f, "%", 0), S_BOOL("JPEG blocks", 1, "Blocky compression artifacts"),
        S_BOOL("Orange tint", 1, 0), TOGGLE),
    [M_HORROR] = MOD("analoghorror", "Analog Horror", "PatarHD-style creepy VHS tape: glitches, static and tracking lines", CAT_RENDER, 1, 0, 0, 0, 0,
        S_SLIDER("Intensity", 0.75f, 0.1f, 1, 0.05f, "%", 0), S_CHOICE("Tint", 0, horror_tints, 0),
        S_BOOL("Glitch bursts", 1, "Sudden screen tears and flashes at random moments"),
        S_SLIDER("Glitch frequency", 1, 0.2f, 3, 0.1f, "", "Higher means more frequent glitches"),
        S_BOOL("Tape overlay", 1, "PLAY, REC and a camcorder date stamp"), TOGGLE),
    [M_CLEARWATER] = MOD("clearwater", "Clear Water & Lava", "See much further under water and in lava", CAT_RENDER, 1, 0, 0, 0, 0,
        S_BOOL("Clear water", 1, "Removes the thick fog that fades in when you go under water"),
        S_SLIDER("Underwater view", 120, 30, 300, 10, "", "Blocks you can see under water (vanilla: 60)"),
        S_BOOL("Clear lava", 1, 0), S_SLIDER("In-lava view", 10, 2, 40, 1, "", "Blocks you can see inside lava (vanilla: under 1)"),
        S_HEADER("Uses a resource pack Ember makes from your game's files. Restart Minecraft after changing it"),
        S_HEADER("Servers with their own fog settings can override it")),
    [M_HURTCOL] = MOD("hurtcolor", "Hurt Color", "Players flash in your color when they take damage", CAT_RENDER, 1, 0, 0, 0, 0,
        S_COLOR("Color", 0xFF2B8CFF, 0), S_SLIDER("Strength", 0.6f, 0.1f, 1, 0.05f, "%", "How strongly the color covers the player"),
        S_HEADER("Uses a resource pack Ember makes from your game's files. Restart Minecraft after changing it")),
};
/* shared appearance + layout settings appended to every HUD module */
enum { SS_HEADER, SS_THEMECOL, SS_TEXT, SS_THEMEACC, SS_ACC, SS_CHROMA, SS_CSPEED, SS_BG, SS_BGOP, SS_BORDER, SS_BORDERC, SS_BORDERW,
       SS_RADIUS, SS_PAD, SS_SCALE, SS_FONT, SS_FONTSZ, SS_SHADOW, SS_BAR, SS_OPACITY, SS_LHEADER, SS_ANCHX, SS_ANCHY, SS_ALIGN,
       SS_MINW, SS_COUNT };
static const Setting style_template[SS_COUNT] = {
    S_HEADER("Appearance"),
    S_BOOL("Use theme colors", 1, "Text, background and border come from the theme's HUD colors"),
    S_COLOR("Text color", 0xFFE9EBEF, 0), S_BOOL("Use theme accent", 1, "Accent comes from the theme"), S_COLOR("Accent color", 0xFFFF6A2B, 0),
    S_BOOL("Rainbow (chroma)", 0, "Cycle through all colors"), S_SLIDER("Rainbow speed", 6, 1, 20, 1, "", 0),
    S_COLOR("Background", 0x990B0D11, 0), S_SLIDER("Background opacity", 1, 0, 1, 0.05f, "%", "Multiplies the background's own alpha"),
    S_BOOL("Border", 0, 0), S_COLOR("Border color", 0x55FFFFFF, 0), S_SLIDER("Border width", 1, 0.5f, 4, 0.5f, "", 0),
    S_SLIDER("Corner radius", 5, 0, 18, 1, "", 0), S_SLIDER("Padding", 7, 0, 20, 1, "", 0), S_SLIDER("Scale", 1, 0.4f, 3, 0.05f, "x", "Also changed by scrolling over the element in the editor"),
    S_FONT("Font", "Empty uses the HUD font from Settings > Fonts"), S_SLIDER("Font size", 14, 9, 32, 1, "", 0), S_BOOL("Text shadow", 1, 0),
    S_BOOL("Accent bar", 1, "Small accent-colored bar on the left"), S_SLIDER("Opacity", 1, 0.1f, 1, 0.05f, "%", "Opacity of the whole element"),
    S_HEADER("Position & alignment"),
    S_CHOICE("Anchor X", 0, anchor_x, "Which edge stays in place when the element grows. Auto picks by screen side"),
    S_CHOICE("Anchor Y", 0, anchor_y, "Which edge stays in place when the element grows. Auto picks by screen side"),
    S_CHOICE("Text align", 0, aligns, "Alignment of text inside the box (visible with a minimum width or several lines)"),
    S_SLIDER("Minimum width", 0, 0, 400, 5, "", "Make the box at least this wide. 0 = fit the text"),
};
#define SV(m, i) (mods[m].s[i].v)
#define SB(m, i) (mods[m].s[i].v > 0.5f)
#define SI(m, i) ((int)(mods[m].s[i].v + 0.5f))
#define SC(m, i) (mods[m].s[i].c)
#define STY(m, i) (mods[m].s[mods[m].style + (i)])

/* setting indices of the settings pages (keep in step with the tables above) */
enum { G_MENUKEY = 1, G_SETKEY, G_EDITKEY, G_NEXTKEY, G_PREVKEY, G_CARDTOG = 7, G_REMEMBER, G_CONFIRM, G_TIPS, G_TIPDELAY, G_DESCS,
       G_AUTOSAVE = 14, G_AUTODELAY, G_SAVEIND };
enum { A_MENUSCALE = 1, A_HUDSCALE, A_DIM = 4, A_WINOP, A_SIDEOP, A_CARDOP, A_BORDEROP, A_SHADOW = 10, A_SHADOWSZ, A_GRADS, A_CURSOR };
#define TH_BASE 1   /* theme slot k lives at a setting index computed in theme_index[] */
static int theme_index[TH_COUNT], th_gstops, th_gcol, th_gdir, th_ganim, th_name;
enum { U_W = 1, U_H, U_SIDE, U_CARDW, U_CARDH, U_CARDGAP, U_PAD, U_RADIUS, U_BORDER, U_SEARCHH, U_TOGGLE = 12, U_SLIDERH, U_BTNH, U_ROWH, U_SIDEITEM, U_SCROLLW };
enum { H_HIDEMENU = 1, H_F1, H_GRID = 4, H_SNAP, H_SNAPEL, H_GUIDES, H_DIM };
enum { F_GUIFONT = 1, F_GUIBOLD, F_GUIITAL, F_GUISP, F_GUISHADOW, F_HUDFONT = 7, F_HUDBOLD, F_HUDITAL, F_HUDSP, F_HUDLINE, F_HUDSHA, F_HUDOUT, F_HUDOUTC };
enum { AN_PRESET, AN_SPEED, AN_INT, AN_OPEN = 4, AN_CLOSE, AN_EASE, AN_SIDE, AN_PAGE, AN_CARDS, AN_HOVER, AN_TOGGLE, AN_BUTTON, AN_HUD = 14, AN_WM };
enum { E_BLUR, E_BLURSTR, E_GLOW, E_GLOWSTR, E_TINT, E_LOGOGLOW, E_CARDSHADOW };
enum { N_ON, N_POS, N_DUR, N_ANIM, N_OPACITY, N_MAX, N_THEME, N_BG, N_TEXT, N_DOT, N_EV_MOD = 11, N_EV_PROF, N_EV_THEME, N_EV_SAVE, N_EV_IO, N_EV_ERR };
enum { X_REDUCED, X_CONTRAST, X_TEXTSIZE, X_ONOFF, X_CURSOR, X_CB };
enum { P_REDUCE, P_AUTOFPS, P_ANIMCOL, P_STATS };
enum { V_BACKUP, V_KEEP, V_DEBUG };

static const struct { int m; const char *set, *dep; int need; } dep_table[] = {
    {-1, "Text color", "Use theme colors", 0}, {-1, "Background", "Use theme colors", 0}, {-1, "Border color", "Use theme colors", 0},
    {-1, "Accent color", "Use theme accent", 0}, {-1, "Rainbow speed", "Rainbow (chroma)", 1}, {-1, "Border color", "Border", 1},
    {-1, "Border width", "Border", 1},
    {M_GENERAL, "Tooltip delay", "Show tooltips", 1}, {M_GENERAL, "Autosave delay", "Autosave", 1},
    {M_EFFECTS, "Blur strength", "Background blur", 1}, {M_EFFECTS, "Glow strength", "Menu glow", 1},
    {M_NOTIF, "Background", "Use theme colors", 0}, {M_NOTIF, "Text color", "Use theme colors", 0},
    {M_FONTS, "HUD outline color", "HUD text outline", 1},
    {M_KEYS, "Pressed color", "Theme pressed color", 0}, {M_CPS, "Max CPS", "CPS limiter", 1},
    {M_ZOOM, "Smoothness", "Smooth", 1}, {M_CROSS, "Outline color", "Outline", 1}, {M_CROSS, "Color", "Rainbow", 0},
    {M_FPS, "Good FPS", "Color by FPS", 1}, {M_FPS, "Low FPS", "Color by FPS", 1},
    {M_BLUR, "Turn sensitivity", "Only while turning", 1},
};

static Setting *find_setting(Module *md, const char *name) {
    for (int i = 0; i < md->ns; i++) if (md->s[i].type != ST_HEADER && s_eq(md->s[i].name, name)) return &md->s[i];
    return 0;
}
static int setting_index(int m, const char *name) { Setting *s = find_setting(&mods[m], name); return s ? (int)(s - mods[m].s) : 0; }
static void set_style_default(int m, int k, float v) { STY(m, k).v = STY(m, k).def = v; }
static void modules_init(void) {
    for (int m = 0; m < M_COUNT; m++) {
        Module *md = &mods[m];
        int n = 0; while (n < MAXS && md->s[n].name) n++;
        md->ns = n;
        if (md->hud && n + SS_COUNT <= MAXS) {
            md->style = n;
            for (int i = 0; i < SS_COUNT; i++) md->s[n + i] = style_template[i];
            md->ns = n + SS_COUNT;
        }
        md->dx = md->x; md->dy = md->y; md->def_on = md->on; md->z = m;
    }
    /* elements that are not a single text line have no use for text alignment / minimum width */
    static const int no_align[] = {M_MODLIST, M_KEYS, M_GRAPH, M_CALENDAR, M_MVIS, M_TICKER};
    for (unsigned i = 0; i < sizeof no_align / sizeof *no_align; i++) { STY(no_align[i], SS_ALIGN).hidden = 1; STY(no_align[i], SS_MINW).hidden = 1; }
    set_style_default(M_INFO, SS_FONTSZ, 12); set_style_default(M_INFO, SS_BAR, 0);
    set_style_default(M_MODLIST, SS_FONTSZ, 13); set_style_default(M_MODLIST, SS_RADIUS, 0);
    set_style_default(M_WATERMARK, SS_FONTSZ, 20); set_style_default(M_WATERMARK, SS_BAR, 0);
    for (int m = M_TEXT; m <= M_TEXT4; m++) set_style_default(m, SS_BAR, 0);
    set_style_default(M_GRAPH, SS_BAR, 0);
    set_style_default(M_CALENDAR, SS_BAR, 0); set_style_default(M_MVIS, SS_BAR, 0); set_style_default(M_TICKER, SS_BAR, 0);
    set_style_default(M_SYSINFO, SS_FONTSZ, 12);
    for (unsigned i = 0; i < sizeof dep_table / sizeof *dep_table; i++) {
        for (int m = 0; m < M_COUNT; m++) {
            if (dep_table[i].m >= 0 ? m != dep_table[i].m : !mods[m].hud) continue;
            Module *md = &mods[m];
            int from = dep_table[i].m >= 0 ? 0 : md->style;
            Setting *s = 0, *d = 0;
            for (int k = from; k < md->ns; k++) {
                if (md->s[k].type == ST_HEADER) continue;
                if (!s && s_eq(md->s[k].name, dep_table[i].set) && !md->s[k].dep) s = &md->s[k];
                if (!d && s_eq(md->s[k].name, dep_table[i].dep)) d = &md->s[k];
            }
            if (s && d) { s->dep = d; s->depneed = (float)dep_table[i].need; }
        }
    }
    /* theme slot -> setting index */
    Module *t = &mods[M_THEME]; int k = 0;
    for (int i = 0; i < t->ns && k < TH_COUNT; i++) if (t->s[i].type == ST_COLOR) theme_index[k++] = i;
    th_gstops = setting_index(M_THEME, "Gradient stops"); th_gcol = setting_index(M_THEME, "Gradient color 1");
    th_gdir = setting_index(M_THEME, "Gradient direction"); th_ganim = setting_index(M_THEME, "Gradient animation");
    th_name = setting_index(M_THEME, "Theme name");
    t->s[th_name].hidden = 1;
}
static int setting_active(const Setting *s) { return !s->dep || ((s->dep->v > 0.5f) == (s->depneed > 0.5f)); }
static void setting_reset(Setting *s) { s->v = s->def; s->c = s->cdef; s_cpy(s->str, s->strdef, 48); }
static int setting_changed(const Setting *s) {
    if (s->type == ST_HEADER) return 0;
    if (s->type == ST_COLOR) return s->c != s->cdef;
    if (s->type == ST_TEXT || s->type == ST_FONT) return !s_eq(s->str, s->strdef);
    return absf(s->v - s->def) > 1e-4f;
}
#ifdef EMBER_ANDROID
/* modules that are on but hidden because their keyboard or mouse is not connected: still saved as on */
static unsigned char and_stash[M_COUNT];
#define SAVED_ON(m) (mods[m].on || and_stash[m])
#else
#define SAVED_ON(m) (mods[m].on)
#endif
static void module_defaults(Module *md) {
#ifdef EMBER_ANDROID
    and_stash[md - mods] = 0;
#endif
    md->on = md->def_on; md->x = md->dx; md->y = md->dy; md->lock = 0; md->z = (int)(md - mods);
    for (int i = 0; i < md->ns; i++) setting_reset(&md->s[i]);
}

static const char *key_name(int k) {
    static char buf[16];
    if (k <= 0) return "None";
    if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) { buf[0] = (char)k; buf[1] = 0; return buf; }
    if (k >= 112 && k <= 123) { snprintf(buf, sizeof buf, "F%d", k - 111); return buf; }
    if (k >= 0x60 && k <= 0x69) { snprintf(buf, sizeof buf, "Num %d", k - 0x60); return buf; }
    switch (k) {
    case 16: return "LShift"; case 16 | 256: return "RShift"; case 17: return "LCtrl"; case 17 | 256: return "RCtrl";
    case 0x12: return "LAlt"; case 0x12 | 256: return "RAlt"; case 9: return "Tab"; case 13: return "Enter"; case 20: return "Caps";
    case 32: return "Space"; case 33: return "PgUp"; case 34: return "PgDn"; case 35: return "End"; case 36: return "Home";
    case 37: return "Left"; case 38: return "Up"; case 39: return "Right"; case 40: return "Down"; case 45: return "Insert";
    case 46: return "Delete"; case 8: return "Backspace"; case 186: return ";"; case 187: return "="; case 188: return ",";
    case 189: return "-"; case 190: return "."; case 191: return "/"; case 192: return "`"; case 219: return "[";
    case 220: return "\\"; case 221: return "]"; case 222: return "'"; case 1: return "Super"; case 19: return "Pause";
    }
    snprintf(buf, sizeof buf, "Key %d", k); return buf;
}

/* ================================================================ themes */
static float lum(col_t c) { return (0.299f * ((c >> 16) & 255) + 0.587f * ((c >> 8) & 255) + 0.114f * (c & 255)) / 255.f; }
static col_t on_color(col_t bg) { return lum(bg) > 0.55f ? 0xFF14100C : 0xFFFFFFFF; }
#define THEME(k) (mods[M_THEME].s[theme_index[k]].c)
static void theme_from_base(col_t bg, col_t side, col_t card, col_t acc, col_t acc2, col_t txt, col_t sub) {
    col_t v[TH_COUNT];
    v[TH_BG] = bg; v[TH_BG2] = lerpc(bg, card, 0.4f); v[TH_SIDE] = side; v[TH_PANEL] = lerpc(bg, card, 0.3f);
    v[TH_CARD] = card; v[TH_CARD_H] = lerpc(card, txt, 0.05f); v[TH_BTN] = lerpc(card, txt, 0.025f); v[TH_BTN_H] = lerpc(card, txt, 0.08f);
    v[TH_ACC] = acc; v[TH_ACC2] = acc2; v[TH_TEXT] = txt; v[TH_SUB] = sub; v[TH_MUTED] = lerpc(sub, bg, 0.35f);
    v[TH_BORDER] = lerpc(card, txt, 0.07f); v[TH_SEP] = lerpc(bg, txt, 0.09f); v[TH_MOD_ON] = acc; v[TH_MOD_OFF] = lerpc(card, txt, 0.05f);
    v[TH_TOG_ON] = acc; v[TH_TOG_OFF] = lerpc(card, txt, 0.1f); v[TH_SLIDER] = acc; v[TH_SLIDER_BG] = lerpc(card, txt, 0.1f);
    v[TH_SCROLL] = alpha(txt, 0.32f); v[TH_TIP_BG] = alpha(lerpc(card, txt, 0.05f), 0.96f); v[TH_TIP_TEXT] = txt;
    v[TH_SEARCH] = lerpc(bg, card, 0.4f); v[TH_NOTIF_BG] = alpha(bg, 0.95f); v[TH_HUD_BG] = alpha(side, 0.6f);
    v[TH_HUD_TEXT] = lum(side) > 0.5f ? txt : 0xFFF0F2F5; v[TH_HUD_BORDER] = alpha(txt, 0.33f);
    for (int k = 0; k < TH_COUNT; k++) THEME(k) = v[k];
    Module *t = &mods[M_THEME];
    t->s[th_gstops].v = 2; t->s[th_gcol].c = acc; t->s[th_gcol + 1].c = acc2;
    t->s[th_gcol + 2].c = lerpc(acc, acc2, 0.5f); t->s[th_gcol + 3].c = acc2; t->s[th_gdir].v = 0;
}
static void theme_apply_preset(int p) {
    Module *t = &mods[M_THEME];
    if (p == 11) { s_cpy(t->s[th_name].str, "Custom", 48); return; }
    switch (p) {
    case 0: for (int i = 0; i < t->ns; i++) if (i != th_name) setting_reset(&t->s[i]); break;
    case 1: theme_from_base(0xFF000000, 0xFF000000, 0xFF0D0D0F, 0xFFFF6A2B, 0xFFFFB347, 0xFFEDEDED, 0xFF8A8A8F); break;
    case 2: theme_from_base(0xFF0E1424, 0xFF0A0F1C, 0xFF151D33, 0xFF4D8DFF, 0xFF7FD1FF, 0xFFE6ECFA, 0xFF8C97B5); break;
    case 3: theme_from_base(0xFF140E10, 0xFF0E0A0B, 0xFF1E1416, 0xFFE8304A, 0xFFFF7A6B, 0xFFF1E6E8, 0xFFA08C90); break;
    case 4: theme_from_base(0xFF120E1C, 0xFF0C0914, 0xFF1B1529, 0xFFB44DFF, 0xFFFF4DD8, 0xFFEEE6FA, 0xFF9A8CB5); break;
    case 5: theme_from_base(0xFF0D1512, 0xFF090F0D, 0xFF13201B, 0xFF1FCF7F, 0xFF9BF2C5, 0xFFE6F2EC, 0xFF89A398); break;
    case 6: theme_from_base(0xFFEEF2F7, 0xFFE1E7EF, 0xFFFFFFFF, 0xFF2F80ED, 0xFF56CCF2, 0xFF1B2430, 0xFF5B6B7F); break;
    case 7: theme_from_base(0xFF1A1018, 0xFF130B12, 0xFF241621, 0xFFFF7849, 0xFFFF4D8D, 0xFFF7E8EE, 0xFFA88C9A); break;
    case 8: theme_from_base(0xFF0C0B10, 0xFF070609, 0xFF16141D, 0xFFFCEE0A, 0xFF00F0FF, 0xFFF2F2F2, 0xFF8E8A9E); break;
    case 9: theme_from_base(0xFF121212, 0xFF0B0B0B, 0xFF1C1C1C, 0xFFFFFFFF, 0xFFA0A0A0, 0xFFEDEDED, 0xFF8A8A8A); break;
    case 10: theme_from_base(0xFF1D1A14, 0xFF15130E, 0xFF28241B, 0xFFE9B44C, 0xFF9BC53D, 0xFFF0E6D2, 0xFFA89F8A); break;
    }
    s_cpy(t->s[th_name].str, theme_names[p], 48);
}
static float grad_phase(void) { return SB(M_PERF, P_ANIMCOL) ? chroma_t * mods[M_THEME].s[th_ganim].v * 0.08f : 0; }
/* theme gradient at position t (0..1), with optional flow animation */
static col_t grad_at(float t) {
    Module *m = &mods[M_THEME];
    int n = (int)(m->s[th_gstops].v + 0.5f);
    if (n < 2) n = 2;
    if (n > 4) n = 4;
    float ph = grad_phase();
    if (ph != 0) { t = t + ph; t -= (float)(long)t; t = t < 0.5f ? t * 2 : 2 - t * 2; }   /* ping-pong so it stays seamless */
    t = clampf(t, 0, 1) * (n - 1);
    int i = (int)t; if (i >= n - 1) i = n - 2;
    return lerpc(m->s[th_gcol + i].c, m->s[th_gcol + i + 1].c, t - i);
}
/* rectangle filled with the theme gradient in the theme's direction */
static void grad_rect(float x, float y, float w, float h) {
    if (w <= 0 || h <= 0) return;
    int dir = (int)(mods[M_THEME].s[th_gdir].v + 0.5f), n = (int)(mods[M_THEME].s[th_gstops].v + 0.5f);
    int seg = grad_phase() != 0 ? 8 : (n < 2 ? 1 : n - 1);
    for (int i = 0; i < seg; i++) {
        float a = (float)i / seg, b = (float)(i + 1) / seg;
        col_t ca = grad_at(a), cb = grad_at(b);
        if (dir == 0) grad_h(x + w * a, y, w * (b - a) + 0.3f, h, ca, cb);
        else if (dir == 1) grad_v(x, y + h * a, w, h * (b - a) + 0.3f, ca, cb);
        else if (i == 0) { SHAPE(); quad4(x, y, x + w, y + h, WU, WV, WU, WV, grad_at(0), grad_at(0.5f), grad_at(0.5f), grad_at(1)); }
    }
}
static int high_contrast;
static void theme_refresh(void) {
    for (int k = 0; k < TH_COUNT; k++) theme_cache[k] = THEME(k);
    high_contrast = SB(M_ACCESS, X_CONTRAST);
    if (high_contrast) {
        int light = lum(theme_cache[TH_BG]) > 0.5f;
        col_t hi = light ? 0xFF000000 : 0xFFFFFFFF;
        theme_cache[TH_TEXT] = hi; theme_cache[TH_SUB] = lerpc(hi, theme_cache[TH_BG], 0.2f); theme_cache[TH_MUTED] = lerpc(hi, theme_cache[TH_BG], 0.35f);
        theme_cache[TH_BORDER] = lerpc(theme_cache[TH_BORDER], hi, 0.35f); theme_cache[TH_MOD_OFF] = lerpc(theme_cache[TH_MOD_OFF], hi, 0.3f);
        theme_cache[TH_SEP] = lerpc(theme_cache[TH_SEP], hi, 0.25f);
    }
    float bop = SV(M_APPEAR, A_BORDEROP);
    theme_cache[TH_BORDER] = alpha(theme_cache[TH_BORDER], bop); theme_cache[TH_MOD_OFF] = alpha(theme_cache[TH_MOD_OFF], bop);
    ACC = THEME(TH_ACC) | 0xFF000000; ACC2 = THEME(TH_ACC2) | 0xFF000000;
}
/* colors that mean good / okay / bad, color-blind safe if asked */
static col_t good_col(void) { return SB(M_ACCESS, X_CB) ? 0xFF4DA8FF : 0xFF4BDB7A; }
static col_t warn_col(void) { return SB(M_ACCESS, X_CB) ? 0xFFFFD34B : 0xFFFFC34B; }
static col_t bad_col(void) { return SB(M_ACCESS, X_CB) ? 0xFFFF8A2B : 0xFFFF5A4B; }

/* ================================================================ animation presets */
static void anim_apply_preset(int p) {
    Module *a = &mods[M_ANIM];
    /* speed, intensity, open, close, easing, sidebar, page, cards, hover, toggle, button */
    static const float P[9][11] = {
        {1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0},       /* Smooth */
        {1.8f, 0.7f, 1, 0, 1, 0, 0, 1, 2, 0, 0}, /* Fast */
        {1, 1.2f, 4, 0, 2, 0, 0, 0, 0, 0, 0},    /* Bouncy */
        {0.8f, 1, 4, 3, 3, 0, 0, 0, 0, 0, 0},    /* Elastic */
        {1, 1, 0, 0, 0, 1, 1, 1, 2, 0, 0},       /* Fade */
        {1, 1.4f, 1, 2, 1, 0, 0, 0, 0, 0, 0},    /* Slide */
        {1, 1, 3, 3, 0, 1, 1, 1, 1, 0, 0},       /* Scale */
        {2, 0.4f, 0, 0, 4, 1, 1, 2, 2, 0, 1},    /* Minimal */
        {1, 0, 5, 5, 4, 2, 2, 2, 3, 1, 1},       /* None */
    };
    if (p < 0 || p > 8) return;
    static const int idx[11] = {AN_SPEED, AN_INT, AN_OPEN, AN_CLOSE, AN_EASE, AN_SIDE, AN_PAGE, AN_CARDS, AN_HOVER, AN_TOGGLE, AN_BUTTON};
    for (int i = 0; i < 11; i++) a->s[idx[i]].v = P[p][i];
}
static int reduced_motion(void) { return SB(M_ACCESS, X_REDUCED); }
static float anim_speed(void) { return SV(M_ANIM, AN_SPEED); }
static float anim_int(void) { return reduced_motion() ? 0 : SV(M_ANIM, AN_INT); }
static float ease_curve(int type, float t) {
    t = clampf(t, 0, 1);
    switch (type) {
    case 1: { float u = 1 - t; return 1 - u * u * u; }
    case 2: { float c1 = 1.70158f, c3 = c1 + 1, u = t - 1; return 1 + c3 * u * u * u + c1 * u * u; }
    case 3: { if (t <= 0 || t >= 1) return t;
              /* 2^(-10t): whole powers of two times a polynomial for the fractional part */
              float x = -10 * t, i = (float)(int)x; if (i > x) i -= 1; float f = x - i, p = 1 + f * (0.6931472f + f * (0.2402265f + f * 0.0555041f));
              for (int k = 0; k > (int)i; k--) p *= 0.5f;
              return p * fsin((t * 10 - 0.75f) * 2.0943951f) + 1; }
    case 4: return t;
    default: return t * t * (3 - 2 * t);
    }
}
