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
 * CDDL HEADER END
 */

#ifndef _XRAAS_TOAST_OVERLAY_H_
#define _XRAAS_TOAST_OVERLAY_H_

#include <acfutils/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
	XRAAS_TOAST_INFO = 0,
	XRAAS_TOAST_SUCCESS = 1,
	XRAAS_TOAST_WARNING = 2,
	XRAAS_TOAST_ERROR = 3
} xraas_toast_severity_t;

void toast_overlay_post(const char *title, const char *body,
    xraas_toast_severity_t severity, int priority, float duration_sec,
    bool_t use_markdown, const char *action_hint, const char *dedupe_key,
    bool_t open_settings_on_click);
void toast_overlay_clear(void);
void toast_overlay_fini(void);

#ifdef __cplusplus
}
#endif

#endif /* _XRAAS_TOAST_OVERLAY_H_ */
