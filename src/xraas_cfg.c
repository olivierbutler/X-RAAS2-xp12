/*
 * CDDL HEADER START
 *
 * This file and its contents are supplied under the terms of the
 * Common Development and Distribution License ("CDDL"), version 1.0.
 * You may only use this file in accordance with the terms of version
 * 1.0 of the CDDL.
 *
 * A full copy of the text of the CDDL should have accompanied this
 * source.  A copy of the CDDL is also available via the Internet at
 * http://www.illumos.org/license/CDDL.
 *
 * CDDL HEADER END
 *
 * Copyright 2017 Saso Kiselkov. All rights reserved.
 */

#include <string.h>
#include <stdlib.h>

#include <acfutils/helpers.h>
#include <acfutils/log.h>
#include <acfutils/wav.h>

#include "init_msg.h"
#include "dbg_log.h"
#include "nd_alert.h"
#include "snd_sys.h"

#include "xraas_cfg.h"

static bool_t load_config_by_file(xraas_state_t *state, const char *cfgname, conf_target_t target);

const char *const monitor_conf_keys[NUM_MONITORS] = {
	"apch_rwy_on_gnd_mon",		/* APCH_RWY_ON_GND_MON */
	"apch_rwy_in_air_mon",		/* APCH_RWY_IN_AIR_MON */
	"apch_rwy_in_air_short_mon",	/* APCH_RWY_IN_AIR_SHORT_MON */
	"on_rwy_lineup_mon",		/* ON_RWY_LINEUP_MON */
	"on_rwy_lineup_short_mon",	/* ON_RWY_LINEUP_SHORT_MON */
	"on_rwy_lineup_flaps_mon",	/* ON_RWY_FLAP_MON */
	"on_rwy_tkoff_short_mon",	/* ON_RWY_TKOFF_SHORT_MON */
	"on_rwy_hold_mon",		/* ON_RWY_HOLDING_MON */
	"twy_tkoff_mon",		/* TWY_TKOFF_MON */
	"dist_rmng_land_mon",		/* DIST_RMNG_LAND_MON */
	"dist_rmng_rto_mon",		/* DIST_RMNG_RTO_MON */
	"twy_land_mon",			/* TWY_LAND_MON */
	"rwy_end_mon",			/* RWY_END_MON */
	"apch_too_high_upper_mon",	/* APCH_TOO_HIGH_UPPER_MON */
	"apch_too_high_lower_mon",	/* APCH_TOO_HIGH_LOWER_MON */
	"apch_too_fast_upper_mon",	/* APCH_TOO_FAST_UPPER_MON */
	"apch_too_fast_lower_mon",	/* APCH_TOO_FAST_LOWER_MON */
	"apch_flaps_upper_mon",		/* APCH_FLAPS_UPPER_MON */
	"apch_flaps_lower_mon",		/* APCH_FLAPS_LOWER_MON */
	"apch_unstable_mon",		/* APCH_UNSTABLE_MON */
	"altm_qne_mon",			/* ALTM_QNE_MON */
	"altm_qnh_mon",			/* ALTM_QNH_MON */
	"altm_qfe_mon",			/* ALTM_QFE_MON */
	"long_land_mon",		/* LONG_LAND_MON */
	"late_rotation_mon"		/* LATE_ROTATION_MON */
};

