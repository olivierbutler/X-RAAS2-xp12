/*
 * CDDL HEADER START
 *
 * The contents of this file are subject to the terms of the
 * Common Development and Distribution License, Version 1.0 only
 * (the "License").  You may not use this file except in compliance
 * with the License.
 *
 * You can obtain a copy of the license in the file COPYING
 * or http://www.opensource.org/licenses/CDDL-1.0.
 * See the License for the specific language governing permissions
 * and limitations under the License.
 *
 * When distributing Covered Code, include this CDDL HEADER in each
 * file and include the License file COPYING.
 * If applicable, add the following below this CDDL HEADER, with the
 * fields enclosed by brackets "[]" replaced with your own identifying
 * information: Portions Copyright [yyyy] [name of copyright owner]
 *
 * CDDL HEADER END
 */
/*
 * Copyright 2017 Saso Kiselkov. All rights reserved.
 */

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <string>
#include <vector>

#include <XPLMDataAccess.h>
#include <XPLMDisplay.h>
#include <XPLMGraphics.h>
#include <XPLMMenus.h>
#include <XPLMPlanes.h>
#include <XPLMProcessing.h>
#include <XPLMUtilities.h>
#include <XPStandardWidgets.h>
#include <XPWidgets.h>

#include <acfutils/assert.h>
#include <acfutils/list.h>
#include <acfutils/time.h>
#include <acfutils/widget.h>

#include "dbg_gui.h"
#include "init_msg.h"
#include "nd_alert.h"
#include "snd_sys.h"
#include "xraas2.h"
#include "xraas_cfg.h"

#include "xp_img_window.h"
#include "contrib/ImgWindowChrome.h"
#include "contrib/ImgWindowPrefs.h"
#include "manual_window.h"
#include "toast_overlay.h"

#include "gui.h"
#include "gui_tooltips.h"

#ifdef XRAAS_IS_EMBEDDED
#define XRAAS_MENU_NAME_STANDALONE "X-RAAS (embedded)"
#if ACF_TYPE == FF_A320_ACF_TYPE
#define XRAAS_MENU_NAME "X-RAAS (Airbus A320)"
#else /* !ACF_TYPE */
#define XRAAS_MENU_NAME "X-RAAS (embedded)"
#endif /* !ACF_TYPE */
#else  /* !XRAAS_IS_EMBEDDED */
#define XRAAS_MENU_NAME "X-RAAS"
#endif /* !XRAAS_IS_EMBEDDED */

#define CONFIG_GUI_CMD_NAME "X-RAAS configuration..."
#define DBG_GUI_TOGGLE_CMD_NAME "Toggle debug overlay"
#define RAAS_RESET_CMD_NAME "Reset"
#define RECREATE_CACHE_CMD_NAME "Recreate data cache"

#if IBM
#define NEWLINE "\r\n"
#else /* !IBM */
#define NEWLINE "\n"
#endif /* !IBM */

#define COPYRIGHT_TITLE XRAAS_MENU_NAME " " XRAAS2_VERSION
#define COPYRIGHT1      "© 2017-" COPYRIGHT_YEAR " S.Kiselkov, O.Butler. All rights reserved."
#define COPYRIGHT2                                     \
    "X-RAAS is open-source software. See COPYING for " \
    "more information."
#define TOOLTIP_HINT                                       \
    "Hint: hover or click labels above for tooltips; "     \
    "adjust window style at top."

const char *config_status = NULL;
bool_t config_status_onerror = B_FALSE;
static float config_status_expires_at = 0.0f;
static constexpr float CONFIG_STATUS_TTL_SEC = 5.0f;

static void clear_config_status(void)
{
    config_status = NULL;
    config_status_onerror = B_FALSE;
    config_status_expires_at = 0.0f;
}

static void set_config_status(const char *msg, bool_t is_error)
{
    config_status = msg;
    config_status_onerror = is_error;
    config_status_expires_at = XPLMGetElapsedTime() + CONFIG_STATUS_TTL_SEC;
}
const char *reset_airline_success = "Airline configuration reset successful";
const char *reset_aircraft_success = "Aircraft configuration reset successful";
const char *reset_global_success = "Global configuration reset successful";
const char *saved_airline_success = "Airline configuration saved";
const char *saved_aircraft_success = "Aircraft configuration saved";
const char *saved_global_success = "Global configuration saved";

const char *save_airline_not_supported = "Saving the configuration for the default livery is not supported";
const char *error_writing_cfg = "Error writing configuration, see Log.txt for details.";
const char *error_reset_cfg = "Error resetting configuration, see Log.txt for details.";

static bool_t gui_inited = B_FALSE;


enum
{
    CONFIG_GUI_CMD,
    DBG_GUI_TOGGLE_CMD,
    RAAS_RESET_CMD,
    RECREATE_CACHE_CMD
};

#define MAIN_WINDOW_W 840
#define MAIN_WINDOW_H 594
#define BUTTON_WIDTH 230

#define ROUNDED 8.0f
#define ERROR_COLOR ImVec4(1.0f, 0.0f, 0.0f, 1.0f)
#define SUCCESS_COLOR ImVec4(0.0f, 1.0f, 0.0f, 1.0f)
#define LINE_COLOR IM_COL32(255, 255, 255, 255)
#define LINE_THICKNESS 1.0f
#define BUTTON_DISABLED 0.5f

void create_setup_window(void);
static void save_config(xraas_state_config_t *, conf_target_t);
static void reset_config(conf_target_t);
bool imgui_initied = B_FALSE;
const char *default_font_label = "default (ShareTech)";

static int plugins_menu_item;
static XPLMMenuID root_menu, docs_menu = NULL;
static int dbg_gui_menu_item, docs_menu_item = -1;
static int user_manual_menu_item = -1, avionics_guide_menu_item = -1;

static XPLMCommandRef toggle_cfg_gui_cmd = NULL, toggle_dbg_gui_cmd = NULL,
                      toggle_user_manual_cmd = NULL, toggle_avionics_guide_cmd = NULL,
                      recreate_cache_cmd = NULL, raas_reset_cmd = NULL;

// ## at the beginning of the string is mandatory for imgui
// they will not be dispayed in the gui window
static const char *monitor_names[NUM_MONITORS] = {
    "##Approaching runway on ground",    /* APCH_RWY_ON_GND_MON */
    "##Approaching runway in air",       /* APCH_RWY_IN_AIR_MON */
    "##Approaching short runway in air", /* APCH_RWY_IN_AIR_SHORT_MON */
    "##On runway lined up",              /* ON_RWY_LINEUP_MON */
    "##On short runway lined up",        /* ON_RWY_LINEUP_SHORT_MON */
    "##On runway lined up flaps",        /* ON_RWY_FLAP_MON */
    "##Short runway takeoff",            /* ON_RWY_TKOFF_SHORT_MON */
    "##On runway extended holding",      /* ON_RWY_HOLDING_MON */
    "##Taxiway takeoff",                 /* TWY_TKOFF_MON */
    "##Distance remaining on landing",   /* DIST_RMNG_LAND_MON */
    "##Distance remaining on RTO",       /* DIST_RMNG_RTO_MON */
    "##Taxiway landing",                 /* TWY_LAND_MON */
    "##Approaching runway end",          /* RWY_END_MON */
    "##Too high approach (upper gate)",  /* APCH_TOO_HIGH_UPPER_MON */
    "##Too high approach (lower gate)",  /* APCH_TOO_HIGH_LOWER_MON */
    "##Too fast approach (upper gate)",  /* APCH_TOO_FAST_UPPER_MON */
    "##Too fast approach (lower gate)",  /* APCH_TOO_FAST_LOWER_MON */
    "##Landing flaps (upper gate)",      /* APCH_FLAPS_UPPER_MON */
    "##Landing flaps (lower gate)",      /* APCH_FLAPS_LOWER_MON */
    "##Unstable approach",               /* APCH_UNSTABLE_MON */
    "##QNE altimeter setting",           /* ALTM_QNE_MON */
    "##QNH altimeter setting",           /* ALTM_QNH_MON */
    "##QFE altimeter setting",           /* ALTM_QFE_MON */
    "##Long landing",                    /* LONG_LAND_MON */
    "##Late rotation"                    /* LATE_ROTATION_MON */
};

struct ConfigDiffRow
{
    std::string setting;
    std::string currentVal;
    std::string afterVal;
};

static std::string NormalizeOverlayFontLabel(const char *fontName)
{
    if (!fontName || fontName[0] == '\0' ||
        strcmp(fontName, ND_alert_overlay_default_font) == 0 ||
        strcmp(fontName, default_font_label) == 0)
    {
        return default_font_label;
    }
    return fontName;
}

static const char *FormatAlertFilterName(int filterVal)
{
    switch (filterVal)
    {
    case ND_ALERT_NONROUTINE:
        return "NON-R";
    case ND_ALERT_CAUTION:
        return "CAUT";
    case ND_ALERT_ROUTINE:
    default:
        return "ALL";
    }
}

static std::string GetCurrentAircraftName(bool *outIsUiName = nullptr)
{
    if (outIsUiName)
        *outIsUiName = false;
    static bool sUiNameDrChecked = false;
    static XPLMDataRef sUiNameDr = nullptr;
    if (!sUiNameDrChecked)
    {
        sUiNameDr = XPLMFindDataRef("sim/aircraft/view/acf_ui_name");
        sUiNameDrChecked = true;
    }
    if (sUiNameDr != nullptr)
    {
        char buf[256] = "";
        int n = XPLMGetDatab(sUiNameDr, buf, 0, static_cast<int>(sizeof(buf) - 1));
        if (n > 0)
        {
            if (n >= static_cast<int>(sizeof(buf)))
                n = static_cast<int>(sizeof(buf) - 1);
            buf[n] = '\0';
            const char *s = buf;
            while (*s && std::isspace(static_cast<unsigned char>(*s)))
                ++s;
            const char *e = s + strlen(s);
            while (e > s && std::isspace(static_cast<unsigned char>(*(e - 1))))
                --e;
            if (e > s)
            {
                std::string cand(s, static_cast<size_t>(e - s));
                std::string lower = cand;
                for (char &ch : lower)
                    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                if (lower != "none" && lower != "n/a" &&
                    lower != "unknown" && lower != "untitled")
                {
                    if (outIsUiName)
                        *outIsUiName = true;
                    return cand;
                }
            }
        }
    }
    char acfFile[512] = "";
    char acfPath[512] = "";
    XPLMGetNthAircraftModel(0, acfFile, acfPath);
    return std::string(acfFile);
}

static std::string FormatAircraftBadgeMd(const std::string &name, bool isUiName)
{
    if (name.empty())
        return "";
    return isUiName
        ? ("<badge=#2e7d32 fg=#ffffff bold>" + name + "</badge>")
        : ("<badge=#0b3d4a fg=#ffffff mono bold>" + name + "</badge>");
}

static std::string MakeShortRelPath(const char *fullPath)
{
    if (!fullPath || fullPath[0] == '\0')
        return "";
    std::string p(fullPath);
    if (xraas_xpdir && xraas_xpdir[0] != '\0')
    {
        const size_t rootLen = strlen(xraas_xpdir);
        if (p.size() > rootLen && p.compare(0, rootLen, xraas_xpdir) == 0)
        {
            size_t start = rootLen;
            while (start < p.size() && (p[start] == '/' || p[start] == '\\'))
                ++start;
            p = p.substr(start);
        }
    }
    for (char &c : p)
    {
        if (c == '\\')
            c = '/';
    }
    return p;
}

static std::vector<ConfigDiffRow> BuildConfigDiffs(
    const xraas_state_config_t &cur, const xraas_state_config_t &after)
{
    std::vector<ConfigDiffRow> rows;
    auto addBool = [&](const char *label, bool_t a, bool_t b,
                       const char *onStr = "ON", const char *offStr = "OFF") {
        const bool ba = (a != B_FALSE);
        const bool bb = (b != B_FALSE);
        if (ba != bb)
        {
            rows.push_back({label, ba ? onStr : offStr, bb ? onStr : offStr});
        }
    };
    auto addInt = [&](const char *label, int a, int b, const char *fmt) {
        if (a != b)
        {
            char bufA[64], bufB[64];
            std::snprintf(bufA, sizeof(bufA), fmt, a);
            std::snprintf(bufB, sizeof(bufB), fmt, b);
            rows.push_back({label, bufA, bufB});
        }
    };
    auto addDouble = [&](const char *label, double a, double b, double eps,
                         const char *fmt, double displayScale = 1.0) {
        if (std::fabs(a - b) > eps)
        {
            char bufA[64], bufB[64];
            std::snprintf(bufA, sizeof(bufA), fmt, a * displayScale);
            std::snprintf(bufB, sizeof(bufB), fmt, b * displayScale);
            rows.push_back({label, bufA, bufB});
        }
    };

    // Tab 1: General & Voice
    addBool("Enabled", cur.enabled, after.enabled);
    addBool("Distance units", cur.use_imperial, after.use_imperial, "Feet", "Meters");
    addBool("US runway numbers", cur.us_runway_numbers, after.us_runway_numbers);
    addBool("Speak units", cur.speak_units, after.speak_units);
    addBool("Shared audio driver context", cur.openal_shared, after.openal_shared);
#if !LIN
    addBool("Use Text-To-Speech", cur.use_tts, after.use_tts);
#endif
    addBool("Voice gender", cur.voice_female, after.voice_female, "Female", "Male");
    addBool("Landing callout", cur.say_deep_landing, after.say_deep_landing,
            "DEEP LANDING", "LONG LANDING");

    // Tab 1: Visual Alerts & Startup
    addBool("Visual alerts", cur.nd_alerts_enabled, after.nd_alerts_enabled);
    addBool("Visual alert overlay", cur.nd_alert_overlay_enabled, after.nd_alert_overlay_enabled);
    addBool("Always use alert overlay", cur.nd_alert_overlay_force, after.nd_alert_overlay_force);
    addBool("Silence in external views", cur.disable_ext_view, after.disable_ext_view);
    addBool("Show in replay mode", cur.override_replay, after.override_replay);
    addBool("Start up in helicopters", cur.allow_helos, after.allow_helos);
    addBool("Show startup notification", cur.startup_notify, after.startup_notify);
    addBool("Notify on auto-inhibit", cur.auto_disable_notify, after.auto_disable_notify);
    addBool("Override electrical check", cur.override_electrical, after.override_electrical);

    // Tab 2: Monitors
    for (int i = 0; i < NUM_MONITORS; i++)
    {
        if ((cur.monitors[i] != B_FALSE) != (after.monitors[i] != B_FALSE))
        {
            std::string label = std::string("Monitor: ") + (monitor_names[i] + 2);
            rows.push_back({label,
                            (cur.monitors[i] != B_FALSE) ? "ON" : "OFF",
                            (after.monitors[i] != B_FALSE) ? "ON" : "OFF"});
        }
    }

    // Tab 3: Customize Parameters
    addInt("Min engines", cur.min_engines, after.min_engines, "%d");
    addInt("Min MTOW", cur.min_mtow, after.min_mtow, "%d kg");
    addInt("Min takeoff length", cur.min_takeoff_dist, after.min_takeoff_dist, "%d m");
    addInt("Min landing length", cur.min_landing_dist, after.min_landing_dist, "%d m");
    addInt("Min rotation distance", cur.min_rotation_dist, after.min_rotation_dist, "%d m");
    addDouble("Min rotation angle", cur.min_rotation_angle, after.min_rotation_angle,
              0.05, "%.1f deg");
    addInt("Stop distance cutoff", cur.stop_dist_cutoff, after.stop_dist_cutoff, "%d m");
    addDouble("Min takeoff flaps", cur.min_takeoff_flap, after.min_takeoff_flap,
              0.005, "%.0f%%", 100.0);
    addDouble("Max takeoff flaps", cur.max_takeoff_flap, after.max_takeoff_flap,
              0.005, "%.0f%%", 100.0);
    addDouble("Min landing flaps", cur.min_landing_flap, after.min_landing_flap,
              0.005, "%.0f%%", 100.0);
    addInt("On runway hold initial", cur.on_rwy_warn_initial, after.on_rwy_warn_initial, "%d sec");
    addInt("On runway hold repeat", cur.on_rwy_warn_repeat, after.on_rwy_warn_repeat, "%d sec");
    addInt("On runway hold max", cur.on_rwy_warn_max_n, after.on_rwy_warn_max_n, "%d");
    addDouble("GPA limit multiplier", cur.gpa_limit_mult, after.gpa_limit_mult,
              0.005, "%.2f x");
    addDouble("GPA limit maximum", cur.gpa_limit_max, after.gpa_limit_max,
              0.05, "%.1f deg");
    addInt("Long landing limit (abs)", cur.long_land_lim_abs, after.long_land_lim_abs, "%d m");
    addDouble("Long landing limit (frac)", cur.long_land_lim_fract, after.long_land_lim_fract,
              0.005, "%.0f%%", 100.0);
    addDouble("Audio volume", cur.voice_volume, after.voice_volume,
              0.005, "%.0f%%", 100.0);
    if (cur.nd_alert_filter != after.nd_alert_filter)
    {
        rows.push_back({"Visual alert filter",
                        FormatAlertFilterName(cur.nd_alert_filter),
                        FormatAlertFilterName(after.nd_alert_filter)});
    }
    addInt("Visual alert timeout", cur.nd_alert_timeout, after.nd_alert_timeout, "%d sec");
    {
        const std::string fontA = NormalizeOverlayFontLabel(cur.nd_alert_overlay_font);
        const std::string fontB = NormalizeOverlayFontLabel(after.nd_alert_overlay_font);
        if (fontA != fontB)
        {
            rows.push_back({"Overlay font file", fontA, fontB});
        }
    }
    addInt("Overlay font size", cur.nd_alert_overlay_font_size,
           after.nd_alert_overlay_font_size, "%d px");

    return rows;
}

