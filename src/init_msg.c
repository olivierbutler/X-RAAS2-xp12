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

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <acfutils/assert.h>
#include <acfutils/helpers.h>
#include <acfutils/log.h>

#include "toast_overlay.h"
#include "xraas2.h"

#include "init_msg.h"

static bool_t inited = B_FALSE;

static void
man_ref(char **str, size_t *cap, const char *section, const char *section_name)
{
	append_format(str, cap,
	    "\nFor more information, please refer to the X-RAAS "
	    "user manual in docs%cmanual.pdf, section %s \"%s\".", DIRSEP,
	    section, section_name);
}

static xraas_toast_severity_t
classify_init_msg_severity(const char *msg, const char *man_sect)
{
	if (msg != NULL) {
		if (strstr(msg, "FATAL") != NULL ||
		    strstr(msg, "Error") != NULL ||
		    strstr(msg, "Cannot") != NULL ||
		    strstr(msg, "failed") != NULL) {
			return (XRAAS_TOAST_ERROR);
		}
		if (strstr(msg, "CAUTION") != NULL ||
		    strstr(msg, "auto-inhibit") != NULL ||
		    strstr(msg, "auto-disabled") != NULL ||
		    man_sect != NULL) {
			return (XRAAS_TOAST_WARNING);
		}
		if (strstr(msg, "active") != NULL ||
		    strstr(msg, "Feet") != NULL ||
		    strstr(msg, "Meters") != NULL ||
		    strstr(msg, "initialized") != NULL) {
			return (XRAAS_TOAST_SUCCESS);
		}
	}
	return (XRAAS_TOAST_INFO);
}

/*
 * Logs an initialization/status message to Log.txt and optionally displays it
 * via ImgToastWindow (native Vulkan/Metal Panel Graphics on XP 12.4.4+,
 * automatic OpenGL fallback on older simulators -- zero raw OpenGL here).
 */
void
log_init_msg(bool_t display, int timeout, const char *man_sect,
    const char *man_sect_name, const char *fmt, ...)
{
	va_list ap;
	int len;
	char *msg;

	va_start(ap, fmt);
	len = vsnprintf(NULL, 0, fmt, ap);
	va_end(ap);

	msg = calloc(1, len + 1);

	va_start(ap, fmt);
	vsnprintf(msg, len + 1, fmt, ap);
	va_end(ap);

	if (man_sect != NULL) {
		size_t sz = len + 1;
		man_ref(&msg, &sz, man_sect, man_sect_name);
	}

	logMsg("%s", msg);

	if (display) {
		xraas_toast_severity_t sev =
		    classify_init_msg_severity(msg, man_sect);
		/*
		 * Keep user-visible init/save/reload confirmations at priority >= 10
		 * so an active lower/demo alert toast never suppresses them via
		 * ToastManager's priority gating.
		 */
		const int prio = (sev == XRAAS_TOAST_ERROR) ? 12 :
		    (sev == XRAAS_TOAST_WARNING ? 11 : 10);
		const float dur = (timeout > 0) ? (float)timeout : 6.0f;

		toast_overlay_post(
		    "X-RAAS " XRAAS2_VERSION,
		    msg,
		    sev,
		    prio,
		    dur,
		    B_FALSE,
		    "Click to open Configuration  --  <icon close /> Dismiss  --  Drag anywhere to move",
		    "xraas_init_msg",
		    B_TRUE);
	}

	free(msg);
}

bool_t
init_msg_sys_init(void)
{
	ASSERT(!inited);
	inited = B_TRUE;
	return (B_TRUE);
}

void
init_msg_sys_fini(void)
{
	if (!inited)
		return;
	toast_overlay_clear();
	inited = B_FALSE;
}