static void
init_default_config(xraas_state_config_t *cfg)
{
	memset(cfg, 0, sizeof (*cfg));

	/*
	 * No need to set B_FALSE/zero values here, since the config has
	 * already been bzero'ed.
	 */
	cfg->enabled = B_TRUE;
	cfg->min_engines = 2;
	cfg->min_mtow = 5700;
	cfg->auto_disable_notify = B_TRUE;
	cfg->startup_notify = B_TRUE;
	cfg->use_imperial = B_TRUE;
	cfg->voice_female = B_TRUE;
	cfg->voice_volume = 1.0;
	cfg->min_takeoff_dist = 1000;
	cfg->min_landing_dist = 800;
	cfg->min_rotation_dist = 400;
	cfg->min_rotation_angle = 3;
	cfg->stop_dist_cutoff = 1600;
	cfg->min_landing_flap = 0.5;
	cfg->min_takeoff_flap = 0.1;
	cfg->max_takeoff_flap = 0.75;
	cfg->on_rwy_warn_initial = 60;
	cfg->on_rwy_warn_repeat = 120;
	cfg->on_rwy_warn_max_n = 3;
	cfg->gpa_limit_mult = 2;
	cfg->gpa_limit_max = 8;
	cfg->disable_ext_view = B_TRUE;
	cfg->speak_units = B_TRUE;
	cfg->long_land_lim_abs = 610;	/* 2000 feet */
	cfg->long_land_lim_fract = 0.25;
	cfg->nd_alert_filter = ND_ALERT_ROUTINE;
#if	ACF_TYPE != FF_A320_ACF_TYPE
	cfg->nd_alerts_enabled = B_TRUE;
	cfg->nd_alert_overlay_enabled = B_TRUE;
#endif	/* ACF_TYPE != FF_A320_ACF_TYPE */
	cfg->nd_alert_timeout = 7;
	strlcpy(cfg->nd_alert_overlay_font,
	    ND_alert_overlay_default_font,
	    sizeof (cfg->nd_alert_overlay_font));
	cfg->nd_alert_overlay_font_size =
	    ND_alert_overlay_default_font_size;

	for (int i = 0; i < NUM_MONITORS; i++) {
		cfg->monitors[i] = B_TRUE;
#if	ACF_TYPE == FF_A320_ACF_TYPE
		if (i == ON_RWY_FLAP_MON)
			cfg->monitors[i] = B_FALSE;
#endif	/* ACF_TYPE == FF_A320_ACF_TYPE */
	}

	/* The QFE monitor is the exception - off by default */
	cfg->monitors[ALTM_QFE_MON] = B_FALSE;

	strlcpy(cfg->GPWS_priority_dataref,
	    "sim/cockpit2/annunciators/GPWS",
	    sizeof (cfg->GPWS_priority_dataref));
	strlcpy(cfg->GPWS_inop_dataref,
	    "sim/cockpit/warnings/annunciators/GPWS",
	    sizeof (cfg->GPWS_inop_dataref));

#if	ACF_TYPE == FF_A320_ACF_TYPE
	/* Tuned defaults for the A320 */
	cfg->min_landing_dist = 1100;
	cfg->min_takeoff_dist = 1500;
#endif	/* FF_A320_ACF_TYPE */
}

static void
reset_config(xraas_state_t *state)
{
	init_default_config(&state->config);
	memset(&xraas_debug_config, 0, sizeof (xraas_debug_config));
}

static void
reset_state(xraas_state_t *state)
{
	state->on_rwy_timer = -1;
	state->TATL_field_elev = TATL_FIELD_ELEV_UNSET;
	state->TATL_transition = -1;
	reset_config(state);
}

static void
apply_conf_to_config(xraas_state_config_t *cfg, conf_t *conf)
{
	const char *str;

#define	CONF_GET(type, varname) \
	do { \
		/* first try the new name, then the old one */ \
		if (!conf_get_ ## type(conf, #varname, \
		    &cfg->varname)) \
			(void) conf_get_ ## type(conf, "raas_" #varname, \
			    &cfg->varname); \
	} while (0)
	CONF_GET(b, enabled);
	CONF_GET(b, allow_helos);
	CONF_GET(i, min_engines);
	CONF_GET(i, min_mtow);
	CONF_GET(b, auto_disable_notify);
	CONF_GET(b, startup_notify);
	CONF_GET(b, use_imperial);
	CONF_GET(b, voice_female);
	CONF_GET(d, voice_volume);
#if	!LIN
	CONF_GET(b, use_tts);