static char *gen_config(xraas_state_config_t *config)
{
    char *conf_text = NULL;
    size_t conf_sz = 0;

    append_format(
        &conf_text, &conf_sz,
        "# This configuration file was automatically generated using the\n"
        "# X-RAAS configuration GUI." NEWLINE NEWLINE);

#define GEN_BOOL_CONF(widget)                             \
    append_format(                                        \
        &conf_text, &conf_sz, "%s = %s" NEWLINE, #widget, \
        (config->widget                                   \
             ? "true"                                     \
             : "false"))

    GEN_BOOL_CONF(enabled);
    GEN_BOOL_CONF(allow_helos);
    GEN_BOOL_CONF(startup_notify);
    GEN_BOOL_CONF(auto_disable_notify);
    GEN_BOOL_CONF(use_imperial);
    GEN_BOOL_CONF(us_runway_numbers);
    for (int i = 0; i < NUM_MONITORS; i++)
        append_format(
            &conf_text, &conf_sz, "%s = %s" NEWLINE, monitor_conf_keys[i],
            config->monitors[i]
                ? "true"
                : "false");
    GEN_BOOL_CONF(disable_ext_view);
    GEN_BOOL_CONF(override_electrical);
    GEN_BOOL_CONF(override_replay);
    GEN_BOOL_CONF(speak_units);
#if !LIN
    GEN_BOOL_CONF(use_tts);
#endif /* !LIN */
    GEN_BOOL_CONF(voice_female);
    GEN_BOOL_CONF(say_deep_landing);
    GEN_BOOL_CONF(nd_alerts_enabled);
    GEN_BOOL_CONF(nd_alert_overlay_enabled);
    GEN_BOOL_CONF(nd_alert_overlay_force);
    GEN_BOOL_CONF(openal_shared);

#undef GEN_BOOL_CONF

#define GEN_NUM_CONF(field, fmt)                                         \
    do                                                                   \
    {                                                                    \
        append_format(&conf_text, &conf_sz, "%s = " fmt NEWLINE, #field, \
                      config->field);                                    \
    } while (0)

#if ACF_TYPE == NO_ACF_TYPE
    /* These don't make sense in type-specific embedded scenarios */
    GEN_NUM_CONF(min_engines, "%d");
    GEN_NUM_CONF(min_mtow, "%d");
#endif
    GEN_NUM_CONF(min_takeoff_dist, "%d");
    GEN_NUM_CONF(min_landing_dist, "%d");
    GEN_NUM_CONF(min_rotation_dist, "%d");
    GEN_NUM_CONF(min_rotation_angle, "%g");
    GEN_NUM_CONF(stop_dist_cutoff, "%d");
    GEN_NUM_CONF(on_rwy_warn_initial, "%d");
    GEN_NUM_CONF(on_rwy_warn_repeat, "%d");
    GEN_NUM_CONF(on_rwy_warn_max_n, "%d");
    GEN_NUM_CONF(long_land_lim_abs, "%d");
    GEN_NUM_CONF(nd_alert_timeout, "%d");

    if (strlen(config->nd_alert_overlay_font) != 0 &&
        strcmp(config->nd_alert_overlay_font, "default") != 0 &&
        strcmp(config->nd_alert_overlay_font, default_font_label) != 0 &&
        strcmp(config->nd_alert_overlay_font, ND_alert_overlay_default_font) != 0)
        append_format(&conf_text, &conf_sz, "nd_alert_overlay_font = %s" NEWLINE,
                      config->nd_alert_overlay_font);
    GEN_NUM_CONF(nd_alert_overlay_font_size, "%d");
    GEN_NUM_CONF(nd_alert_filter, "%d");
#undef GEN_NUM_CONF

#define GEN_FRACT_CONF(scrollbar)                                                              \
    do                                                                                         \
    {                                                                                          \
        append_format(&conf_text, &conf_sz, "%s = %g" NEWLINE, #scrollbar, config->scrollbar); \
    } while (0)

    GEN_FRACT_CONF(long_land_lim_fract);
    GEN_FRACT_CONF(voice_volume);
#if ACF_TYPE == NO_ACF_TYPE
    /* We get these directly from the FMS of the host aircraft */
    GEN_FRACT_CONF(min_landing_flap);
    GEN_FRACT_CONF(min_takeoff_flap);
    GEN_FRACT_CONF(max_takeoff_flap);
#endif /* ACF_TYPE == NO_ACF_TYPE */
    GEN_FRACT_CONF(gpa_limit_max);
    GEN_FRACT_CONF(gpa_limit_mult);
    //   GEN_FRACT_CONF(nd_alert_filter);

#undef GEN_FRACT_CONF

    return (conf_text);
}

typedef struct
{
    const char *string;
    bool use_chinese;
    const char *value;
} comboList_t_;

typedef struct
{
    comboList_t_ *combo_list;
    int list_size;
    const char *name;
    int selected;
} comboList_t;

comboList_t_ nd_alert_filter_list_[] = {
    {"ALL", B_FALSE, "0"},
    {"NON-R", B_FALSE, "1"},
    {"CAUT", B_FALSE, "2"}};

comboList_t nd_alert_filter_list = {nd_alert_filter_list_, IM_ARRAYSIZE(nd_alert_filter_list_),
                                    "##nd_alert_filter", 0};

static ImGui::WindowChromeState &prefs_chrome_state()
{
    static ImGui::WindowChromeState s_state;
    return s_state;
}

class SettingsWindow : public XPImgWindow
{
public:
    SettingsWindow(WndMode _mode = WND_MODE_FLOAT_CENTERED);
    void SetVisible(bool) override;
    void CenterText(const char *text);
    bool CenterButton(const char *text);
    void Tooltip(const char *tip);
    void LabelWithTooltip(const char *label, const char *tip);
    bool_t comboList(comboList_t *list, const char *tip = nullptr);
    std::string ExportStateString() const
    {
        return ImgWindowChrome::ExportStateString(*this, prefs_chrome_state());
    }
    bool ImportStateString(const char *str)
    {
        return ImgWindowChrome::ImportStateString(*this, prefs_chrome_state(), str);
    }
    bool_t save_disabled;

    ~SettingsWindow()
    {
        xraas_ui_prefs_save_if_dirty();
        xraas_ui_prefs().Unbind("config_window");
    }

    bool_t getIsDestroy(void) { return is_destroy; }

private:
    ImGui::WindowChromeConfig mChromeConfig;
    bool mChromeThemeApplied = false;
    bool mFontDialogOpen = false;
    std::string mFontDialogPath;
    bool mCfgHelpOpen = false;
    ImVec2 mCfgHelpAnchorMin = ImVec2(0.0f, 0.0f);
    ImVec2 mCfgHelpAnchorMax = ImVec2(0.0f, 0.0f);
    bool mResetPreviewOpen = false;
    conf_target_t mResetPreviewTarget = CONFIG_TARGET_LIVERY;
    ImVec2 mResetPreviewAnchorMin[3] = {ImVec2(0.0f, 0.0f), ImVec2(0.0f, 0.0f), ImVec2(0.0f, 0.0f)};
    ImVec2 mResetPreviewAnchorMax[3] = {ImVec2(0.0f, 0.0f), ImVec2(0.0f, 0.0f), ImVec2(0.0f, 0.0f)};
    std::string mResetPreviewBadge;
    std::string mResetPreviewStatus;
    ImVec4 mResetPreviewStatusBg = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    ImVec4 mResetPreviewStatusFg = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    std::string mResetPreviewIntroMd;
    std::string mResetPreviewColHeader;
    std::vector<ConfigDiffRow> mResetPreviewDiffs;
    std::string mResetPreviewFooterNote;
    int mPendingTab = -1;
    float mVolPreviewAt = -1.0f;
    int mLastVolPreviewIdx = -1;
    float mImGeeBadgeW = 0.0f;
    float mImGeeBadgeH = 0.0f;
    bool mLastVrEnabled = false;
    bool_t is_destroy;
    xraas_state_config_t config;
    void LoadConfig(void);
    void RefreshResetPreview(conf_target_t target);
    void comboList_free(comboList_t *list);
    void buildPreferencesContent();

protected:
    ImGuiWindowFlags_ beforeBegin() override;
    void buildInterface() override;
};

SettingsWindow::SettingsWindow(WndMode _mode)
    : XPImgWindow((_mode == WND_MODE_FLOAT_CENTERED && xraas_ui_prefs().HasKey("config_window"))
                      ? WND_MODE_FLOAT_OR_VR
                      : ((_mode == WND_MODE_FLOAT_CENTERED) ? WND_MODE_FLOAT_CNT_VR : _mode),
                  WND_STYLE_CHROME,
                  WndRect(0, MAIN_WINDOW_H, MAIN_WINDOW_W, 0))
{
    mLastVrEnabled = IsVREnabled();
    SetWindowTitle(XRAAS_MENU_NAME " Configuration");
    SetWindowResizingLimits(520, 360, 2400, 1800);
    mChromeConfig.title = XRAAS_MENU_NAME " Configuration";
    mChromeConfig.tier = ImGui::WindowChromeTier::Panel;
    mChromeConfig.width_policy = ImGui::WindowChromeWidthPolicy::MinWidthLock;
    mChromeConfig.enable_row1 = true;
    mChromeConfig.enable_close_button = true;
    mChromeConfig.enable_popout_button = true;
    mChromeConfig.enable_zoom = true;
    mChromeConfig.zoom_commit_delay_sec = 0.50f;
    mChromeConfig.enable_fit = true;
    mChromeConfig.enable_theme = true;
    mChromeConfig.enable_glass = true;
    mChromeConfig.enable_opacity = true;
    mChromeConfig.enable_cursor_toggle = true;
    SetBaselineMinContentSize(776, 550, 2400, 1800);

    const bool loaded = xraas_ui_prefs().Bind("config_window", *this);
    ImGui::WindowChromeState &chrome = prefs_chrome_state();
    mChromeThemeApplied = false;
    SetImgCursorHandling(chrome.dynamic_cursors);
    SetCurrentZoomScale(chrome.GetZoom());
    if (!loaded && std::fabs(chrome.GetZoom() - 1.0f) > 0.0005f)
    {
        ScaleWindowGeometry(1.0f, chrome.GetZoom());
    }
    LoadConfig();
}

void SettingsWindow::SetVisible(bool inIsVisible)
{
    if (inIsVisible)
    {
        LoadConfig();
    }
    else
    {
        clear_config_status();
        mFontDialogOpen = false;
        mCfgHelpOpen = false;
        mResetPreviewOpen = false;
        xraas_ui_prefs_save_if_dirty();
    }
    XPImgWindow::SetVisible(inIsVisible);
}
void SettingsWindow::LoadConfig(void)
{
    config = xraas_state->config;
    if (strcmp(config.nd_alert_overlay_font,
               ND_alert_overlay_default_font) == 0)
    {
        strcpy(config.nd_alert_overlay_font, default_font_label);
    }
}

void SettingsWindow::RefreshResetPreview(conf_target_t target)
{
    mResetPreviewTarget = target;
    mResetPreviewDiffs.clear();
    mResetPreviewFooterNote.clear();

    bool_t hasGlobal = B_FALSE, hasAircraft = B_FALSE, hasLivery = B_FALSE;
    xraas_state_config_t beforeCfg{}, afterCfg{};
    if (target == CONFIG_TARGET_LIVERY)
    {
        xraas_preview_config_stack(&beforeCfg, B_TRUE, B_TRUE, B_TRUE,
                                   &hasGlobal, &hasAircraft, &hasLivery);
        xraas_preview_config_stack(&afterCfg, B_TRUE, B_TRUE, B_FALSE,
                                   nullptr, nullptr, nullptr);
    }
    else if (target == CONFIG_TARGET_AIRCRAFT)
    {
        xraas_preview_config_stack(&beforeCfg, B_TRUE, B_TRUE, B_FALSE,
                                   &hasGlobal, &hasAircraft, &hasLivery);
        xraas_preview_config_stack(&afterCfg, B_TRUE, B_FALSE, B_FALSE,
                                   nullptr, nullptr, nullptr);
    }
    else
    {
        xraas_preview_config_stack(&beforeCfg, B_TRUE, B_FALSE, B_FALSE,
                                   &hasGlobal, &hasAircraft, &hasLivery);
        xraas_preview_config_stack(&afterCfg, B_FALSE, B_FALSE, B_FALSE,
                                   nullptr, nullptr, nullptr);
    }

    const bool targetExists = (target == CONFIG_TARGET_LIVERY)
                                  ? (hasLivery != B_FALSE)
                                  : ((target == CONFIG_TARGET_AIRCRAFT)
                                         ? (hasAircraft != B_FALSE)
                                         : (hasGlobal != B_FALSE));
    const bool isActiveScope = (config.cfg_type == target);

    const char *scopeName = (target == CONFIG_TARGET_LIVERY)
                                ? "Airline"
                                : ((target == CONFIG_TARGET_AIRCRAFT) ? "Aircraft" : "Global");
    mResetPreviewBadge = scopeName;

    std::string fileRelPath;
    if (target == CONFIG_TARGET_LIVERY)
    {
        fileRelPath = MakeShortRelPath(xraas_cfg_liv_fullpath);
    }
    else if (target == CONFIG_TARGET_AIRCRAFT)
    {
        fileRelPath = MakeShortRelPath(xraas_cfg_acf_fullpath);
    }
    else
    {
        char *gp = mkpathname(xraas_prefsdir, "X-RAAS.cfg", NULL);
        fileRelPath = MakeShortRelPath(gp);
        free(gp);
    }

    std::string fallbackLabel;
    if (target == CONFIG_TARGET_LIVERY)
    {
        if (hasAircraft)
            fallbackLabel = "**Aircraft** (`" + MakeShortRelPath(xraas_cfg_acf_fullpath) + "`)";
        else if (hasGlobal)
            fallbackLabel = "**Global** (`Output/preferences/X-RAAS.cfg`)";
        else
            fallbackLabel = "**Factory Defaults**";
    }
    else if (target == CONFIG_TARGET_AIRCRAFT)
    {
        if (hasGlobal)
            fallbackLabel = "**Global** (`Output/preferences/X-RAAS.cfg`)";
        else
            fallbackLabel = "**Factory Defaults**";
    }
    else
    {
        fallbackLabel = "**Factory Defaults**";
    }

    bool curAcfIsUi = false;
    const std::string curAcfName = GetCurrentAircraftName(&curAcfIsUi);
    const std::string curAcfBadge = FormatAircraftBadgeMd(curAcfName, curAcfIsUi);
    if (!targetExists)
    {
        mResetPreviewStatus = "NOT SAVED";
        mResetPreviewStatusBg = ImVec4(0.32f, 0.36f, 0.40f, 1.0f);
        mResetPreviewStatusFg = ImVec4(0.92f, 0.94f, 0.96f, 1.0f);

        std::string acfHeader;
        if (target == CONFIG_TARGET_AIRCRAFT && !curAcfBadge.empty())
            acfHeader = "**Aircraft:** " + curAcfBadge + "\n\n";

        if (target == CONFIG_TARGET_LIVERY && fileRelPath.empty())
        {
            mResetPreviewIntroMd =
                "The **default livery** does not support Airline-level configuration files.\n\n"
                "Currently inheriting from " + fallbackLabel + ".";
        }
        else if (!isActiveScope)
        {
            const char *activeScopeName =
                (config.cfg_type == CONFIG_TARGET_LIVERY)
                    ? "Airline"
                    : ((config.cfg_type == CONFIG_TARGET_AIRCRAFT) ? "Aircraft" : "Global");
            mResetPreviewIntroMd = acfHeader +
                "No **" + std::string(scopeName) + "** configuration file exists on disk" +
                (fileRelPath.empty() ? "." : (" (`" + fileRelPath + "`).")) +
                "\n\nNothing to reset -- **" + std::string(scopeName) + "** uses " +
                fallbackLabel + " whenever no higher-priority **" +
                std::string(activeScopeName) + "** override is active.";
        }
        else
        {
            mResetPreviewIntroMd = acfHeader +
                "No **" + std::string(scopeName) + "** configuration file exists on disk" +
                (fileRelPath.empty() ? "." : (" (`" + fileRelPath + "`).")) +
                "\n\nNothing to reset -- X-RAAS is currently using " + fallbackLabel + ".";
        }
        if (isActiveScope)
        {
            const auto unsaved = BuildConfigDiffs(config, beforeCfg);
            if (!unsaved.empty())
            {
                mResetPreviewColHeader = "Unsaved";
                mResetPreviewDiffs = unsaved;
                mResetPreviewFooterNote =
                    "You have unsaved edits in this window (not written to disk yet).";
            }
        }
        return;
    }

    const bool overriddenByHigher =
        (target == CONFIG_TARGET_AIRCRAFT && config.cfg_type == CONFIG_TARGET_LIVERY) ||
        (target == CONFIG_TARGET_GLOBAL && config.cfg_type != CONFIG_TARGET_GLOBAL);

    if (isActiveScope)
    {
        mResetPreviewStatus = "ACTIVE FILE";
        if (target == CONFIG_TARGET_LIVERY)
        {
            mResetPreviewStatusBg = ImVec4(0.14f, 0.32f, 0.49f, 1.0f);
            mResetPreviewStatusFg = ImVec4(0.86f, 0.95f, 1.00f, 1.0f);
        }
        else if (target == CONFIG_TARGET_AIRCRAFT)
        {
            mResetPreviewStatusBg = ImVec4(0.18f, 0.39f, 0.22f, 1.0f);
            mResetPreviewStatusFg = ImVec4(0.86f, 0.99f, 0.89f, 1.0f);
        }
        else
        {
            mResetPreviewStatusBg = ImVec4(0.30f, 0.38f, 0.44f, 1.0f);
            mResetPreviewStatusFg = ImVec4(0.92f, 0.96f, 1.00f, 1.0f);
        }
    }
    else
    {
        mResetPreviewStatus = "OVERRIDDEN";
        mResetPreviewStatusBg = ImVec4(0.46f, 0.36f, 0.16f, 1.0f);
        mResetPreviewStatusFg = ImVec4(0.98f, 0.95f, 0.86f, 1.0f);
    }

    const xraas_state_config_t &currentBasis = isActiveScope ? config : beforeCfg;
    mResetPreviewColHeader = isActiveScope ? "Current" : "Saved";
    mResetPreviewDiffs = BuildConfigDiffs(currentBasis, afterCfg);

    const int unsavedCount = isActiveScope
                                 ? static_cast<int>(BuildConfigDiffs(config, beforeCfg).size())
                                 : 0;

    std::string intro;
    if (target == CONFIG_TARGET_AIRCRAFT && !curAcfBadge.empty())
        intro += "**Aircraft:** " + curAcfBadge + "\n";
    intro += "**File:** `" + fileRelPath + "`\n\n";
    if (overriddenByHigher)
    {
        const char *higherName = (config.cfg_type == CONFIG_TARGET_LIVERY) ? "Airline" : "Aircraft";
        intro += "*Currently overridden by your active **" + std::string(higherName) +
                 "** config (reset higher scopes first to unlock **Reset " +
                 std::string(scopeName) + "**).*\n\n";
    }
    if (mResetPreviewDiffs.empty())
    {
        intro += "All settings in this file match " + fallbackLabel +
                 ". Clicking **Reset " + std::string(scopeName) +
                 "** will delete the file without changing any behavior.";
    }
    else
    {
        char countBuf[64];
        std::snprintf(countBuf, sizeof(countBuf), "%zu", mResetPreviewDiffs.size());
        intro += "Deleting this file will fall back to " + fallbackLabel +
                 " and change **" + std::string(countBuf) + "** setting" +
                 (mResetPreviewDiffs.size() == 1 ? ":" : "s:");
    }
    mResetPreviewIntroMd = intro;

    if (unsavedCount > 0)
    {
        char noteBuf[128];
        std::snprintf(noteBuf, sizeof(noteBuf),
                      "Includes %d unsaved edit%s in this window that resetting will also discard.",
                      unsavedCount, unsavedCount == 1 ? "" : "s");
        mResetPreviewFooterNote = noteBuf;
    }
}

void SettingsWindow::comboList_free(comboList_t *list)
{
    for (int i = 0; i < list->list_size; i++)
    {
        free((void *)list->combo_list[i].string);
        free((void *)list->combo_list[i].value);
    }
    free((void *)list->combo_list);
    list->list_size = 0;
}

bool_t SettingsWindow::comboList(comboList_t *list, const char *tip)
{
    bool_t is_changed = B_FALSE;
    if (!list || !list->combo_list || list->list_size <= 0)
        return B_FALSE;
    if (list->selected < 0 || list->selected >= list->list_size)
        list->selected = 0;

    comboList_t_ combo_previous = list->combo_list[list->selected];
    if (combo_previous.use_chinese && XPImgWindow::fontChinese)
    {
        ImGui::PushFont(XPImgWindow::fontChinese, 0.0f);
    }

    bool_t lang_combo = ImGui::BeginCombo(list->name, combo_previous.string, 0);
    if (combo_previous.use_chinese && XPImgWindow::fontChinese)
    {
        ImGui::PopFont();
    }
    if (!lang_combo)
    {
        if (ImGui::CycleItemOnMouseWheel(&list->selected, list->list_size, false, true))
        {
            is_changed = B_TRUE;
        }
        Tooltip(tip);
    }
    else
    {
        ImGui::SetWindowFontScale(prefs_chrome_state().GetZoom());
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
        {
            float wheel = ImGui::GetMouseWheelV(true);
            if (wheel != 0.0f && list->list_size > 1)
            {
                int step = (wheel < 0.0f) ? 1 : -1;
                int next = list->selected + step;
                if (next < 0)
                    next = 0;
                if (next >= list->list_size)
                    next = list->list_size - 1;
                if (next != list->selected)
                {
                    list->selected = next;
                    is_changed = B_TRUE;
                }
            }
        }
        for (int i = 0; i < list->list_size; i++)
        {
            bool is_selected = (i == list->selected);
            if (list->combo_list[i].use_chinese && XPImgWindow::fontChinese)
            {
                ImGui::PushFont(XPImgWindow::fontChinese, 0.0f);
            }
            if (ImGui::SelectableLink(list->combo_list[i].string, is_selected))
            {
                is_changed = (list->selected != i);
                list->selected = i;
            }
            if (list->combo_list[i].use_chinese && XPImgWindow::fontChinese)
            {
                ImGui::PopFont();
            }
            if (is_selected)
            {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    return is_changed;
}

void SettingsWindow::CenterText(const char *text)
{
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 textSize = ImGui::CalcTextSize(text);

    float textPosX = ImGui::GetCursorPosX() + (avail.x - textSize.x) * 0.5f;
    if (textPosX > 0.0f)
        ImGui::SetCursorPosX(textPosX);

    ImGui::TextUnformatted(text);
}

bool SettingsWindow::CenterButton(const char *text)
{
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 textSize = ImGui::CalcTextSize(text);
    float btnW = textSize.x + ImGui::GetStyle().FramePadding.x * 2.0f;

    float btnPosX = ImGui::GetCursorPosX() + (avail.x - btnW) * 0.5f;
    if (btnPosX > 0.0f)
        ImGui::SetCursorPosX(btnPosX);

    return ImGui::ButtonLink(text);
}

void SettingsWindow::Tooltip(const char *tip)
{
    if (tip && tip[0] != '\0')
    {
        // Isolate tooltip tables from outer layout tables' wide CellPadding.x (8-12px)
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(3.0f, 2.0f));
        ImGui::TimedTooltip::Markdown::Text("%s", tip);
        ImGui::PopStyleVar();
    }
}

void SettingsWindow::LabelWithTooltip(const char *label, const char *tip)
{
    if (tip && tip[0] != '\0')
    {
        ImGui::TextLink(label);
        Tooltip(tip);
    }
    else
    {
        ImGui::TextUnformatted(label);
    }
}

ImGuiWindowFlags_ SettingsWindow::beforeBegin()
{
    ImGui::WindowChromeState &chrome = prefs_chrome_state();
    if (!mChromeThemeApplied)
    {
        ImGui::ApplyWindowChromeTheme(chrome.theme_index);
        mChromeThemeApplied = true;
    }
    const ImGui::WindowChromeHost host =
        ImgWindowChrome::MakeHost(*this, IsResizableDecoration(), true,
                                  WindowAnchor::TopLeft(), 0.0f);
    ImgWindowChrome::PrepareFrameStyle(*this, host, chrome);

    return static_cast<ImGuiWindowFlags_>(ImGuiWindowFlags_NoScrollbar |
                                          ImGuiWindowFlags_NoScrollWithMouse);
}

void SettingsWindow::buildInterface()
{
    // Seamlessly move already-open Configuration into VR (or back to 2D) on live VR mode switches.
    const bool vrNow = IsVREnabled();
    if (vrNow != mLastVrEnabled || (vrNow && !IsInVR()))
    {
        mLastVrEnabled = vrNow;
        DeferSafeAction([this]() { moveForVR(); });
    }

    ImGui::WindowChromeState &chrome = prefs_chrome_state();
    mChromeConfig.title = XRAAS_MENU_NAME " Configuration";
    const ImGui::WindowChromeHost host =
        ImgWindowChrome::MakeHost(*this, IsResizableDecoration(), true,
                                  WindowAnchor::TopLeft(), 0.0f);

    ImGui::DrawWindowChromeBackdrop(host, chrome);
    const ImGui::WindowChromeActions act =
        ImGui::DrawWindowChromeBar(mChromeConfig, host, chrome);

    ImgWindowChrome::ApplyActions(*this, mChromeConfig, host, chrome, act, true,
                                  false);
    if (act.theme_changed || act.glass_changed || act.opacity_changed ||
        act.zoom_committed || act.cursors_changed || act.fit_requested ||
        act.popout_toggled)
    {
        MarkUserStateDirty();
    }

    if (ImGui::BeginZoomedViewport("##xraas_prefs_body", chrome.viewport,
                                   ImVec2(0.0f, 0.0f), ImGuiWindowFlags_None))
    {
        buildPreferencesContent();
    }
    ImGui::EndZoomedViewport(chrome.viewport);

    if (mFontDialogOpen)
    {
        const std::string fontsDir = (xraas_plugindir && xraas_plugindir[0] != '\0')
                                         ? (std::string(xraas_plugindir) + DIRSEP_S "data" DIRSEP_S "fonts")
                                         : std::string(".");
        if (ImGui::OpenFileDialog("Select ND Overlay Font", &mFontDialogOpen,
                                  &mFontDialogPath, fontsDir.c_str(),
                                  ".ttf;.otf", "Select Font", true))
        {
            std::string rel = mFontDialogPath;
            const std::string normBase = ImGui::Detail::NormalizePath(fontsDir);
            const std::string normSel = ImGui::Detail::NormalizePath(mFontDialogPath);
            if (normSel.size() > normBase.size() + 1 &&
                normSel.compare(0, normBase.size(), normBase) == 0 &&
                normSel[normBase.size()] == '/')
            {
                rel = normSel.substr(normBase.size() + 1);
            }
#if IBM
            for (char &c : rel)
            {
                if (c == '/')
                    c = '\\';
            }
#endif
            if (rel == ND_alert_overlay_default_font)
            {
                strlcpy(config.nd_alert_overlay_font, default_font_label,
                        sizeof(config.nd_alert_overlay_font));
            }
            else
            {
                strlcpy(config.nd_alert_overlay_font, rel.c_str(),
                        sizeof(config.nd_alert_overlay_font));
            }
        }
    }

    if (act.close_requested)
    {
        mFontDialogOpen = false;
        mCfgHelpOpen = false;
        mResetPreviewOpen = false;
        SetVisible(false);
    }
}

void SettingsWindow::buildPreferencesContent()
{
    const float zoom = prefs_chrome_state().GetZoom();
    const ImGuiStyle &baseStyle = ImGui::GetStyle();
    const float scaledFramePadY = (std::max)(1.0f, std::floor(baseStyle.FramePadding.y * zoom));
    const float scaledItemSpY   = (std::max)(1.0f, std::floor(baseStyle.ItemSpacing.y * zoom));
    const float scaledWinPadY   = (std::max)(2.0f, std::floor(8.0f * zoom));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ROUNDED);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(baseStyle.FramePadding.x, scaledFramePadY));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(baseStyle.ItemSpacing.x, scaledItemSpY));
    const float lineH = ImGui::GetTextLineHeightWithSpacing();
    const float frameH = ImGui::GetFrameHeightWithSpacing();
#ifdef XRAAS_IS_EMBEDDED
    const float footerButtonRows = 2.0f;
#else
    const float footerButtonRows = 3.0f;
#endif
    const float footerTextGap = std::round(2.0f * zoom);
    const float footerHeight =
        scaledItemSpY +
        frameH * footerButtonRows +
        footerTextGap + scaledItemSpY +
        lineH * 4.0f +
        8.0f;

#define SECTION_TILE(title)                                               \
    do                                                                    \
    {                                                                     \
        ImGui::TableNextRow();                                            \
        ImGui::TableNextColumn();                                         \
        ImVec2 rowMin = ImGui::GetItemRectMin();                          \
        ImGui::Text("%s", title);                                         \
        ImGui::TableNextColumn();                                         \
        ImGui::Text(" ");                                                 \
        ImVec2 rowMax = ImGui::GetItemRectMax();                          \
        ImVec2 rowBottomStart = ImVec2(rowMin.x, rowMax.y);               \
        ImVec2 rowBottomEnd = ImVec2(rowMax.x, rowMax.y);                 \
        ImGui::GetWindowDrawList()->AddLine(rowBottomStart, rowBottomEnd, \
                                            LINE_COLOR, LINE_THICKNESS);  \
    } while (0)

#define BLANK_ROW             \
    ImGui::TableNextRow();    \
    ImGui::TableNextColumn(); \
    ImGui::Text(" ");         \
    ImGui::TableNextRow()

#define STRINGIFY(x) STRINGIFY2(x)
#define STRINGIFY2(x) #x

#define CHECK_BOX_INLINE(var, label, tool_tip)                         \
    do                                                                 \
    {                                                                  \
        bool _val = (config.var != B_FALSE);                           \
        if (ImGui::MouseWheelCheckbox(label "##_" STRINGIFY(__LINE__), &_val)) \
            config.var = _val ? B_TRUE : B_FALSE;                      \
        Tooltip(tool_tip);                                             \
    } while (0)

#define CHECK_BOX_MONITOR_INLINE(idx)                                  \
    do                                                                 \
    {                                                                  \
        bool _val = (config.monitors[idx] != B_FALSE);                 \
        if (ImGui::MouseWheelCheckbox(monitor_names[idx] + 2, &_val))  \
            config.monitors[idx] = _val ? B_TRUE : B_FALSE;            \
        Tooltip(monitor_tooltips[idx]);                                \
    } while (0)

    // Dynamic interaction tooltips for Tab 3 controls -- reflects live mouse-wheel availability
    auto showControlHint = [](ImGuiID id, bool isDrag) {
        const ImVec2 rMin = ImGui::GetItemRectMin();
        const ImVec2 rMax = ImGui::GetItemRectMax();
        // Exclude the abutting right-hand Reset button so its own revert/restore tooltip shows cleanly
        const float resetZoneW = ImGui::GetFrameHeight() * 1.25f;
        const bool overTrack = (rMax.x - resetZoneW > rMin.x) &&
                               ImGui::IsMouseHoveringRect(rMin, ImVec2(rMax.x - resetZoneW, rMax.y)) &&
                               ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        const bool wheelOk = ImGui::IsMouseWheelControlActive();
        const char *hint = nullptr;
#if APL
#define EDIT_MOD_KEY "<kbd>Cmd</kbd>-click"
#else
#define EDIT_MOD_KEY "<kbd>Ctrl</kbd>-click"
#endif
        if (isDrag)
        {
            hint = wheelOk
                ? "### Adjust Value\n<!-- table: borderless noheader cols=\"86,250\" -->\n| Action | Effect |\n|---:|:---|\n| **Mouse wheel** | Step cleanly |\n| **Drag** | Scrub horizontally |\n| **Double-click** | Type exact value _(or " EDIT_MOD_KEY ")_ |"
                : "### Adjust Value\n<!-- table: borderless noheader cols=\"86,250\" -->\n| Action | Effect |\n|---:|:---|\n| **Drag** | Scrub horizontally |\n| **Double-click** | Type exact value _(or " EDIT_MOD_KEY ")_ |\n\n<small>_Mouse wheel is currently scrolling this pane; enlarge the window to enable wheel stepping._</small>";
        }
        else
        {
            hint = wheelOk
                ? "### Adjust Slider\n<!-- table: borderless noheader cols=\"86,250\" -->\n| Action | Effect |\n|---:|:---|\n| **Mouse wheel** | Step cleanly |\n| **Drag** | Slide horizontally |\n| " EDIT_MOD_KEY " | Type exact value |"
                : "### Adjust Slider\n<!-- table: borderless noheader cols=\"86,250\" -->\n| Action | Effect |\n|---:|:---|\n| **Drag** | Slide horizontally |\n| " EDIT_MOD_KEY " | Type exact value |\n\n<small>_Mouse wheel is currently scrolling this pane; enlarge the window to enable wheel stepping._</small>";
        }
#undef EDIT_MOD_KEY
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(3.0f, 2.0f));
        ImGui::TimedTooltip::TextMDProxy(id, overTrack, "%s", hint);
        ImGui::PopStyleVar();
    };

