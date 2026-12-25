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

#ifndef	_GUI_TOOLTIPS_H_
#define	_GUI_TOOLTIPS_H_

#include <stdlib.h>

#ifdef	__cplusplus
extern "C" {
#endif

#define	TIP_HDR(title)	"### " title "\n"
#define	TIP_ON		"- <pill=#2e7d32>ON</pill> "
#define	TIP_OFF		"- <pill=#607d8b>OFF</pill> "
#define	MAN_REF(sect) \
	"\n\n<small>_Refer to X-RAAS user manual, section_ `" sect "`.</small>"

static const char *enabled_tooltip =
    TIP_HDR("Master Power Switch")
    TIP_ON "X-RAAS starts up automatically when the loaded aircraft is compatible.\n"
    TIP_OFF "X-RAAS startup is _completely inhibited_.";

#ifndef	XRAAS_IS_EMBEDDED
static const char *allow_helos_tooltip =
    TIP_HDR("Helicopter Compatibility")
    TIP_ON "Permit startup if the loaded aircraft is a helicopter.\n"
    TIP_OFF "Inhibit startup in helicopters.\n\n"
    "_Note: other checks such as minimum engines and minimum MTOW still apply._"
    MAN_REF("3");

static const char *startup_notify_tooltip =
    TIP_HDR("Startup Banner Notification")
    TIP_ON "Show a brief toast notification on startup confirming X-RAAS is active and which distance units are in use.\n"
    TIP_OFF "Suppress the startup banner _(does not inhibit X-RAAS itself)_.";
#endif	/* !XRAAS_IS_EMBEDDED */

static const char *use_imperial_tooltip =
    TIP_HDR("Annunciation Distance Units")
    TIP_ON "Call out distances in **feet**.\n"
    TIP_OFF "Call out distances in **meters**.\n\n"
    "_Note: configuration values on this screen remain in their labeled units._";

static const char *us_runway_numbers_tooltip =
    TIP_HDR("Single-Digit Runway Pronunciation")
    TIP_ON "Pronounce without a leading zero (e.g. `1L`, `9R`).\n"
    TIP_OFF "Pronounce with a leading zero (e.g. `01L`, `09R`).";

static const char *monitor_tooltips[NUM_MONITORS] = {
    /* APCH_RWY_ON_GND_MON */
    TIP_HDR("Approaching Runway (Ground)")
    TIP_ON "Announce when taxiing toward a runway.\n"
    TIP_OFF "Approaching-runway on-ground monitor disabled."
    MAN_REF("4.1"),
    /* APCH_RWY_IN_AIR_MON */
    TIP_HDR("Approaching Runway (Airborne)")
    TIP_ON "Announce runway alignment on final approach.\n"
    TIP_OFF "Airborne approaching-runway monitor disabled."
    MAN_REF("4.11"),
    /* APCH_RWY_IN_AIR_SHORT_MON */
    TIP_HDR("Approaching Short Runway (Airborne)")
    TIP_ON "Issue a caution when approaching a runway shorter than the minimum landing distance.\n"
    TIP_OFF "Airborne short-runway caution disabled."
    MAN_REF("4.11"),
    /* ON_RWY_LINEUP_MON */
    TIP_HDR("On Runway Lineup")
    TIP_ON "Announce the runway identifier once lined up for takeoff.\n"
    TIP_OFF "On-runway lineup monitor disabled."
    MAN_REF("4.2"),
    /* ON_RWY_LINEUP_SHORT_MON */
    TIP_HDR("Short Runway Lineup")
    TIP_ON "Announce available distance remaining when lining up on a short runway.\n"
    TIP_OFF "Short-runway lineup monitor disabled."
    MAN_REF("4.4"),
    /* ON_RWY_FLAP_MON */
    TIP_HDR("Late Flap Selection on Lineup")
    TIP_ON "Issue a `FLAPS` caution if takeoff flaps are not set upon lining up.\n"
    TIP_OFF "On-runway flap check disabled."
#if	ACF_TYPE == FF_A320_ACF_TYPE
    "\n\n<badge=#b86e00>NOTE</badge> _Not available on the Airbus A320._"
#endif	/* ACF_TYPE == FF_A320_ACF_TYPE */
    MAN_REF("4.2"),
    /* ON_RWY_TKOFF_SHORT_MON */
    TIP_HDR("Short Runway Takeoff")
    TIP_ON "Issue a caution when initiating takeoff with insufficient runway remaining.\n"
    TIP_OFF "Short-runway takeoff monitor disabled."
    MAN_REF("4.5"),
    /* ON_RWY_HOLDING_MON */
    TIP_HDR("Extended Holding on Runway")
    TIP_ON "Issue periodic `ON RUNWAY` reminders when holding on an active runway.\n"
    TIP_OFF "Extended runway-holding monitor disabled."
    MAN_REF("4.3"),
    /* ON_TWY_TKOFF_MON */
    TIP_HDR("Taxiway Takeoff")
    TIP_ON "Issue an `ON TAXIWAY` caution if accelerating to takeoff speed on a taxiway.\n"
    TIP_OFF "Taxiway takeoff monitor disabled."
    MAN_REF("4.6"),
    /* DIST_RMNG_LAND_MON */
    TIP_HDR("Distance Remaining (Landing)")
    TIP_ON "Announce runway distance remaining during rollout.\n"
    TIP_OFF "Landing distance-remaining callouts disabled."
    MAN_REF("4.17"),
    /* DIST_RMNG_RTO_MON */
    TIP_HDR("Distance Remaining (Rejected Takeoff)")
    TIP_ON "Announce runway distance remaining during an aborted takeoff (`RTO`).\n"
    TIP_OFF "Rejected-takeoff distance callouts disabled."
    MAN_REF("4.17"),
    /* TWY_LAND_MON */
    TIP_HDR("Taxiway Landing")
    TIP_ON "Issue a `CAUTION TAXIWAY` alert when approaching a taxiway to land.\n"
    TIP_OFF "Taxiway landing monitor disabled."
    MAN_REF("4.15"),
    /* RWY_END_MON */
    TIP_HDR("Approaching Runway End")
    TIP_ON "Issue `RUNWAY END` distance-remaining advisories near the end of the runway.\n"
    TIP_OFF "Runway-end distance callout disabled.",
    /* APCH_TOO_HIGH_UPPER_MON */
    TIP_HDR("Too High Approach (Upper Gate)")
    TIP_ON "Enable the upper-gate `TOO HIGH` approach caution.\n"
    TIP_OFF "Upper-gate `TOO HIGH` monitor disabled."
    MAN_REF("4.13"),
    /* APCH_TOO_HIGH_LOWER_MON */
    TIP_HDR("Too High Approach (Lower Gate)")
    TIP_ON "Enable the lower-gate `TOO HIGH` approach caution.\n"
    TIP_OFF "Lower-gate `TOO HIGH` monitor disabled."
    MAN_REF("4.13"),
    /* APCH_TOO_FAST_UPPER_MON */
    TIP_HDR("Too Fast Approach (Upper Gate)")
    TIP_ON "Enable the upper-gate `TOO FAST` approach caution.\n"
    TIP_OFF "Upper-gate `TOO FAST` monitor disabled."
    MAN_REF("4.14"),
    /* APCH_TOO_FAST_LOWER_MON */
    TIP_HDR("Too Fast Approach (Lower Gate)")
    TIP_ON "Enable the lower-gate `TOO FAST` approach caution.\n"
    TIP_OFF "Lower-gate `TOO FAST` monitor disabled."
    MAN_REF("4.14"),
    /* APCH_FLAPS_UPPER_MON */
    TIP_HDR("Landing Flaps (Upper Gate)")
    TIP_ON "Enable upper-gate late landing-flap cautions.\n"
    TIP_OFF "Upper-gate landing-flap monitor disabled."
    MAN_REF("4.12"),
    /* APCH_FLAPS_LOWER_MON */
    TIP_HDR("Landing Flaps (Lower Gate)")
    TIP_ON "Enable lower-gate late landing-flap cautions.\n"
    TIP_OFF "Lower-gate landing-flap monitor disabled."
    MAN_REF("4.12"),
    /* APCH_UNSTABLE_MON */
    TIP_HDR("Unstable Approach")
    TIP_ON "Announce `UNSTABLE` on final approach based on the active lower-gate monitor settings.\n"
    TIP_OFF "Unstable-approach monitor disabled."
    MAN_REF("4.13"),
    /* ALTM_QNE_MON */
    TIP_HDR("QNE Altimeter Setting")
    TIP_ON "Monitor standard `QNE` (`1013 hPa` / `29.92 inHg`) altimeter setting above transition altitude.\n"
    TIP_OFF "`QNE` altimeter monitor disabled."
    MAN_REF("4.9"),
    /* ALTM_QNH_MON */
    TIP_HDR("QNH Altimeter Setting")
    TIP_ON "Monitor local `QNH` altimeter setting below transition level.\n"
    TIP_OFF "`QNH` altimeter monitor disabled."
    MAN_REF("4.9"),
    /* ALTM_QFE_MON */
    TIP_HDR("QFE Altimeter Setting")
    TIP_ON "Monitor field-elevation `QFE` altimeter setting mode.\n"
    TIP_OFF "`QFE` altimeter monitor disabled."
    MAN_REF("4.9"),
    /* LONG_LAND_MON */
    TIP_HDR("Long Landing")
    TIP_ON "Issue a caution if touchdown occurs beyond the long-landing threshold.\n"
    TIP_OFF "Long-landing monitor disabled."
    MAN_REF("4.16"),
    /* LATE_ROTATION_MON */
    TIP_HDR("Late Rotation")
    TIP_ON "Warn if rotation has not been initiated before the remaining-runway threshold.\n"
    TIP_OFF "Late-rotation monitor disabled."
    MAN_REF("4.7")
};

static const char *disable_ext_view_tooltip =
    TIP_HDR("Silence in External Views")
    TIP_ON "Suppress aural callouts and visual overlay alerts whenever the camera is outside the cockpit.\n"
    TIP_OFF "Allow aural and visual alerts in external views.";

#ifndef	XRAAS_IS_EMBEDDED
static const char *override_electrical_tooltip =
    TIP_HDR("Override Electrical Bus Check")
    TIP_ON "Allow X-RAAS to run even when aircraft electrical buses are unpowered.\n"
    TIP_OFF "Require normal aircraft bus power before starting up.";
#endif	/* !XRAAS_IS_EMBEDDED */

static const char *override_replay_tooltip =
    TIP_HDR("Replay Mode Operation")
    TIP_ON "Permit X-RAAS annunciations during X-Plane replay playback.\n"
    TIP_OFF "Inhibit X-RAAS while the simulator is in replay mode.";

static const char *use_tts_tooltip =
    TIP_HDR("Operating System Text-to-Speech")
    TIP_ON "Synthesize callouts using the OS text-to-speech engine.\n"
    TIP_OFF "Play X-RAAS's bundled recorded voice audio clips."
#if	LIN
    "\n\n<badge=#b86e00>NOTE</badge> _Not available on Linux._"
#endif	/* LIN */
    ;

static const char *speak_units_tooltip =
    TIP_HDR("Speak Units of Measure")
    TIP_ON "Append the distance unit (`FEET` or `METERS`) to initial distance callouts.\n"
    TIP_OFF "Omit the unit name from distance annunciations.";

static const char *nd_alerts_enabled_tooltip =
    TIP_HDR("Visual ND / Overlay Alerts")
    TIP_ON "Permit visual alerts on the Navigation Display (`ND`) or on-screen overlay.\n"
    TIP_OFF "Disable all visual alerts _(aural callouts remain active)_."
    MAN_REF("3.2.2");

static const char *nd_alert_overlay_enabled_tooltip =
    TIP_HDR("Fallback On-Screen Overlay")
    TIP_ON "Permit displaying visual alerts via the on-screen overlay when native ND integration is unavailable.\n"
    TIP_OFF "Inhibit the on-screen visual alert overlay."
    MAN_REF("3.2.2");

static const char *nd_alert_overlay_force_tooltip =
    TIP_HDR("Force On-Screen Overlay")
    TIP_ON "_Always_ show visual alerts using the on-screen overlay, even if the aircraft supports native ND integration.\n"
    TIP_OFF "Only use the on-screen overlay when the aircraft does not render native ND alerts."
    MAN_REF("3.2.2");

static const char *openal_shared_tooltip =
    TIP_HDR("OpenAL Audio Context Sharing")
    TIP_ON "Share X-Plane's OpenAL audio driver context.\n"
    TIP_OFF "Create a dedicated OpenAL context for X-RAAS.";

static const char *voice_female_tooltip =
    TIP_HDR("Annunciation Voice Gender")
    TIP_ON "Use the **female** recorded voice set.\n"
    TIP_OFF "Use the **male** recorded voice set.";

#if	ACF_TYPE == NO_ACF_TYPE
static const char *min_engines_tooltip =
    "Minimum number of engines the aircraft must have to be recognized as an _airliner_ and permit X-RAAS startup."
    MAN_REF("3");

static const char *min_mtow_tooltip =
    "Lowest aircraft **Maximum Takeoff Weight (`MTOW`)** required to be recognized as an _airliner_ and permit X-RAAS startup."
    MAN_REF("3");
#endif	/* ACF_TYPE == NO_ACF_TYPE */

static const char *voice_volume_tooltip =
    "Relative audio gain for X-RAAS aural annunciations (`0 %` to `100 %`).";

static const char *save_liv_tooltip =
    "<badge=#1e5f99>AIRLINE</badge> Save the current settings for the **active livery** only. Loaded whenever this livery is selected; otherwise falls back to the aircraft configuration."
    MAN_REF("5");

static const char *reset_liv_tooltip =
    "<badge=#b86e00>RESET</badge> Remove the airline (livery) configuration. Falls back to the aircraft configuration if present, or plugin defaults."
    MAN_REF("5");

#ifdef	XRAAS_IS_EMBEDDED
static const char *save_acf_tooltip =
    "<badge=#1e5f99>AIRCRAFT</badge> Save the current aircraft configuration. Applied whenever no livery-specific configuration exists."
    MAN_REF("5");

static const char *reset_acf_tooltip =
    "<badge=#b86e00>RESET</badge> Reset the aircraft configuration to defaults. If an airline configuration exists, it will still take precedence."
    MAN_REF("5");
#else	/* !XRAAS_IS_EMBEDDED */
static const char *save_acf_tooltip =
    "<badge=#1e5f99>AIRCRAFT</badge> Save the current settings for the **currently loaded aircraft** only."
    MAN_REF("5");

static const char *reset_acf_tooltip =
    "<badge=#b86e00>RESET</badge> Remove the aircraft-specific configuration. Falls back to the global configuration if present, or plugin defaults."
    MAN_REF("5");

static const char *save_glob_tooltip =
    "<badge=#1e5f99>GLOBAL</badge> Save as the **global** default applied to any aircraft that does not have its own aircraft-specific configuration."
    MAN_REF("5");

static const char *reset_glob_tooltip =
    "<badge=#b86e00>RESET</badge> Reset the global configuration back to factory defaults _(aircraft-specific configs remain unaffected)_."
    MAN_REF("5");
#endif	/* !XRAAS_IS_EMBEDDED */

static const char *min_takeoff_dist_tooltip =
    "Minimum runway length remaining considered safe for **takeoff**. Below this threshold, X-RAAS issues _short-runway_ caution annunciations."
    MAN_REF("4.4");

static const char *min_landing_dist_tooltip =
    "Minimum runway length remaining considered safe for **landing**. Below this threshold, X-RAAS issues _short-runway_ caution annunciations."
    MAN_REF("4.11");

static const char *min_rotation_dist_tooltip =
    "Runway length remaining threshold by which, if the aircraft has not yet rotated, X-RAAS starts issuing distance-remaining warnings."
    MAN_REF("4.7");

static const char *min_rotation_angle_tooltip =
    "Minimum pitch angle relative to runway slope above which X-RAAS considers **rotation** to have been initiated."
    MAN_REF("4.7");

static const char *stop_dist_cutoff_tooltip =
    "During landing rollout, distance-remaining annunciations are suppressed while remaining runway length stays above this cutoff."
    MAN_REF("4.17");

static const char *on_rwy_warn_initial_tooltip =
    "Seconds of extended holding on an active runway before issuing the **first** `ON RUNWAY` reminder."
    MAN_REF("4.2");

static const char *on_rwy_warn_repeat_tooltip =
    "Seconds between **subsequent** `ON RUNWAY` reminders during extended runway holding."
    MAN_REF("4.2");

static const char *on_rwy_warn_max_n_tooltip =
    "Maximum number of `ON RUNWAY` reminders issued for a single extended runway hold."
    MAN_REF("4.2");

static const char *gpa_limit_mult_tooltip =
    "Maximum glidepath-angle multiplier used by the `TOO HIGH` approach monitor."
    MAN_REF("4.13");

static const char *gpa_limit_max_tooltip =
    "Maximum absolute glidepath angle (in degrees) used by the `TOO HIGH` approach monitor."
    MAN_REF("4.13");

static const char *long_land_lim_abs_tooltip =
    "Maximum distance past the approach threshold before touchdown is flagged as a **long / deep landing**."
    MAN_REF("4.16");

static const char *long_land_lim_fract_tooltip =
    "Fraction of total runway length (`0.00` to `1.00`) past the threshold before touchdown is flagged as a **long / deep landing**."
    MAN_REF("4.16");

static const char *nd_alert_timeout_tooltip =
    "Duration in seconds that visual alerts remain displayed on the ND or on-screen overlay.";

#if	ACF_TYPE == NO_ACF_TYPE
static const char *min_landing_flap_tooltip =
    "Minimum relative flap handle ratio (`0.00` to `1.00`) considered valid for **landing**."
    MAN_REF("4.2");

static const char *min_takeoff_flap_tooltip =
    "Minimum relative flap handle ratio (`0.00` to `1.00`) considered valid for **takeoff**."
    MAN_REF("4.2");

static const char *max_takeoff_flap_tooltip =
    "Maximum relative flap handle ratio (`0.00` to `1.00`) considered valid for **takeoff**."
    MAN_REF("4.2");
#endif	/* ACF_TYPE == NO_ACF_TYPE */

static const char *nd_alert_filter_tooltip =
    TIP_HDR("Visual Alert Severity Filter")
    "- <badge=#1e5f99>ALL</badge> Show all alerts _(routine, non-routine, and caution)_.\n"
    "- <badge=#b86e00>NON-R</badge> Show non-routine and caution alerts only.\n"
    "- <badge=#c62828>CAUT</badge> Show caution alerts only."
    MAN_REF("5.1");

static const char *nd_alert_overlay_font_tooltip =
    "Font file (`.ttf` / `.otf`) inside `data/fonts/` used for the ND alert overlay. Leave blank or set to `default` to use `ShareTechMono-Regular.ttf`."
    MAN_REF("5.1");

static const char *nd_alert_overlay_font_size_tooltip =
    "Pixel size of the font rendered on the ND alert overlay.";

static const char *say_deep_landing_tooltip =
    TIP_HDR("Long Landing Phraseology")
    TIP_ON "Announce `DEEP LANDING`.\n"
    TIP_OFF "Announce `LONG LANDING`.\n\n"
    "_Note: this only changes the spoken phrase; use the Monitor Settings tab to enable or disable the monitor._"
    MAN_REF("4.16");

#ifndef	XRAAS_IS_EMBEDDED
static const char *auto_disable_notify_tooltip =
    TIP_HDR("Auto-Inhibit Notification")
    "When the loaded aircraft does not meet minimum requirements, X-RAAS can display a brief notice explaining why it auto-inhibited.\n\n"
    TIP_ON "Display the auto-inhibit notification.\n"
    TIP_OFF "Stay silent when auto-inhibited."
    MAN_REF("5.1");
#endif	/* !XRAAS_IS_EMBEDDED */

#ifdef	__cplusplus
}
#endif

#endif	/* _GUI_TOOLTIPS_H_ */