#endif	/* !LIN */
	CONF_GET(b, us_runway_numbers);
	CONF_GET(i, min_takeoff_dist);
	CONF_GET(i, min_landing_dist);
	CONF_GET(i, min_rotation_dist);
	CONF_GET(d, min_rotation_angle);
	CONF_GET(i, stop_dist_cutoff);
	CONF_GET(d, min_landing_flap);
	CONF_GET(d, min_takeoff_flap);
	CONF_GET(d, max_takeoff_flap);
	CONF_GET(i, on_rwy_warn_initial);
	CONF_GET(i, on_rwy_warn_repeat);
	CONF_GET(i, on_rwy_warn_max_n);
	CONF_GET(d, gpa_limit_mult);
	CONF_GET(d, gpa_limit_max);
	CONF_GET(b, disable_ext_view);
	CONF_GET(b, override_electrical);
	CONF_GET(b, override_replay);
	CONF_GET(b, speak_units);
	CONF_GET(b, say_deep_landing);
	CONF_GET(i, long_land_lim_abs);
	CONF_GET(d, long_land_lim_fract);
	CONF_GET(b, nd_alerts_enabled);
	CONF_GET(i, nd_alert_filter);
	CONF_GET(b, nd_alert_overlay_enabled);
	CONF_GET(b, nd_alert_overlay_force);
	CONF_GET(i, nd_alert_timeout);
	CONF_GET(b, debug_graphical);
	if (conf_get_str(conf, "nd_alert_overlay_font", &str)) {
		strlcpy(cfg->nd_alert_overlay_font, str,
		    sizeof (cfg->nd_alert_overlay_font));
	}
	CONF_GET(i, nd_alert_overlay_font_size);
#undef	CONF_GET

	for (int i = 0; i < NUM_MONITORS; i++) {
#if	ACF_TYPE == FF_A320_ACF_TYPE
		if (i == ON_RWY_FLAP_MON)
			continue;
#endif	/* ACF_TYPE == FF_A320_ACF_TYPE */
		if (conf_get_b(conf, monitor_conf_keys[i],
		    &cfg->monitors[i])) {
			int l = strlen(monitor_conf_keys[i]) + 6;
			char buf[l];
			snprintf(buf, l, "raas_%s", monitor_conf_keys[i]);
			(void) conf_get_b(conf, buf,
			    &cfg->monitors[i]);
		}
	}

	if (!conf_get_b(conf, "openal_shared", &cfg->openal_shared))
		cfg->openal_shared = B_FALSE;

	if (conf_get_str(conf, "gpws_prio_dr", &str))
		strlcpy(cfg->GPWS_priority_dataref, str,
		    sizeof (cfg->GPWS_priority_dataref));
	if (conf_get_str(conf, "gpws_inop_dr", &str))
		strlcpy(cfg->GPWS_inop_dataref, str,
		    sizeof (cfg->GPWS_inop_dataref));
}