#define SLIDER_FLOAT(var, label, tool_tip, format, def_val, min, max, multiplier) \
    do                                                                            \
    {                                                                             \
        float temp = static_cast<float>(config.var * multiplier);                 \
        ImGui::TableNextRow();                                                    \
        ImGui::TableNextColumn();                                                 \
        LabelWithTooltip(label, tool_tip);                                        \
        ImGui::TableNextColumn();                                                 \
        ImGui::SetNextItemWidth(-FLT_MIN);                                        \
        ImGui::MouseWheelSliderWithReset("##" #var, &temp,                        \
                                         static_cast<float>(def_val),             \
                                         static_cast<float>(min),                 \
                                         static_cast<float>(max), format,         \
                                         ImGuiSliderFlags_AlwaysClamp);           \
        showControlHint(ImGui::GetID("##hint_" #var), false);                     \
        config.var = temp / multiplier;                                           \
    } while (0)

#define DRAG_INT(var, label, tool_tip, format, def_val, step, min, max)           \
    do                                                                            \
    {                                                                             \
        ImGui::TableNextRow();                                                    \
        ImGui::TableNextColumn();                                                 \
        LabelWithTooltip(label, tool_tip);                                        \
        ImGui::TableNextColumn();                                                 \
        ImGui::SetNextItemWidth(-FLT_MIN);                                        \
        ImGui::MouseWheelDragWithReset("##" #var, &config.var,                    \
                                       static_cast<int>(def_val),                 \
                                       static_cast<float>(step) * 0.25f,          \
                                       min, max, format,                          \
                                       ImGuiSliderFlags_AlwaysClamp,              \
                                       static_cast<float>(step));                 \
        showControlHint(ImGui::GetID("##hint_" #var), true);                      \
    } while (0)

#define DRAG_DOUBLE(var, label, tool_tip, format, def_val, step, min, max)        \
    do                                                                            \
    {                                                                             \
        float temp = static_cast<float>(config.var);                              \
        ImGui::TableNextRow();                                                    \
        ImGui::TableNextColumn();                                                 \
        LabelWithTooltip(label, tool_tip);                                        \
        ImGui::TableNextColumn();                                                 \
        ImGui::SetNextItemWidth(-FLT_MIN);                                        \
        if (ImGui::MouseWheelDragWithReset("##" #var, &temp,                      \
                                           static_cast<float>(def_val),           \
                                           static_cast<float>(step) * 0.25f,      \
                                           static_cast<float>(min),               \
                                           static_cast<float>(max), format,       \
                                           ImGuiSliderFlags_AlwaysClamp,          \
                                           static_cast<float>(step)))             \
        {                                                                         \
            config.var = static_cast<double>(temp);                               \
        }                                                                         \
        showControlHint(ImGui::GetID("##hint_" #var), true);                      \
    } while (0)

#define INPUT_TEXT_WITH_RESET(var, label, tool_tip, def_str)                      \
    do                                                                            \
    {                                                                             \
        static char s_last_font[MAX_PATH] = "";                                   \
        ImGui::TableNextRow();                                                    \
        ImGui::TableNextColumn();                                                 \
        LabelWithTooltip(label, tool_tip);                                        \
        ImGui::TableNextColumn();                                                 \
        ImGui::PushID(label);                                                     \
        const float btnW = ImGui::GetFrameHeight();                               \
        const float browseW = btnW + 6.0f;                                        \
        const float fieldW = (std::max)(40.0f, ImGui::GetContentRegionAvail().x - browseW - btnW - 5.0f); \
        if (ImGui::ButtonLink(ICON_FA_FOLDER_OPEN "##browse", ImVec2(browseW, 0.0f))) \
        {                                                                         \
            mFontDialogOpen = true;                                               \
        }                                                                         \
        Tooltip("### Browse Overlay Fonts\nSelect a " CODE_CHIP(".ttf") " or " CODE_CHIP(".otf") " font file inside " CODE_CHIP("data/fonts/") "."); \
        ImGui::SameLine(0.0f, 2.0f);                                              \
        ImGui::SetNextItemWidth(fieldW);                                          \
        ImGui::InputText("##v", config.var, IM_ARRAYSIZE(config.var));            \
        ImGui::AttachItemCursor(ImGuiMouseCursor_TextInput);                      \
        Tooltip(tool_tip);                                                        \
        ImGui::SameLine(0.0f, 3.0f);                                              \
        const bool isMod = (strcmp(config.var, def_str) != 0 && config.var[0] != '\0'); \
        const bool canRestore = (!isMod && s_last_font[0] != '\0' && strcmp(s_last_font, def_str) != 0); \
        if (ImGui::ResetButton("##reset", isMod, btnW, false, nullptr, canRestore)) \
        {                                                                         \
            if (isMod)                                                            \
            {                                                                     \
                strlcpy(s_last_font, config.var, sizeof(s_last_font));            \
                strlcpy(config.var, def_str, sizeof(config.var));                 \
            }                                                                     \
            else if (canRestore)                                                  \
            {                                                                     \
                strlcpy(config.var, s_last_font, sizeof(config.var));             \
            }                                                                     \
        }                                                                         \
        if (isMod)                                                                \
            ImGui::TimedTooltip::Text("Click to revert to default (%s).", def_str); \
        else if (canRestore)                                                      \
            ImGui::TimedTooltip::Text("At default (%s). Click to restore previous (%s).", def_str, s_last_font); \
        else                                                                      \
            ImGui::TimedTooltip::Text("Already at default (%s).", def_str);       \
        ImGui::PopID();                                                           \
    } while (0)

    auto playVariedVolPreview = [&]() {
        if (config.use_tts || config.voice_volume <= 0.005)
            return;
        const msg_type_t landCallout = config.say_deep_landing ? DEEP_LAND_MSG : LONG_LAND_MSG;
        const msg_type_t kVolPool[] = {
            APCH_MSG,
            ON_RWY_MSG,
            SHORT_RWY_MSG,
            FLAPS_MSG,
            TOO_HIGH_MSG,
            TOO_FAST_MSG,
            UNSTABLE_MSG,
            ALT_SET_MSG,
            CAUTION_MSG,
            landCallout
        };
        const int count = static_cast<int>(IM_ARRAYSIZE(kVolPool));
        static uint32_t s_rng = 0x5A17C3E1u;
        s_rng ^= static_cast<uint32_t>(XPLMGetElapsedTime() * 1000.0f);
        s_rng = s_rng * 1664525u + 1013904223u;
        int pick = static_cast<int>((s_rng >> 8) % static_cast<uint32_t>(count));
        if (pick == mLastVolPreviewIdx && count > 1)
        {
            pick = (pick + 1 + static_cast<int>((s_rng >> 16) % static_cast<uint32_t>(count - 1))) % count;
        }
        mLastVolPreviewIdx = pick;
        snd_sys_preview_msg(kVolPool[pick], config.voice_volume, B_FALSE, config.voice_female);
    };

    // Fire debounced Audio volume preview once mouse-wheel ticks settle
    if (mVolPreviewAt > 0.0f && XPLMGetElapsedTime() >= mVolPreviewAt)
    {
        mVolPreviewAt = -1.0f;
        playVariedVolPreview();
    }

    static const char *const kTabNames[3] = {
        "Global settings", "Monitor settings", "Customize parameters"
    };
    auto drawTabNavButtons = [&](int curTab) {
        ImGui::PushFontRole(ImGui::ImFontRole::Small);
        const float btnH = ImGui::GetFrameHeight();
        const float btnW = btnH + std::round(12.0f * zoom);
        const float minY = ImGui::GetCursorPosY() + std::round(2.0f * zoom);
        const float pinnedY = ImGui::GetWindowHeight() - btnH - scaledWinPadY;
        if (pinnedY > minY)
        {
            ImGui::SetCursorPosY(pinnedY);
        }
        const float leftX = ImGui::GetCursorPosX();
        const float rightX = leftX + ImGui::GetContentRegionAvail().x - btnW;

        const bool hasPrev = (curTab > 0);
        ImGui::BeginDisabled(!hasPrev);
        if (ImGui::ButtonLink(ICON_FA_ARROW_LEFT "##tab_prev", ImVec2(btnW, btnH)))
        {
            mPendingTab = curTab - 1;
        }
        if (hasPrev)
        {
            ImGui::TimedTooltip::Markdown::Text("Previous tab: **%s**", kTabNames[curTab - 1]);
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (rightX > ImGui::GetCursorPosX())
        {
            ImGui::SetCursorPosX(rightX);
        }
        const bool hasNext = (curTab < 2);
        ImGui::BeginDisabled(!hasNext);
        if (ImGui::ButtonLink(ICON_FA_ARROW_RIGHT "##tab_next", ImVec2(btnW, btnH)))
        {
            mPendingTab = curTab + 1;
        }
        if (hasNext)
        {
            ImGui::TimedTooltip::Markdown::Text("Next tab: **%s**", kTabNames[curTab + 1]);
        }
        ImGui::EndDisabled();
        ImGui::PopFontRole();
    };

    const int requestedTab = mPendingTab;
    mPendingTab = -1;

    // Begin the tab bar
    if (ImGui::BeginTabBar("MyTabBar"))
    {

        // Tab 1: Two fixed vertical columns (top-to-bottom per column),
        // checkbox immediately before each label. Header row lives in its own
        // TableNextRow() so both columns align mathematically pixel-for-pixel.
        bool tab1 = ImGui::BeginTabItem("Global settings", nullptr,
                                        (requestedTab == 0) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None);
        ImGui::AttachItemCursor(ImGuiMouseCursor_Hand);
        Tooltip("**Global Settings**\n\nMaster power, distance units, voice options, visual alert routing, and OpenAL context settings.");
        if (tab1)
        {
            const float tabChildHeight =
                (std::max)(120.0f, ImGui::GetContentRegionAvail().y - footerHeight);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, scaledWinPadY));
            ImGui::BeginChild("FixedHeightArea1", ImVec2(0, tabChildHeight), true);
            ImGui::SetWindowFontScale(zoom);
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(10.0f, (std::max)(1.0f, std::floor(3.0f * zoom))));
            if (ImGui::BeginTable("##global_cols", 2,
                                  ImGuiTableFlags_SizingStretchSame |
                                      ImGuiTableFlags_BordersInnerV |
                                      ImGuiTableFlags_PadOuterX,
                                  ImVec2(ImGui::GetContentRegionAvail().x, 0)))
            {
                // Row 0: Aligned section headers with shared horizontal divider
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::PushFontRole(ImGui::ImFontRole::Bold);
                ImGui::TextUnformatted("General & Voice");
                ImGui::PopFontRole();
                ImGui::TableSetColumnIndex(1);
                ImGui::PushFontRole(ImGui::ImFontRole::Bold);
                ImGui::TextUnformatted("Visual Alerts & Startup");
                ImGui::PopFontRole();

                // Row 1: Subtle full-width rule aligned identically across both columns
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Separator();
                ImGui::TableSetColumnIndex(1);
                ImGui::Separator();

                // Row 2: Top-to-bottom checkboxes in each column
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                CHECK_BOX_INLINE(enabled, "Enabled", enabled_tooltip);
                CHECK_BOX_INLINE(use_imperial, "Call out distances in feet", use_imperial_tooltip);
                CHECK_BOX_INLINE(us_runway_numbers, "US runway numbers", us_runway_numbers_tooltip);
                CHECK_BOX_INLINE(speak_units, "Speak units", speak_units_tooltip);
                CHECK_BOX_INLINE(openal_shared, "Shared audio driver context", openal_shared_tooltip);

                // Grouped Speech section -- live preview honors current on-screen
                // TTS, voice gender, and volume without needing to Save first.
                // Use exact analytical height so the very first open renders at final size
                // with zero AutoResizeY 1-frame bounce.
                const float speechPadY = std::round(6.0f * zoom);
                const float speechBoxH = std::ceil(
                    speechPadY * 2.0f +
                    ImGui::GetTextLineHeight() * 2.0f +
                    ImGui::GetFrameHeight() * 3.0f +
                    scaledItemSpY * 6.0f +
                    std::round(2.0f * zoom) + 1.0f + 4.0f);
                ImGui::Dummy(ImVec2(0.0f, std::round(4.0f * zoom)));
                ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                                    ImVec2(std::round(8.0f * zoom), speechPadY));
                if (ImGui::BeginChild("##speech_box", ImVec2(-FLT_MIN, speechBoxH),
                                      ImGuiChildFlags_Borders,
                                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
                {
                    ImGui::SetWindowFontScale(zoom);
                    ImGui::PushFontRole(ImGui::ImFontRole::Bold);
                    ImGui::TextUnformatted("Speech");
                    ImGui::PopFontRole();
                    ImGui::Separator();

#if LIN
                    ImGui::BeginDisabled();
#endif /* LIN */
                    CHECK_BOX_INLINE(use_tts, "Use Text-To-Speech", use_tts_tooltip);
#if LIN
                    ImGui::EndDisabled();
#endif /* LIN */

                    // Voice gender: indented & strongly dimmed when TTS is active
                    // so dependency on recorded-voice mode is unmistakable.
                    {
                        const bool ttsActive = (config.use_tts != B_FALSE);
                        ImGui::Indent(std::round(12.0f * zoom));
                        ImGui::BeginDisabled(ttsActive);
                        if (ttsActive)
                        {
                            ImGui::PushStyleVar(ImGuiStyleVar_Alpha,
                                                ImGui::GetStyle().Alpha * 0.42f);
                        }
                        ImGui::AlignTextToFramePadding();
                        ImGui::TextUnformatted("Voice gender:");
                        if (!ttsActive)
                            ImGui::AttachItemCursor(ImGuiMouseCursor_Hand);
                        const bool lblHov = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
                        ImGui::SameLine(0.0f, std::round(8.0f * zoom));
                        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
                        bool isFemale = (config.voice_female != B_FALSE);
                        if (ImGui::ToggleButtons("##voice_gender", &isFemale, "Male", "Female"))
                            config.voice_female = isFemale ? B_TRUE : B_FALSE;
                        ImGui::PopStyleVar();
                        const bool ctlHov = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
                        bool tagHov = false;
                        if (ttsActive)
                        {
                            ImGui::SameLine(0.0f, std::round(6.0f * zoom));
                            ImGui::AlignTextToFramePadding();
                            ImGui::PushFontRole(ImGui::ImFontRole::Small);
                            ImGui::TextUnformatted("(OS TTS)");
                            ImGui::PopFontRole();
                            tagHov = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
                            ImGui::PopStyleVar();
                        }
                        ImGui::EndDisabled();
                        ImGui::Unindent(std::round(12.0f * zoom));

                        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(3.0f, 2.0f));
                        ImGui::TimedTooltip::TextMDProxy(
                            ImGui::GetID("##voice_gender_tip"), lblHov || ctlHov || tagHov, "%s",
                            ttsActive
                                ? "### Annunciation Voice Gender\n_Unavailable while_ ***Use Text-To-Speech*** _is enabled -- OS text-to-speech always uses your operating system's voice._"
                                : voice_female_tooltip);
                        ImGui::PopStyleVar();
                    }

                    // Long vs. deep landing callout: segmented ToggleButtons + live audio preview
                    {
                        ImGui::Dummy(ImVec2(0.0f, std::round(2.0f * zoom)));
                        ImGui::TextUnformatted("Long vs. deep landing callout:");
                        const bool lblHov = ImGui::IsItemHovered();

                        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
                        bool isDeep = (config.say_deep_landing != B_FALSE);
                        if (ImGui::ToggleButtons("##say_deep_landing", &isDeep,
                                                 "LONG LANDING", "DEEP LANDING"))
                        {
                            config.say_deep_landing = isDeep ? B_TRUE : B_FALSE;
                        }
                        const bool ctlHov = ImGui::IsItemHovered();
                        ImGui::PopStyleVar();
                        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(3.0f, 2.0f));
                        ImGui::TimedTooltip::TextMDProxy(
                            ImGui::GetID("##say_deep_landing_tip"), lblHov || ctlHov, "%s",
                            say_deep_landing_tooltip);
                        ImGui::PopStyleVar();

                        ImGui::SameLine(0.0f, std::round(6.0f * zoom));
                        const float spkH = ImGui::GetFrameHeight();
                        const float spkW = spkH + std::round(6.0f * zoom);
                        ImGui::PushFontRole(ImGui::ImFontRole::Small);
                        if (ImGui::ButtonLink(ICON_FA_VOLUME_UP "##preview_landing_callout",
                                              ImVec2(spkW, spkH)))
                        {
                            snd_sys_preview_msg(
                                config.say_deep_landing ? DEEP_LAND_MSG : LONG_LAND_MSG,
                                config.voice_volume,
                                config.use_tts,
                                config.voice_female);
                        }
                        ImGui::PopFontRole();
                        const char *phraseBadge = config.say_deep_landing
                            ? "<badge=#1a2a44 fg=#ffb347>DEEP LANDING</badge>"
                            : "<badge=#1a2a44 fg=#ffb347>LONG LANDING</badge>";
                        if (config.use_tts)
                        {
                            ImGui::TimedTooltip::Markdown::Text(
                                "### Live Audio Preview\nClick to hear %s using **OS Text-to-Speech**.",
                                phraseBadge);
                        }
                        else
                        {
                            const int volPct = static_cast<int>(std::round(config.voice_volume * 100.0));
                            ImGui::TimedTooltip::Markdown::Text(
                                "### Live Audio Preview\nClick to hear %s using the **%s** recorded voice at **%d%%** volume.%s",
                                phraseBadge,
                                config.voice_female ? "female" : "male",
                                volPct,
                                (volPct == 0) ? "\n\n<small>_Note: Audio volume is currently 0% on the Customize parameters tab._</small>" : "");
                        }
                    }
                }
                ImGui::EndChild();
                ImGui::PopStyleVar(2);

                ImGui::TableSetColumnIndex(1);
                CHECK_BOX_INLINE(nd_alerts_enabled, "Visual alerts", nd_alerts_enabled_tooltip);
                CHECK_BOX_INLINE(nd_alert_overlay_enabled, "Visual alert overlay", nd_alert_overlay_enabled_tooltip);
                CHECK_BOX_INLINE(nd_alert_overlay_force, "Always show visual alerts using overlay", nd_alert_overlay_force_tooltip);
                CHECK_BOX_INLINE(disable_ext_view, "Silence in external views", disable_ext_view_tooltip);
                CHECK_BOX_INLINE(override_replay, "Show in replay mode", override_replay_tooltip);
#ifndef XRAAS_IS_EMBEDDED
                CHECK_BOX_INLINE(allow_helos, "Start up in helicopters", allow_helos_tooltip);
                CHECK_BOX_INLINE(startup_notify, "Show startup notification", startup_notify_tooltip);
                CHECK_BOX_INLINE(auto_disable_notify, "Notify when X-RAAS auto-inhibits", auto_disable_notify_tooltip);
                CHECK_BOX_INLINE(override_electrical, "Override electrical check", override_electrical_tooltip);
#endif /* !XRAAS_IS_EMBEDDED */

                ImGui::EndTable();
            }
            ImGui::PopStyleVar();
            drawTabNavButtons(0);
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::EndTabItem();
        }

        // Tab 2: Three chronological flight-phase columns (9 Taxiway & Takeoff,
        // 9 Approach & Gates, 7 Altimeter & Landing = all 25 monitors) with
        // generous vertical headroom so no scrollbar appears at any zoom level.
        bool tab2 = ImGui::BeginTabItem("Monitor settings", nullptr,
                                        (requestedTab == 1) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None);
        ImGui::AttachItemCursor(ImGuiMouseCursor_Hand);
        Tooltip("**Monitor Settings**\n\nEnable or disable individual RAAS monitors, grouped left-to-right by phase of flight.");
        if (tab2)
        {
            static const int kTaxiTakeoffMons[] = {
                APCH_RWY_ON_GND_MON,
                ON_RWY_LINEUP_MON,
                ON_RWY_LINEUP_SHORT_MON,
                ON_RWY_FLAP_MON,
                ON_RWY_TKOFF_SHORT_MON,
                ON_RWY_HOLDING_MON,
                TWY_TKOFF_MON,
                LATE_ROTATION_MON,
                DIST_RMNG_RTO_MON
            };
            static const int kApproachGatesMons[] = {
                APCH_RWY_IN_AIR_MON,
                APCH_RWY_IN_AIR_SHORT_MON,
                APCH_TOO_HIGH_UPPER_MON,
                APCH_TOO_HIGH_LOWER_MON,
                APCH_TOO_FAST_UPPER_MON,
                APCH_TOO_FAST_LOWER_MON,
                APCH_FLAPS_UPPER_MON,
                APCH_FLAPS_LOWER_MON,
                APCH_UNSTABLE_MON
            };
            static const int kAltimeterLandingMons[] = {
                ALTM_QNE_MON,
                ALTM_QNH_MON,
                ALTM_QFE_MON,
                TWY_LAND_MON,
                LONG_LAND_MON,
                DIST_RMNG_LAND_MON,
                RWY_END_MON
            };

            const float tabChildHeight =
                (std::max)(120.0f, ImGui::GetContentRegionAvail().y - footerHeight);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, scaledWinPadY));
            ImGui::BeginChild("FixedHeightArea2", ImVec2(0, tabChildHeight), true);
            ImGui::SetWindowFontScale(zoom);
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, (std::max)(1.0f, std::floor(3.0f * zoom))));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                                ImVec2(baseStyle.ItemSpacing.x, (std::max)(2.0f, std::floor(4.0f * zoom))));
            if (ImGui::BeginTable("##monitor_cols", 3,
                                  ImGuiTableFlags_SizingStretchSame |
                                      ImGuiTableFlags_BordersInnerV |
                                      ImGuiTableFlags_PadOuterX,
                                  ImVec2(ImGui::GetContentRegionAvail().x, 0)))
            {
                // Row 0: Aligned section headers
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::PushFontRole(ImGui::ImFontRole::Bold);
                ImGui::TextUnformatted("Taxiway & Takeoff");
                ImGui::PopFontRole();
                ImGui::TableSetColumnIndex(1);
                ImGui::PushFontRole(ImGui::ImFontRole::Bold);
                ImGui::TextUnformatted("Approach & Gates");
                ImGui::PopFontRole();
                ImGui::TableSetColumnIndex(2);
                ImGui::PushFontRole(ImGui::ImFontRole::Bold);
                ImGui::TextUnformatted("Altimeter & Landing");
                ImGui::PopFontRole();

                // Row 1: Aligned horizontal rule
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Separator();
                ImGui::TableSetColumnIndex(1);
                ImGui::Separator();
                ImGui::TableSetColumnIndex(2);
                ImGui::Separator();

                // Row 2: Top-to-bottom checkboxes in each chronological phase column
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                for (int idx : kTaxiTakeoffMons)
                {
#if ACF_TYPE == FF_A320_ACF_TYPE
                    if (idx == ON_RWY_FLAP_MON)
                        ImGui::BeginDisabled();
#endif /* ACF_TYPE == FF_A320_ACF_TYPE */
                    CHECK_BOX_MONITOR_INLINE(idx);
#if ACF_TYPE == FF_A320_ACF_TYPE
                    if (idx == ON_RWY_FLAP_MON)
                        ImGui::EndDisabled();
#endif /* ACF_TYPE == FF_A320_ACF_TYPE */
                }

                ImGui::TableSetColumnIndex(1);
                for (int idx : kApproachGatesMons)
                {
                    CHECK_BOX_MONITOR_INLINE(idx);
                }

                ImGui::TableSetColumnIndex(2);
                for (int idx : kAltimeterLandingMons)
                {
                    CHECK_BOX_MONITOR_INLINE(idx);
                }

                ImGui::EndTable();
            }
            ImGui::PopStyleVar(2);
            drawTabNavButtons(1);
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::EndTabItem();
        }

        // Tab 3: Two fixed vertical columns (11 left, 11 right) using
        // MouseWheelSliderWithReset + MouseWheelDragWithReset +
        // MouseWheelComboWithReset (true factory defaults from xraas_cfg.c
        // with instant toggle-back undo and live mouse-wheel stepping!).
        bool tab3 = ImGui::BeginTabItem("Customize parameters", nullptr,
                                        (requestedTab == 2) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None);
        ImGui::AttachItemCursor(ImGuiMouseCursor_Hand);
        Tooltip("**Customize Parameters**\n\nFine-tune runway length thresholds, approach gates, flap limits, and visual overlay styling. Every control includes an inline reset/restore toggle back to its X-RAAS factory default.");
        if (tab3)
        {
            const float tabChildHeight =
                (std::max)(120.0f, ImGui::GetContentRegionAvail().y - footerHeight);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, scaledWinPadY));
            ImGui::BeginChild("FixedHeightArea3", ImVec2(0, tabChildHeight), true);
            ImGui::SetWindowFontScale(zoom);
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(12.0f, (std::max)(1.0f, std::floor(2.5f * zoom))));
            if (ImGui::BeginTable("##params_cols", 2,
                                  ImGuiTableFlags_SizingStretchSame |
                                      ImGuiTableFlags_BordersInnerV |
                                      ImGuiTableFlags_PadOuterX,
                                  ImVec2(ImGui::GetContentRegionAvail().x, 0)))
            {
                const float subCellPadY = (std::max)(1.0f, std::floor(2.0f * zoom));
                const float centerInset = std::round(18.0f * zoom);
#if ACF_TYPE == FF_A320_ACF_TYPE
                const int defTakeoffDist = 1500;
                const int defLandingDist = 1100;
#else
                const int defTakeoffDist = 1000;
                const int defLandingDist = 800;
#endif
                ImGui::TableNextRow();

                // Left column: Audio, Aircraft & Runway Thresholds
                ImGui::TableSetColumnIndex(0);
                {
                    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(6.0f, subCellPadY));
                    const float colW = (std::max)(180.0f, ImGui::GetContentRegionAvail().x - centerInset);
                    if (ImGui::BeginTable("##params_left", 2, ImGuiTableFlags_SizingStretchProp,
                                          ImVec2(colW, 0)))
                    {
                        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthStretch, 0.40f);
                        ImGui::TableSetupColumn("Ctrl", ImGuiTableColumnFlags_WidthStretch, 0.60f);

                        {
                            float volPct = static_cast<float>(config.voice_volume * 100.0);
                            ImGui::TableNextRow();
                            ImGui::TableNextColumn();
                            LabelWithTooltip("Audio volume", voice_volume_tooltip);
                            ImGui::TableNextColumn();
                            ImGui::SetNextItemWidth(-FLT_MIN);
                            const bool volChanged = ImGui::MouseWheelSliderWithReset(
                                "##voice_volume", &volPct, 100.0f, 0.0f, 100.0f,
                                "%.0f %%", ImGuiSliderFlags_AlwaysClamp);
                            showControlHint(ImGui::GetID("##hint_voice_volume"), false);
                            config.voice_volume = volPct / 100.0;
                            if (ImGui::IsItemDeactivatedAfterEdit())
                            {
                                mVolPreviewAt = -1.0f;
                                playVariedVolPreview();
                            }
                            else if (volChanged && !ImGui::IsItemActive())
                            {
                                // Mouse-wheel or Reset click: debounce briefly so fast wheel
                                // notches settle into one crisp RAAS sample.
                                mVolPreviewAt = XPLMGetElapsedTime() + 0.22f;
                            }
                        }
#if ACF_TYPE == NO_ACF_TYPE
                        DRAG_INT(min_engines, "Min. engines", min_engines_tooltip, "%d",
                                 2, 1, 1, 10);
                        DRAG_INT(min_mtow, "Min. MTOW", min_mtow_tooltip, "%d kg",
                                 5700, 1000, 0, 200000);
#endif /* ACF_TYPE == NO_ACF_TYPE */
                        DRAG_INT(min_takeoff_dist, "Min. takeoff dist.",
                                 min_takeoff_dist_tooltip, "%d m", defTakeoffDist, 100, 0, 10000);
                        DRAG_INT(min_landing_dist, "Min. landing dist.",
                                 min_landing_dist_tooltip, "%d m", defLandingDist, 100, 0, 10000);
                        DRAG_INT(min_rotation_dist, "Min. rotation dist.",
                                 min_rotation_dist_tooltip, "%d m", 400, 100, 0, 10000);
                        DRAG_DOUBLE(min_rotation_angle, "Min. rotation angle",
                                    min_rotation_angle_tooltip, "%.1f deg", 3.0f, 0.1f, 0.0f, 10.0f);
                        DRAG_INT(stop_dist_cutoff, "Runway cutoff len.",
                                 stop_dist_cutoff_tooltip, "%d m", 1600, 100, 0, 10000);
                        DRAG_INT(on_rwy_warn_initial, "Hold warn (initial)",
                                 on_rwy_warn_initial_tooltip, "%d sec", 60, 1, 0, 1000);
                        DRAG_INT(on_rwy_warn_repeat, "Hold warn (repeat)",
                                 on_rwy_warn_repeat_tooltip, "%d sec", 120, 1, 0, 1000);
                        DRAG_INT(on_rwy_warn_max_n, "Hold warn maximum",
                                 on_rwy_warn_max_n_tooltip, "%d", 3, 1, 0, 100);

                        ImGui::EndTable();
                    }
                    ImGui::PopStyleVar();
                }

                // Right column: Approach Gates, Flaps & Visual Overlay
                ImGui::TableSetColumnIndex(1);
                {
                    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(6.0f, subCellPadY));
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + centerInset);
                    const float colW = (std::max)(180.0f, ImGui::GetContentRegionAvail().x);
                    if (ImGui::BeginTable("##params_right", 2, ImGuiTableFlags_SizingStretchProp,
                                          ImVec2(colW, 0)))
                    {
                        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthStretch, 0.41f);
                        ImGui::TableSetupColumn("Ctrl", ImGuiTableColumnFlags_WidthStretch, 0.59f);

                        SLIDER_FLOAT(gpa_limit_mult, "GPA limit multiplier", gpa_limit_mult_tooltip,
                                     "%.1f", 2.0f, 0, 10, 1);
                        SLIDER_FLOAT(gpa_limit_max, "GPA limit maximum", gpa_limit_max_tooltip,
                                     "%.1f deg", 8.0f, 0, 10, 1);
                        DRAG_INT(long_land_lim_abs, "Long land abs. limit",
                                 long_land_lim_abs_tooltip, "%d m", 610, 10, 0, 10000);
                        SLIDER_FLOAT(long_land_lim_fract, "Long land fraction",
                                     long_land_lim_fract_tooltip, "%.2f", 0.25f, 0, 1, 1);
