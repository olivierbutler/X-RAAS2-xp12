/*
 * CDDL HEADER START
 *
 * This file and its contents are subject to the terms of the
 * Common Development and Distribution License, Version 1.0 only
 * (the "License").  You may not use this file in compliance
 * with the License.
 *
 * You can obtain a copy of the license in the file COPYING
 * or http://www.opensource.org/licenses/CDDL-1.0.
 * See the License for the specific language governing permissions
 * and limitations under the License.
 *
 * CDDL HEADER END
 */

#ifndef _XRAAS_MANUAL_WINDOW_H_
#define _XRAAS_MANUAL_WINDOW_H_

#include <XPLMMenus.h>
#include <acfutils/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void manual_window_toggle_user_manual(void);
void manual_window_open_user_manual(const char *anchor);
void manual_window_request_user_manual_anchor(const char *anchor);
void manual_window_handle_user_manual_cmd(void);
void manual_window_toggle_avionics_guide(void);
void manual_window_open_avionics_guide(const char *anchor);
void manual_window_set_menu_items(XPLMMenuID menu, int user_manual_item,
    int avionics_guide_item);
void manual_window_fini(void);

#ifdef __cplusplus
}

class ImgWindowPrefs;
ImgWindowPrefs &xraas_ui_prefs(void);
void xraas_ui_prefs_save_if_dirty(void);
#endif

#endif /* _XRAAS_MANUAL_WINDOW_H_ */