static void
process_conf(xraas_state_t *state, conf_t *conf)
{
	apply_conf_to_config(&state->config, conf);
	snd_sys_set_shared(state->config.openal_shared);

#define	CONF_GET_DEBUG(value) \
	conf_get_i(conf, "debug_" #value, &xraas_debug_config.value)
	CONF_GET_DEBUG(all);
	CONF_GET_DEBUG(altimeter);
	CONF_GET_DEBUG(ann_state);
	CONF_GET_DEBUG(apch_cfg_chk);
	CONF_GET_DEBUG(config);
	CONF_GET_DEBUG(dbg_gui);
	CONF_GET_DEBUG(flt_state);
	CONF_GET_DEBUG(fs);
	CONF_GET_DEBUG(nd_alert);
	CONF_GET_DEBUG(pwr_state);
	CONF_GET_DEBUG(rwy_key);
	CONF_GET_DEBUG(snd);
	CONF_GET_DEBUG(startup);
	CONF_GET_DEBUG(tile);
	CONF_GET_DEBUG(wav);
	CONF_GET_DEBUG(adc);
	CONF_GET_DEBUG(ff_a320);
#undef	CONF_GET_DEBUG
}

/*
 * Loads a config file at path `cfgname' if it exists. If the file doesn't
 * exist, this function just returns true. If the config file contains errors,
 * this function shows an init message and returns false, otherwise it returns
 * true.
 */
#ifndef	XRAAS_IS_EMBEDDED 
static bool_t
load_config(xraas_state_t *state, const char *dirname)
{
	char *cfgname = mkpathname(dirname, "X-RAAS.cfg", NULL);
	bool_t result = load_config_by_file( state, cfgname, CONFIG_TARGET_GLOBAL);

	free(cfgname);
	return (result);
}
#endif

static bool_t
load_config_by_file(xraas_state_t *state, const char *cfgname, conf_target_t target)
{
	FILE *cfg_f = fopen(cfgname, "r");

	if (cfg_f != NULL) {
		conf_t *conf;
		int errline;

		dbg_log(config, 1, "loading config file: %s", cfgname);
		if ((conf = conf_read(cfg_f, &errline)) == NULL) {
			log_init_msg(B_TRUE, INIT_ERR_MSG_TIMEOUT, "5",
			    "Configuration", "X-RAAS startup error: syntax "
			    "error on line %d in config file:\n%s\n"
			    "Please correct this and then hit Plugins "
			    "-> Admin, Disable & Enable X-RAAS.", errline,
			    cfgname);
			fclose(cfg_f);
			return (B_FALSE);
		}
		process_conf(state, conf);
		state->config.cfg_type = target;	
		conf_free(conf);
		fclose(cfg_f);
	}
	return (B_TRUE);
}

/*
 * Loads the global and aircraft-specific X-RAAS config files.
 */
bool_t
load_configs(xraas_state_t *state)
{
	reset_state(state);
	/* order is important here, first load the global one */
	state->config.cfg_type = -1; // by default if not found

#ifndef	XRAAS_IS_EMBEDDED
	if (!load_config(state, xraas_prefsdir))
		{
			goto load_config_error;
		}
#endif	/* !XRAAS_IS_EMBEDDED */
	if (!load_config_by_file(state, xraas_cfg_acf_fullpath, CONFIG_TARGET_AIRCRAFT))
		{
			goto load_config_error;
		}
	if (!load_config_by_file(state, xraas_cfg_liv_fullpath, CONFIG_TARGET_LIVERY))
		{
			goto load_config_error;
		}
		if (state->config.cfg_type == -1) {
			state->config.cfg_type = CONFIG_TARGET_GLOBAL;
		}; // by default if not found
	
	return (B_TRUE);
load_config_error:
	state->config.cfg_type = -1;
	return(B_FALSE);
}

static bool_t
preview_apply_file(xraas_state_config_t *cfg, const char *cfgname,
    conf_target_t target, bool_t apply, bool_t *out_exists)
{
	if (out_exists != NULL)
		*out_exists = B_FALSE;
	if (cfgname == NULL || cfgname[0] == '\0')
		return (B_TRUE);

	FILE *fp = fopen(cfgname, "r");
	if (fp == NULL)
		return (B_TRUE);

	if (out_exists != NULL)
		*out_exists = B_TRUE;

	if (apply) {
		int errline = 0;
		conf_t *conf = conf_read(fp, &errline);
		if (conf == NULL) {
			fclose(fp);
			return (B_FALSE);
		}
		apply_conf_to_config(cfg, conf);
		cfg->cfg_type = target;
		conf_free(conf);
	}
	fclose(fp);
	return (B_TRUE);
}

bool_t
xraas_preview_config_stack(xraas_state_config_t *out_cfg,
    bool_t include_global, bool_t include_aircraft, bool_t include_livery,
    bool_t *out_has_global, bool_t *out_has_aircraft, bool_t *out_has_livery)
{
	bool_t ok = B_TRUE;

	ASSERT(out_cfg != NULL);
	init_default_config(out_cfg);
	out_cfg->cfg_type = -1;

#ifndef	XRAAS_IS_EMBEDDED
	{
		char *glob_path = mkpathname(xraas_prefsdir, "X-RAAS.cfg", NULL);
		if (!preview_apply_file(out_cfg, glob_path, CONFIG_TARGET_GLOBAL,
		    include_global, out_has_global))
			ok = B_FALSE;
		free(glob_path);
	}
#else
	UNUSED(include_global);
	if (out_has_global != NULL)
		*out_has_global = B_FALSE;
#endif
	if (!preview_apply_file(out_cfg, xraas_cfg_acf_fullpath,
	    CONFIG_TARGET_AIRCRAFT, include_aircraft, out_has_aircraft))
		ok = B_FALSE;
	if (!preview_apply_file(out_cfg, xraas_cfg_liv_fullpath,
	    CONFIG_TARGET_LIVERY, include_livery, out_has_livery))
		ok = B_FALSE;

	if (out_cfg->cfg_type == -1)
		out_cfg->cfg_type = CONFIG_TARGET_GLOBAL;
	return (ok);
}