#if ACF_TYPE == NO_ACF_TYPE
                        SLIDER_FLOAT(min_landing_flap, "Min. landing flaps",
                                     min_landing_flap_tooltip, "%.2f", 0.50f, 0, 1, 1);
                        SLIDER_FLOAT(min_takeoff_flap, "Min. takeoff flaps",
                                     min_takeoff_flap_tooltip, "%.2f", 0.10f, 0, 1, 1);
                        SLIDER_FLOAT(max_takeoff_flap, "Max. takeoff flaps",
                                     max_takeoff_flap_tooltip, "%.2f", 0.75f, 0, 1, 1);
#endif /* ACF_TYPE == NO_ACF_TYPE */
                        DRAG_INT(nd_alert_timeout, "Visual alert timeout",
                                 nd_alert_timeout_tooltip, "%d sec", 7, 1, 0, 1000);
                        {
                            static const char *kFilterItems[] = {"ALL", "NON-R", "CAUT"};
                            static const char *kFilterTips[] = {
                                "Show all visual alerts (routine, non-routine, and caution).",
                                "Show non-routine and caution visual alerts only.",
                                "Show caution visual alerts only."
                            };
                            ImGui::TableNextRow();
                            ImGui::TableNextColumn();
                            LabelWithTooltip("Visual alert filter", nd_alert_filter_tooltip);
                            ImGui::TableNextColumn();
                            ImGui::SetNextItemWidth(-FLT_MIN);
                            ImGui::MouseWheelComboWithReset("##nd_alert_filter",
                                                            &config.nd_alert_filter,
                                                            ND_ALERT_ROUTINE,
                                                            kFilterItems,
                                                            IM_ARRAYSIZE(kFilterItems),
                                                            -1, false, nullptr, kFilterTips);
                            {
                                const ImVec2 rMin = ImGui::GetItemRectMin();
                                const ImVec2 rMax = ImGui::GetItemRectMax();
                                const float resetZoneW = ImGui::GetFrameHeight() * 1.25f;
                                const bool popupOpen = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
                                const bool overClosedCombo =
                                    !popupOpen && (rMax.x - resetZoneW > rMin.x) &&
                                    ImGui::IsMouseHoveringRect(rMin, ImVec2(rMax.x - resetZoneW, rMax.y)) &&
                                    ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
                                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(3.0f, 2.0f));
                                ImGui::TimedTooltip::TextMDProxy(ImGui::GetID("##nd_alert_filter_closed_tip"),
                                                                 overClosedCombo, "%s", nd_alert_filter_tooltip);
                                ImGui::PopStyleVar();
                            }
                        }
                        INPUT_TEXT_WITH_RESET(nd_alert_overlay_font, "Overlay font file",
                                              nd_alert_overlay_font_tooltip, default_font_label);
                        DRAG_INT(nd_alert_overlay_font_size, "Overlay font size",
                                 nd_alert_overlay_font_size_tooltip, "%d px",
                                 ND_alert_overlay_default_font_size, 1, 8, 100);

                        ImGui::EndTable();
                    }
                    ImGui::PopStyleVar();
                }

                ImGui::EndTable();
            }
            ImGui::PopStyleVar();
            drawTabNavButtons(2);
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::EndTabItem();
        }

        // End the tab bar
        ImGui::EndTabBar();
    }
    ImGui::Spacing();
    const float footerW = ImGui::GetContentRegionAvail().x;
    const float saveBtnW = (std::min)(182.0f * zoom, footerW * 0.30f);
    const float resetBtnW = (std::min)(136.0f * zoom, footerW * 0.24f);
    const float infoBtnW = ImGui::GetFrameHeight() + std::round(4.0f * zoom);
    const float infoGap = std::round(3.0f * zoom);
    const float resetGroupW = resetBtnW + infoGap + infoBtnW;

    if (ImGui::BeginTable("##footer", 3, ImGuiTableFlags_SizingStretchSame,
                          ImVec2(footerW, 0)))
    {
        auto drawCenteredButton = [&](const char *label, float w, const char *tip) -> bool {
            const float avail = ImGui::GetContentRegionAvail().x;
            if (avail > w)
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - w) * 0.5f);
            return ImGui::Markdown::Button(label, ImVec2(w, 0), tip ? tip : "");
        };
        auto drawScopedButton = [&](const char *label, float w, const char *tip,
                                    const ImVec4 &colBtn, const ImVec4 &colHov,
                                    const ImVec4 &colAct, const ImVec4 &colTxt) -> bool {
            ImGui::PushStyleColor(ImGuiCol_Button, colBtn);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, colHov);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, colAct);
            ImGui::PushStyleColor(ImGuiCol_Text, colTxt);
            const bool clicked = drawCenteredButton(label, w, tip);
            ImGui::PopStyleColor(4);
            return clicked;
        };
        auto drawResetWithPreview = [&](const char *resetLabel, const char *resetTip,
                                        bool locked, const char *lockedTipId,
                                        const char *lockedTip, bool useColors,
                                        const ImVec4 &colBtn, const ImVec4 &colHov,
                                        const ImVec4 &colAct, const ImVec4 &colTxt,
                                        conf_target_t target, const char *previewId,
                                        const char *previewTip) -> bool {
            const float avail = ImGui::GetContentRegionAvail().x;
            if (avail > resetGroupW)
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - resetGroupW) * 0.5f);

            ImGui::BeginDisabled(locked);
            if (useColors)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, colBtn);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, colHov);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, colAct);
                ImGui::PushStyleColor(ImGuiCol_Text, colTxt);
            }
            const bool resetClicked = ImGui::Markdown::Button(
                resetLabel, ImVec2(resetBtnW, 0.0f), locked ? "" : (resetTip ? resetTip : ""));
            if (useColors)
            {
                ImGui::PopStyleColor(4);
            }
            const bool disHov = locked && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
            ImGui::EndDisabled();
            if (locked && lockedTipId && lockedTip)
            {
                ImGui::TimedTooltip::TextMDProxy(ImGui::GetID(lockedTipId), disHov, "%s", lockedTip);
            }

            ImGui::SameLine(0.0f, infoGap);
            const bool isOpenForThis = (mResetPreviewOpen && mResetPreviewTarget == target);
            if (isOpenForThis)
            {
                const ImVec4 actBg = useColors ? colBtn : ImVec4(0.28f, 0.44f, 0.64f, 1.0f);
                const ImVec4 actHov = useColors ? colHov : ImVec4(0.34f, 0.52f, 0.74f, 1.0f);
                ImGui::PushStyleColor(ImGuiCol_Button, actBg);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, actHov);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            }
            if (ImGui::ButtonLink(previewId, ImVec2(infoBtnW, 0.0f)))
            {
                if (isOpenForThis)
                {
                    mResetPreviewOpen = false;
                }
                else
                {
                    mCfgHelpOpen = false;
                    RefreshResetPreview(target);
                    mResetPreviewOpen = true;
                }
            }
            if (isOpenForThis)
            {
                ImGui::PopStyleColor(3);
            }
            const int scopeIdx = static_cast<int>(target);
            if (scopeIdx >= 0 && scopeIdx < 3)
            {
                mResetPreviewAnchorMin[scopeIdx] = ImGui::GetItemRectMin();
                mResetPreviewAnchorMax[scopeIdx] = ImGui::GetItemRectMax();
            }
            if (!isOpenForThis && previewTip && previewTip[0] != '\0')
            {
                Tooltip(previewTip);
            }
            return resetClicked;
        };

        const ImVec4 kAirlineBtn(0.118f, 0.373f, 0.600f, 1.0f);
        const ImVec4 kAirlineHov(0.157f, 0.455f, 0.725f, 1.0f);
        const ImVec4 kAirlineAct(0.094f, 0.306f, 0.490f, 1.0f);
        const ImVec4 kAircraftBtn(0.180f, 0.490f, 0.196f, 1.0f);
        const ImVec4 kAircraftHov(0.224f, 0.580f, 0.243f, 1.0f);
        const ImVec4 kAircraftAct(0.141f, 0.388f, 0.153f, 1.0f);
        const ImVec4 kWhiteTxt(1.0f, 1.0f, 1.0f, 1.0f);
        const ImVec4 kInfoBtn(0.460f, 0.360f, 0.160f, 1.0f);
        const ImVec4 kInfoHov(0.550f, 0.435f, 0.200f, 1.0f);
        const ImVec4 kInfoAct(0.380f, 0.295f, 0.125f, 1.0f);
        const ImVec4 kInfoTxt(0.960f, 0.940f, 0.880f, 1.0f);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (drawScopedButton(
                (config.cfg_type == CONFIG_TARGET_LIVERY)
                    ? ICON_FA_SAVE " Save Airline <pill=#0f2c47 fg=#7ef59b>ACTIVE</pill>###save_airline"
                    : ICON_FA_SAVE " Save Airline###save_airline",
                saveBtnW, save_liv_tooltip, kAirlineBtn, kAirlineHov, kAirlineAct, kWhiteTxt))
        {
            save_config(&config, CONFIG_TARGET_LIVERY);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }
        ImGui::TableNextColumn();
        {
            static int s_toast_demo_idx = 0;
            const char *test_label = ICON_FA_BELL " Test Alert Toast###test_toast";
            const ImVec2 avail = ImGui::GetContentRegionAvail();
            const float tBtnW = ImGui::CalcTextSize(ICON_FA_BELL " Test Alert Toast").x +
                                ImGui::GetStyle().FramePadding.x * 2.0f + 8.0f;
            if (avail.x > tBtnW)
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail.x - tBtnW) * 0.5f);
            if (ImGui::Markdown::Button(
                    test_label, ImVec2(tBtnW, 0),
                    "### Preview Alert Toast\nCycles through sample **Info**, **Caution**, **Warning**, and **Status** toast notifications rendered via native Panel Graphics."))
            {
                switch (s_toast_demo_idx % 4)
                {
                case 0:
                    toast_overlay_post(
                        "X-RAAS Runway Advisory",
                        "<badge=#1e5f99>ADVISORY</badge> Approaching **`RWY 28R`** -- verify clearance before crossing hold-short line.",
                        XRAAS_TOAST_INFO, 2, 6.0f, B_TRUE,
                        "Hover to pause  --  <icon close /> Dismiss  --  Drag anywhere to move",
                        "xraas_test_advisory", B_FALSE);
                    break;
                case 1:
                    toast_overlay_post(
                        "ON RUNWAY 28R",
                        "<badge=#b86e00>CAUTION</badge> Extended holding on active **`RWY 28R`** -- *1,850 m* remaining.",
                        XRAAS_TOAST_WARNING, 5, 7.0f, B_TRUE,
                        "Hover to pause  --  <icon close /> Dismiss  --  Drag anywhere to move",
                        "xraas_test_caution", B_FALSE);
                    break;
                case 2:
                    toast_overlay_post(
                        "SHORT RUNWAY 28R",
                        "<badge=#c62828>WARNING</badge> **`750 M REMAINING`** -- below minimum takeoff length (`1,000 m`).",
                        XRAAS_TOAST_ERROR, 10, 8.0f, B_TRUE,
                        "Hover to pause  --  <icon close /> Dismiss  --  Drag anywhere to move",
                        "xraas_test_warning", B_FALSE);
                    break;
                default:
                    toast_overlay_post(
                        "X-RAAS " XRAAS2_VERSION,
                        "<pill=#2e7d32>ACTIVE</pill> Annunciations ready using **feet** (`US` runway numbering).",
                        XRAAS_TOAST_SUCCESS, 2, 5.0f, B_TRUE,
                        "Click to open Configuration  --  <icon close /> Dismiss  --  Drag anywhere to move",
                        "xraas_test_status", B_TRUE);
                    break;
                }
                s_toast_demo_idx++;
            }
        }
        ImGui::TableNextColumn();
        if (drawResetWithPreview(
                ICON_FA_UNDO " Reset Airline###reset_airline", reset_liv_tooltip,
                false, nullptr, nullptr, true,
                kAirlineBtn, kAirlineHov, kAirlineAct, kWhiteTxt,
                CONFIG_TARGET_LIVERY, ICON_FA_INFO_CIRCLE "##preview_reset_airline",
                "### Preview Reset Airline\nClick to inspect the **Airline** config file and see exactly which settings would change if you click **Reset Airline**."))
        {
            reset_config(CONFIG_TARGET_LIVERY);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }

