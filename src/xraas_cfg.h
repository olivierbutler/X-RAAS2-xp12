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

#ifndef	_XRAAS_CFG_H_
#define	_XRAAS_CFG_H_

#include <acfutils/conf.h>
#include "xraas2.h"

#ifdef	__cplusplus
extern "C" {
#endif

extern const char *const monitor_conf_keys[NUM_MONITORS];
bool_t load_configs(xraas_state_t *state);
bool_t xraas_preview_config_stack(xraas_state_config_t *out_cfg,
    bool_t include_global, bool_t include_aircraft, bool_t include_livery,
    bool_t *out_has_global, bool_t *out_has_aircraft, bool_t *out_has_livery);

#ifdef	__cplusplus
}
#endif

#endif	/* _XRAAS_CFG_H_ */