#ifdef XRAAS_IS_EMBEDDED
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::BeginDisabled(config.cfg_type != CONFIG_TARGET_GLOBAL);
        if (drawScopedButton(
                (config.cfg_type == CONFIG_TARGET_GLOBAL)
                    ? ICON_FA_SAVE " Save Config <pill=#143d16 fg=#9effb0>ACTIVE</pill>###save_cfg"
                    : ICON_FA_SAVE " Save Config###save_cfg",
                saveBtnW, save_acf_tooltip, kAircraftBtn, kAircraftHov, kAircraftAct, kWhiteTxt))
        {
            save_config(&config, CONFIG_TARGET_GLOBAL);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }
        ImGui::EndDisabled();
        ImGui::TableNextColumn();
        CenterText(" ");
        ImGui::TableNextColumn();
        if (drawResetWithPreview(
                ICON_FA_UNDO " Reset Config###reset_cfg", reset_acf_tooltip,
                config.cfg_type != CONFIG_TARGET_GLOBAL, nullptr, nullptr, true,
                kAircraftBtn, kAircraftHov, kAircraftAct, kWhiteTxt,
                CONFIG_TARGET_GLOBAL, ICON_FA_INFO_CIRCLE "##preview_reset_cfg",
                "### Preview Reset Config\nClick to inspect the saved config and see exactly which settings would revert on reset."))
        {
            reset_config(CONFIG_TARGET_GLOBAL);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }
#else  /* !XRAAS_IS_EMBEDDED */
        const bool acfLocked = (config.cfg_type == CONFIG_TARGET_LIVERY);
        const bool globLocked = (config.cfg_type != CONFIG_TARGET_GLOBAL);
        const char *acfLockedTip =
            "### Aircraft Scope Locked\n"
            "An <badge=#1e5f99>AIRLINE</badge> (livery) configuration is currently active and overrides aircraft-level settings.\n\n"
            "Click **Reset Airline** first to edit or reset the Aircraft configuration.";
        const char *globLockedTip =
            (config.cfg_type == CONFIG_TARGET_LIVERY)
                ? "### Global Scope Locked\n"
                  "An <badge=#1e5f99>AIRLINE</badge> (livery) configuration is currently active and overrides Global settings.\n\n"
                  "Reset higher-priority overrides (**Reset Airline** / **Reset Aircraft**) first to edit or reset the Global configuration."
                : "### Global Scope Locked\n"
                  "An <badge=#2e7d32>AIRCRAFT</badge> configuration is currently active for this plane and overrides Global settings.\n\n"
                  "Click **Reset Aircraft** first to fall back to and edit the Global configuration.";

        bool curAcfIsUi = false;
        const std::string curAcfUiName = GetCurrentAircraftName(&curAcfIsUi);
        const std::string curAcfBadge = FormatAircraftBadgeMd(curAcfUiName, curAcfIsUi);
        const std::string dynSaveAcfTip = !curAcfBadge.empty()
            ? ("<badge=#2e7d32>AIRCRAFT</badge> Save the current settings for " +
               curAcfBadge + " only." MAN_REF("5"))
            : std::string(save_acf_tooltip);
        const std::string dynResetAcfTip = !curAcfBadge.empty()
            ? ("<badge=#2e7d32>RESET AIRCRAFT</badge> Remove the configuration for " +
               curAcfBadge + ". Falls back to the global configuration if present, or plugin defaults." MAN_REF("5"))
            : std::string(reset_acf_tooltip);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::BeginDisabled(acfLocked);
        if (drawScopedButton(
                (config.cfg_type == CONFIG_TARGET_AIRCRAFT)
                    ? ICON_FA_SAVE " Save Aircraft <pill=#143d16 fg=#9effb0>ACTIVE</pill>###save_aircraft"
                    : ICON_FA_SAVE " Save Aircraft###save_aircraft",
                saveBtnW, acfLocked ? nullptr : dynSaveAcfTip.c_str(), kAircraftBtn, kAircraftHov, kAircraftAct, kWhiteTxt))
        {
            save_config(&config, CONFIG_TARGET_AIRCRAFT);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }
        const bool saveAcfDisHov = acfLocked && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
        ImGui::EndDisabled();
        ImGui::TimedTooltip::TextMDProxy(ImGui::GetID("##save_acf_locked_tip"), saveAcfDisHov, "%s", acfLockedTip);

        ImGui::TableNextColumn();
        {
            const char *helpLabel = ICON_FA_QUESTION_CIRCLE " Configuration Scopes###cfg_scopes_help";
            const float hBtnW = ImGui::CalcTextSize(ICON_FA_QUESTION_CIRCLE " Configuration Scopes").x +
                                ImGui::GetStyle().FramePadding.x * 2.0f + 8.0f;
            if (drawScopedButton(
                    helpLabel, hBtnW,
                    "Click to open an interactive **Configuration Scopes** reference card (Chapter 5).",
                    kInfoBtn, kInfoHov, kInfoAct, kInfoTxt))
            {
                mCfgHelpOpen = !mCfgHelpOpen;
                if (mCfgHelpOpen)
                    mResetPreviewOpen = false;
            }
            mCfgHelpAnchorMin = ImGui::GetItemRectMin();
            mCfgHelpAnchorMax = ImGui::GetItemRectMax();
        }
        ImGui::TableNextColumn();
        if (drawResetWithPreview(
                ICON_FA_UNDO " Reset Aircraft###reset_aircraft", dynResetAcfTip.c_str(),
                acfLocked, "##reset_acf_locked_tip", acfLockedTip, true,
                kAircraftBtn, kAircraftHov, kAircraftAct, kWhiteTxt,
                CONFIG_TARGET_AIRCRAFT, ICON_FA_INFO_CIRCLE "##preview_reset_aircraft",
                "### Preview Reset Aircraft\nClick to inspect the **Aircraft** config file and see exactly which settings would change if you click **Reset Aircraft**."))
        {
            reset_config(CONFIG_TARGET_AIRCRAFT);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::BeginDisabled(globLocked);
        if (drawCenteredButton(
                (config.cfg_type == CONFIG_TARGET_GLOBAL)
                    ? ICON_FA_SAVE " Save Global <pill=#2e7d32>ACTIVE</pill>###save_global"
                    : ICON_FA_SAVE " Save Global###save_global",
                saveBtnW, globLocked ? nullptr : save_glob_tooltip))
        {
            save_config(&config, CONFIG_TARGET_GLOBAL);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }
        const bool saveGlobDisHov = globLocked && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
        ImGui::EndDisabled();
        ImGui::TimedTooltip::TextMDProxy(ImGui::GetID("##save_glob_locked_tip"), saveGlobDisHov, "%s", globLockedTip);

        ImGui::TableNextColumn();
        {
            const ImVec4 kManualBtn(0.095f, 0.285f, 0.485f, 1.0f);
            const ImVec4 kManualHov(0.130f, 0.365f, 0.600f, 1.0f);
            const ImVec4 kManualAct(0.075f, 0.230f, 0.395f, 1.0f);
            const char *manualLabel = ICON_FA_BOOK_OPEN " User Manual###open_user_manual_btn";
            const float mBtnW = ImGui::CalcTextSize(ICON_FA_BOOK_OPEN " User Manual").x +
                                ImGui::GetStyle().FramePadding.x * 2.0f + 12.0f;
            if (drawScopedButton(
                    manualLabel, mBtnW,
                    "Open or close the searchable in-sim **X-RAAS 2.8 User Manual** (also available under **Plugins > X-RAAS > View Documentation**).",
                    kManualBtn, kManualHov, kManualAct, kWhiteTxt))
            {
                DeferAction([]() { manual_window_toggle_user_manual(); });
            }
        }
        ImGui::TableNextColumn();
        if (drawResetWithPreview(
                ICON_FA_UNDO " Reset Global###reset_global", reset_glob_tooltip,
                globLocked, "##reset_glob_locked_tip", globLockedTip, false,
                ImVec4(0, 0, 0, 0), ImVec4(0, 0, 0, 0), ImVec4(0, 0, 0, 0), ImVec4(0, 0, 0, 0),
                CONFIG_TARGET_GLOBAL, ICON_FA_INFO_CIRCLE "##preview_reset_global",
                "### Preview Reset Global\nClick to inspect the **Global** config file and see exactly which settings would revert to **Factory Defaults** if you click **Reset Global**."))
        {
            reset_config(CONFIG_TARGET_GLOBAL);
            LoadConfig();
            if (mResetPreviewOpen)
                RefreshResetPreview(mResetPreviewTarget);
        }
#endif /* !XRAAS_IS_EMBEDDED */

        ImGui::EndTable();
    }

    // Use distinct per-scope InfoBox IDs and always notify inactive IDs with false
    // so switching directly from one (i) button to another cleanly resets rt.was_open
    // on the old card and gives the new card a clean invisible offscreen pre-measure.
    static const char *const kResetPreviewIds[3] = {
        "##xraas_reset_preview_airline",
        "##xraas_reset_preview_aircraft",
        "##xraas_reset_preview_global"
    };
    const int activePreviewIdx =
        mResetPreviewOpen ? static_cast<int>(mResetPreviewTarget) : -1;
    for (int idx = 0; idx < 3; idx++)
    {
        if (idx != activePreviewIdx)
        {
            bool closed = false;
            ImGui::BeginInfoBox(kResetPreviewIds[idx], &closed,
                                mResetPreviewAnchorMin[idx], mResetPreviewAnchorMax[idx]);
        }
    }
    if (mResetPreviewOpen && activePreviewIdx >= 0 && activePreviewIdx < 3)
    {
        const ImVec4 &txtCol = ImGui::GetStyle().Colors[ImGuiCol_Text];
        const bool isLight = (0.2126f * txtCol.x + 0.7152f * txtCol.y + 0.0722f * txtCol.z) < 0.45f;
        ImGui::InfoBoxConfig ib = ImGui::InfoBoxConfig::FromPreset(
            isLight ? ImGui::InfoCardPreset::InfoNote : ImGui::InfoCardPreset::IdeInspector);
        ib.interactive = true;
        ib.header.badge_text = mResetPreviewBadge;
        ib.header.title = ICON_FA_INFO_CIRCLE " Reset Preview";
        ib.header.right_status_badge = mResetPreviewStatus;
        ib.header.right_status_bg = mResetPreviewStatusBg;
        ib.header.right_status_fg = mResetPreviewStatusFg;
        ib.default_wrap_width = 480.0f;
        ib.min_wrap_width = 360.0f;
        ib.max_wrap_width = 560.0f;

        if (ImGui::BeginInfoBox(kResetPreviewIds[activePreviewIdx], &mResetPreviewOpen,
                                mResetPreviewAnchorMin[activePreviewIdx],
                                mResetPreviewAnchorMax[activePreviewIdx], ib))
        {
            ImGui::MarkdownConfig mdCfg;
            if (const ImGui::MarkdownConfig *defMd = ImGui::GetDefaultMarkdownConfig())
            {
                mdCfg = *defMd;
            }
            mdCfg.wrapWidth = 0.0f;
            mdCfg.showCodeCopyButton = false;
            ImGui::Markdown::TextWrapped(mResetPreviewIntroMd.c_str(), &mdCfg);

            if (!mResetPreviewDiffs.empty())
            {
                ImGui::Spacing();
                const float tableW = std::round(456.0f * zoom);
                const bool useScrollChild = (mResetPreviewDiffs.size() > 8);
                const float maxChildH = std::round(240.0f * zoom);
                bool tableVisible = true;
                if (useScrollChild)
                {
                    tableVisible = ImGui::BeginChild(
                        "##xraas_reset_diff_scroll", ImVec2(tableW, maxChildH),
                        ImGuiChildFlags_Borders, ImGuiWindowFlags_None);
                }
                if (tableVisible)
                {
                    const ImGuiTableFlags tFlags =
                        ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                        ImGuiTableFlags_SizingStretchProp |
                        (useScrollChild ? ImGuiTableFlags_ScrollY : ImGuiTableFlags_None);
                    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,
                                        ImVec2(std::round(6.0f * zoom), std::round(3.0f * zoom)));
                    if (ImGui::BeginTable("##xraas_reset_diff_tbl", 3, tFlags,
                                          ImVec2(useScrollChild ? 0.0f : tableW, 0.0f)))
                    {
                        ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthStretch, 0.50f);
                        ImGui::TableSetupColumn(
                            mResetPreviewColHeader.empty() ? "Current" : mResetPreviewColHeader.c_str(),
                            ImGuiTableColumnFlags_WidthStretch, 0.25f);
                        ImGui::TableSetupColumn("After Reset", ImGuiTableColumnFlags_WidthStretch, 0.25f);
                        ImGui::TableHeadersRow();

                        const ImVec4 afterCol = isLight
                                                    ? ImVec4(0.10f, 0.44f, 0.22f, 1.0f)
                                                    : ImVec4(0.54f, 0.90f, 0.64f, 1.0f);
                        for (const auto &row : mResetPreviewDiffs)
                        {
                            ImGui::TableNextRow();
                            ImGui::TableNextColumn();
                            ImGui::TextUnformatted(row.setting.c_str());
                            ImGui::TableNextColumn();
                            ImGui::TextUnformatted(row.currentVal.c_str());
                            ImGui::TableNextColumn();
                            ImGui::PushStyleColor(ImGuiCol_Text, afterCol);
                            ImGui::TextUnformatted(row.afterVal.c_str());
                            ImGui::PopStyleColor();
                        }
                        ImGui::EndTable();
                    }
                    ImGui::PopStyleVar();
                }
                if (useScrollChild)
                {
                    ImGui::EndChild();
                }
            }

            if (!mResetPreviewFooterNote.empty())
            {
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::TextWrapped("%s", mResetPreviewFooterNote.c_str());
                ImGui::PopStyleColor();
            }

            ImGui::EndInfoBox();
        }
    }

    if (!mCfgHelpOpen)
    {
        bool closed = false;
        ImGui::BeginInfoBox("##xraas_cfg_scopes_infobox", &closed,
                            mCfgHelpAnchorMin, mCfgHelpAnchorMax);
    }
    else
    {
        ImGui::InfoBoxConfig ib;
        ib.header.title = ICON_FA_INFO_CIRCLE " Configuration Hierarchy";
        ib.header.badge_text = "Ch. 5";
        if (config.cfg_type == CONFIG_TARGET_LIVERY)
        {
            ib.header.right_status_badge = "ACTIVE: AIRLINE";
            ib.header.right_status_bg = ImVec4(0.14f, 0.32f, 0.49f, 1.0f);
            ib.header.right_status_fg = ImVec4(0.86f, 0.95f, 1.00f, 1.0f);
        }
        else if (config.cfg_type == CONFIG_TARGET_AIRCRAFT)
        {
            ib.header.right_status_badge = "ACTIVE: AIRCRAFT";
            ib.header.right_status_bg = ImVec4(0.18f, 0.39f, 0.22f, 1.0f);
            ib.header.right_status_fg = ImVec4(0.86f, 0.99f, 0.89f, 1.0f);
        }
        else
        {
            ib.header.right_status_badge = "ACTIVE: GLOBAL";
        }
        ib.default_wrap_width = 410.0f;
        if (ImGui::BeginInfoBox("##xraas_cfg_scopes_infobox", &mCfgHelpOpen,
                                mCfgHelpAnchorMin, mCfgHelpAnchorMax, ib))
        {
            bool acfScopeIsUi = false;
            const std::string acfScopeName = GetCurrentAircraftName(&acfScopeIsUi);
            const std::string acfScopeBadge = FormatAircraftBadgeMd(acfScopeName, acfScopeIsUi);
            const std::string acfRowDesc = !acfScopeBadge.empty()
                ? ("Applies to all liveries of " + acfScopeBadge + ".")
                : std::string("Applies to all liveries of the loaded aircraft.");
            const std::string scopesMd =
                "X-RAAS loads configuration files from **most specific to least specific** "
                "(only the currently active scope and more-specific overrides can be saved):\n\n"
                "<!-- table: borderless noheader cols=\"86,304\" -->\n"
                "| Scope | Precedence |\n"
                "|---:|:---|\n"
                "| <badge=#1e5f99>AIRLINE</badge> | Highest -- applies only to the current livery. |\n"
                "| <badge=#2e7d32>AIRCRAFT</badge> | " + acfRowDesc + " |\n"
                "| <badge=#607d8b>GLOBAL</badge> | Fallback default for every compatible aircraft. |";
            ImGui::Markdown::TextWrapped(scopesMd);
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Markdown::Button(
                    ICON_FA_BOOK_OPEN " Open User Manual (Chapter 5)###open_ch5_manual",
                    ImVec2(0.0f, 0.0f),
                    "Open the searchable in-sim X-RAAS User Manual directly at **Chapter 5: Configuration**."))
            {
                DeferAction([]() { manual_window_open_user_manual("#5-configuration"); });
                mCfgHelpOpen = false;
            }
            ImGui::EndInfoBox();
        }
    }
    ImGui::Dummy(ImVec2(0.0f, footerTextGap));
    CenterText(COPYRIGHT_TITLE);
    CenterText(COPYRIGHT1);
    CenterText(COPYRIGHT2);

    if (config_status != NULL && XPLMGetElapsedTime() >= config_status_expires_at)
    {
        clear_config_status();
    }
    {
        const float bottomRowY = ImGui::GetCursorPosY();
        // Compute exact ImGeeBadge dimensions up front (matching widgets/imgui_imgee_badge.h)
        // so both first-open Frame 1 and live zoom steps land with zero 1-frame snap.
        float estBadgeW = 0.0f;
        float estBadgeH = 0.0f;
        {
            ImGui::ImGeeBadgeDetail::ScopedAttributionFontScale badgeScope(0.88f);
            const ImVec2 tsz = ImGui::CalcTextSize("Made with ImGee", nullptr, true);
            const float px = std::round((std::max)(6.0f, tsz.y * 0.55f));
            const float py = std::round((std::max)(2.0f, tsz.y * 0.24f));
            const float isz = std::round((std::max)(10.0f, tsz.y * 0.96f));
            const float igap = std::round((std::max)(4.0f, tsz.y * 0.36f));
            estBadgeW = std::ceil(px * 2.0f + isz + igap + tsz.x);
            estBadgeH = std::ceil(py * 2.0f + (std::max)(tsz.y, isz));
        }
        const float rightX = ImGui::GetWindowContentRegionMax().x - estBadgeW;
        const float rowCenterTextW = (config_status != NULL)
                                         ? ImGui::CalcTextSize(config_status).x
                                         : ImGui::CalcTextSize(TOOLTIP_HINT).x;
        const float naturalCenterX = (ImGui::GetWindowWidth() - rowCenterTextW) * 0.5f;
        const float safeX = (naturalCenterX + rowCenterTextW + 10.0f > rightX)
                                ? (std::max)(ImGui::GetStyle().WindowPadding.x,
                                             rightX - 10.0f - rowCenterTextW)
                                : naturalCenterX;
        ImGui::SetCursorPosX(safeX);
        if (config_status != NULL)
        {
            ImGui::PushStyleColor(ImGuiCol_Text,
                                  config_status_onerror ? ERROR_COLOR : SUCCESS_COLOR);
            ImGui::TextUnformatted(config_status);
            ImGui::PopStyleColor();
        }
        else
        {
            ImGui::TextUnformatted(TOOLTIP_HINT);
        }
        if (rightX > ImGui::GetWindowWidth() * 0.50f)
        {
            const float textH = ImGui::GetTextLineHeight();
            const float badgeOffsetY = std::floor((textH - estBadgeH) * 0.5f);
            ImGui::SetCursorPos(ImVec2(rightX, bottomRowY + badgeOffsetY));
            ImGui::ImGeeBadge("##xraas_imgee_badge");
            const ImVec2 bsz = ImGui::GetItemRectSize();
            mImGeeBadgeW = bsz.x;
            mImGeeBadgeH = bsz.y;
        }
    }

    ImGui::PopStyleVar(3);
}

SettingsWindow *setup_window = nullptr;

void gui_show_setup_window(void)
{
    if (setup_window != nullptr)
    {
        clear_config_status();
        setup_window->SetVisible(true);
    }
}

void destroy_setup_window(void)
{

    if (setup_window != nullptr)
    {
        delete setup_window;
        setup_window = nullptr;
    }
}

void create_setup_window()
{

    if (!imgui_initied)
    {
        XPImgWindowInit();
        imgui_initied = B_TRUE;
    }
    if (setup_window == nullptr)
    {
        setup_window = new SettingsWindow();
    }
}

static char *config_target2filename(conf_target_t target)
{
    switch (target)
    {
    case CONFIG_TARGET_LIVERY:
        return (mkpathname(xraas_cfg_liv_fullpath, NULL));
    case CONFIG_TARGET_AIRCRAFT:
        return (mkpathname(xraas_cfg_acf_fullpath, NULL));
    case CONFIG_TARGET_GLOBAL:
        return (mkpathname(xraas_prefsdir, "X-RAAS.cfg", NULL));
    default:
        VERIFY(0);
    }
}

static void PostConfigActionToast(const char *title, const std::string &bodyMd,
                                  xraas_toast_severity_t sev = XRAAS_TOAST_SUCCESS)
{
    toast_overlay_post(title, bodyMd.c_str(), sev,
                       10, 5.5f, B_TRUE,
                       "Click <icon close /> to dismiss",
                       "xraas_cfg_action", B_FALSE);
}

static void save_config(xraas_state_config_t *state_config, conf_target_t target)
{
    char *config;
    char *filename = config_target2filename(target);

    if (!strlen(filename))
    {
        logMsg("Saving the configuration for the default livery is not supported ");
        set_config_status(save_airline_not_supported, B_TRUE);
        PostConfigActionToast("X-RAAS Configuration",
                              save_airline_not_supported,
                              XRAAS_TOAST_WARNING);
        free(filename);
        return;
    }

    const std::string shortPath = MakeShortRelPath(filename);
    FILE *fp = fopen(filename, "w");
    if (fp == NULL)
    {
        logMsg("Error writing configuration file %s: %s", filename,
               strerror(errno));
        set_config_status(error_writing_cfg, B_TRUE);
        PostConfigActionToast("X-RAAS Save Failed",
                              "Could not write `" + shortPath + "` (see `Log.txt`).",
                              XRAAS_TOAST_ERROR);
        free(filename);
        return;
    }

    config = gen_config(state_config);
    fputs(config, fp);
    fclose(fp);
    free(config);
    free(filename);

    xraas_suppress_startup_toast = B_TRUE;
    xraas_fini();
    xraas_init();
    xraas_suppress_startup_toast = B_FALSE;
    gui_update();

    bool acfIsUi = false;
    const std::string acf = GetCurrentAircraftName(&acfIsUi);
    const std::string acfBadge = FormatAircraftBadgeMd(acf, acfIsUi);
    switch (target)
    {
    case CONFIG_TARGET_LIVERY:
        set_config_status(saved_airline_success, B_FALSE);
        PostConfigActionToast(
            "X-RAAS Configuration Saved",
            "<badge=#1e5f99>AIRLINE</badge> Saved livery configuration (`" +
                shortPath + "`).");
        break;
    case CONFIG_TARGET_AIRCRAFT:
        set_config_status(saved_aircraft_success, B_FALSE);
        if (!acfBadge.empty())
        {
            PostConfigActionToast(
                "X-RAAS Configuration Saved",
                "<badge=#2e7d32>AIRCRAFT</badge> Saved for " + acfBadge +
                    " (`" + shortPath + "`).");
        }
        else
        {
            PostConfigActionToast(
                "X-RAAS Configuration Saved",
                "<badge=#2e7d32>AIRCRAFT</badge> Saved aircraft configuration (`" +
                    shortPath + "`).");
        }
        break;
    case CONFIG_TARGET_GLOBAL:
        set_config_status(saved_global_success, B_FALSE);
        PostConfigActionToast(
            "X-RAAS Configuration Saved",
            "<badge=#607d8b>GLOBAL</badge> Saved global defaults (`" +
                shortPath + "`).");
        break;
    }
}

static void reset_config(conf_target_t target)
{
    char *filename = config_target2filename(target);
    const std::string shortPath = MakeShortRelPath(filename);

    if (remove_file(filename, B_TRUE))
    {
        xraas_suppress_startup_toast = B_TRUE;
        xraas_fini();
        xraas_init();
        xraas_suppress_startup_toast = B_FALSE;
        gui_update();

        std::string nowUsing;
        if (xraas_state->config.cfg_type == CONFIG_TARGET_LIVERY)
        {
            nowUsing = "**Airline**";
        }
        else if (xraas_state->config.cfg_type == CONFIG_TARGET_AIRCRAFT)
        {
            nowUsing = "**Aircraft**";
        }
        else
        {
            char *globalFile = config_target2filename(CONFIG_TARGET_GLOBAL);
            bool_t hasGlobal = (globalFile != NULL && globalFile[0] != '\0' &&
                                file_exists(globalFile, NULL));
            free(globalFile);
            nowUsing = hasGlobal ? "**Global**" : "**Factory Defaults**";
        }

        bool acfIsUi = false;
        const std::string acf = GetCurrentAircraftName(&acfIsUi);
        const std::string acfBadge = FormatAircraftBadgeMd(acf, acfIsUi);
        switch (target)
        {
        case CONFIG_TARGET_LIVERY:
            set_config_status(reset_airline_success, B_FALSE);
            PostConfigActionToast(
                "X-RAAS Configuration Reset",
                "<badge=#1e5f99>AIRLINE</badge> Removed `" + shortPath +
                    "` -- now using " + nowUsing + ".");
            break;
        case CONFIG_TARGET_AIRCRAFT:
            set_config_status(reset_aircraft_success, B_FALSE);
            if (!acfBadge.empty())
            {
                PostConfigActionToast(
                    "X-RAAS Configuration Reset",
                    "<badge=#2e7d32>AIRCRAFT</badge> Removed config for " + acfBadge +
                        " (`" + shortPath + "`) -- now using " + nowUsing + ".");
            }
            else
            {
                PostConfigActionToast(
                    "X-RAAS Configuration Reset",
                    "<badge=#2e7d32>AIRCRAFT</badge> Removed `" + shortPath +
                        "` -- now using " + nowUsing + ".");
            }
            break;
        case CONFIG_TARGET_GLOBAL:
            set_config_status(reset_global_success, B_FALSE);
            PostConfigActionToast(
                "X-RAAS Configuration Reset",
                "<badge=#607d8b>GLOBAL</badge> Removed `" + shortPath +
                    "` -- now using " + nowUsing + ".");
            break;
        default:
            VERIFY(0);
        }
    }
    else
    {
        set_config_status(error_reset_cfg, B_TRUE);
        PostConfigActionToast("X-RAAS Reset Failed",
                              "Could not remove `" + shortPath + "` (see `Log.txt`).",
                              XRAAS_TOAST_ERROR);
    }
    free(filename);
}

static void menu_cb(void *menu, void *item)
{
    // #pragma GCC diagnostic push
    // #pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
    //	int cmd = (int)item;
    int cmd = (int)(intptr_t)item; // WARNING: Potential data loss
                                   // #pragma GCC diagnostic pop

    UNUSED(menu);
    switch (cmd)
    {
    case CONFIG_GUI_CMD:
        clear_config_status();
        setup_window->SetVisible(B_TRUE);
        break;
    case DBG_GUI_TOGGLE_CMD:
        ASSERT(xraas_inited);
        if (!dbg_gui_inited)
            dbg_gui_init();
        else
            dbg_gui_fini();
        XPLMCheckMenuItem(root_menu, dbg_gui_menu_item,
                          dbg_gui_inited ? xplm_Menu_Checked : xplm_Menu_Unchecked);
        break;
    case RECREATE_CACHE_CMD:
    {
        bool_t exists, isdir;
        char *cachedir =
            mkpathname(xraas_xpdir, "Output", "caches", "X-RAAS.cache", NULL);
        exists = file_exists(cachedir, &isdir);
        if (exists && ((isdir && !remove_directory(cachedir)) ||
                       (!isdir && !remove_file(cachedir, B_FALSE))))
        {
            log_init_msg(B_TRUE, INIT_ERR_MSG_TIMEOUT, NULL, NULL,
                         "Cannot remove existing data cache. See Log.txt "
                         "for more information.");
            free(cachedir);
            break;
        }
        free(cachedir);
        /*FALLTHROUGH*/
        __attribute__((fallthrough));
    }
    case RAAS_RESET_CMD:
        xraas_fini();
        xraas_init();
        gui_update();
        break;
    }
}

static void create_menu(void)
{
    plugins_menu_item =
        XPLMAppendMenuItem(XPLMFindPluginsMenu(), XRAAS_MENU_NAME, NULL, 1);
    root_menu = XPLMCreateMenu(XRAAS_MENU_NAME, XPLMFindPluginsMenu(),
                               plugins_menu_item, menu_cb, NULL);
    XPLMAppendMenuItem(root_menu, CONFIG_GUI_CMD_NAME, (void *)CONFIG_GUI_CMD, 1);
    dbg_gui_menu_item = XPLMAppendMenuItem(root_menu, DBG_GUI_TOGGLE_CMD_NAME,
                                           (void *)DBG_GUI_TOGGLE_CMD, 1);
    XPLMAppendMenuItem(root_menu, RAAS_RESET_CMD_NAME, (void *)RAAS_RESET_CMD, 1);
    XPLMAppendMenuItem(root_menu, RECREATE_CACHE_CMD_NAME,
                       (void *)RECREATE_CACHE_CMD, 1);

    XPLMAppendMenuSeparator(root_menu);
    docs_menu_item = XPLMAppendMenuItem(root_menu, "View Documentation", NULL, 1);
    docs_menu = XPLMCreateMenu("View Documentation", root_menu, docs_menu_item,
                               menu_cb, NULL);
    user_manual_menu_item = XPLMAppendMenuItemWithCommand(
        docs_menu, "User Manual (In-Sim)", toggle_user_manual_cmd);
    avionics_guide_menu_item = XPLMAppendMenuItemWithCommand(
        docs_menu, "Avionics Integration Guide (In-Sim)",
        toggle_avionics_guide_cmd);
    manual_window_set_menu_items(docs_menu, user_manual_menu_item,
                                 avionics_guide_menu_item);
}

static void destroy_menu(void)
{
    manual_window_set_menu_items(NULL, -1, -1);
    if (docs_menu != NULL)
    {
        XPLMDestroyMenu(docs_menu);
        docs_menu = NULL;
    }
    XPLMDestroyMenu(root_menu);
    XPLMRemoveMenuItem(XPLMFindPluginsMenu(), plugins_menu_item);
}

static int doc_command_cb(XPLMCommandRef cmd, XPLMCommandPhase phase,
                          void *refcon)
{
    UNUSED(refcon);
    if (phase == xplm_CommandBegin)
    {
        if (cmd == toggle_user_manual_cmd)
            manual_window_toggle_user_manual();
        else if (cmd == toggle_avionics_guide_cmd)
            manual_window_toggle_avionics_guide();
    }
    return (1);
}

static int command_cb(XPLMCommandRef cmd, XPLMCommandPhase phase,
                      void *refcon)
{
    UNUSED(cmd);
    if (phase == xplm_CommandBegin)
    {
        if (cmd == toggle_cfg_gui_cmd)
        {
            if (!setup_window->GetVisible())
            {
                clear_config_status();
                setup_window->SetVisible(true);
            }
            else
                setup_window->SetVisible(false);
        }
        else
            menu_cb(NULL, refcon);
    }
    return (1);
}

static void register_commands(void)
{
    toggle_cfg_gui_cmd = XPLMCreateCommand(
        "xraas/toggle_config_gui", "Shows/hides the X-RAAS configuration window");
    XPLMRegisterCommandHandler(toggle_cfg_gui_cmd, command_cb, 0,
                               (void *)CONFIG_GUI_CMD);
    toggle_dbg_gui_cmd = XPLMCreateCommand("xraas/toggle_debug_gui",
                                           "Toggles the X-RAAS debug overlay");
    XPLMRegisterCommandHandler(toggle_dbg_gui_cmd, command_cb, 0,
                               (void *)DBG_GUI_TOGGLE_CMD);
    recreate_cache_cmd = XPLMCreateCommand(
        "xraas/recreate_data_cache",
        "Tells X-RAAS to recreate its data cache from the current AIRAC "
        "database");
    XPLMRegisterCommandHandler(recreate_cache_cmd, command_cb, 0,
                               (void *)RECREATE_CACHE_CMD);
    raas_reset_cmd = XPLMCreateCommand(
        "xraas/reset", "Resets X-RAAS as if it had been power-cycled");
    XPLMRegisterCommandHandler(raas_reset_cmd, command_cb, 0,
                               (void *)RAAS_RESET_CMD);
    toggle_user_manual_cmd = XPLMCreateCommand(
        "xraas/toggle_user_manual",
        "Open or close the in-sim X-RAAS User Manual");
    XPLMRegisterCommandHandler(toggle_user_manual_cmd, doc_command_cb, 0, NULL);
    toggle_avionics_guide_cmd = XPLMCreateCommand(
        "xraas/toggle_avionics_guide",
        "Open or close the in-sim X-RAAS Avionics Integration Guide");
    XPLMRegisterCommandHandler(toggle_avionics_guide_cmd, doc_command_cb, 0, NULL);
}

static void unregister_commands(void)
{
    XPLMUnregisterCommandHandler(toggle_cfg_gui_cmd, command_cb, 0,
                                 (void *)CONFIG_GUI_CMD);
    XPLMUnregisterCommandHandler(toggle_dbg_gui_cmd, command_cb, 0,
                                 (void *)DBG_GUI_TOGGLE_CMD);
    XPLMUnregisterCommandHandler(recreate_cache_cmd, command_cb, 0,
                                 (void *)RECREATE_CACHE_CMD);
    XPLMUnregisterCommandHandler(raas_reset_cmd, command_cb, 0,
                                 (void *)RAAS_RESET_CMD);
    XPLMUnregisterCommandHandler(toggle_user_manual_cmd, doc_command_cb, 0, NULL);
    XPLMUnregisterCommandHandler(toggle_avionics_guide_cmd, doc_command_cb, 0, NULL);
}

void gui_init(void)
{
    if (gui_inited)
        return;
    register_commands();
    create_menu();
    create_setup_window();
    gui_inited = B_TRUE;
}

void gui_fini(void)
{
    if (!gui_inited)
        return;
    destroy_menu();
    destroy_setup_window();
    unregister_commands();
    gui_inited = B_FALSE;
}

void gui_shutdown(void)
{
    snd_sys_preview_fini();
    destroy_setup_window();
    toast_overlay_fini();
    manual_window_fini();
    if (imgui_initied)
    {
        XPImgWindowCleanup();
        imgui_initied = B_FALSE;
    }
}

void gui_update(void)
{
    if (!gui_inited)
        return;
    XPLMEnableMenuItem(root_menu, dbg_gui_menu_item, xraas_inited);
    XPLMCheckMenuItem(root_menu, dbg_gui_menu_item,
                      xraas_state->config.debug_graphical ? xplm_Menu_Checked
                                                          : xplm_Menu_Unchecked);
}
