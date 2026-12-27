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

#include "toast_overlay.h"
#include "manual_window.h"
#include "xp_img_window.h"
#include "contrib/ImgToastWindow.h"
#include "contrib/ImgWindowPrefs.h"

#include <memory>
#include <string>

// Defined in gui.cpp -- reveals the X-RAAS Configuration window when a toast
// body is clicked (Consume action).
extern void gui_show_setup_window(void);

namespace {

std::unique_ptr<ImgToastWindow> gToastWindow;

ImgToastWindow *EnsureToastWindow()
{
	if (!XPImgWindowInit()) {
		return nullptr;
	}
	if (!gToastWindow) {
		ImGuiContext *prevCtx = ImGui::GetCurrentContext();
		gToastWindow = std::make_unique<ImgToastWindow>(
		    "X-RAAS2 Alerts", WindowAnchor::TopCenter());
		gToastWindow->SetScreenAnchor(WindowAnchor::TopCenter(), 20, 14);
		gToastWindow->SetAvoidTopMenuBar(true);
		gToastWindow->SetAllowRightDragMove(true);
		gToastWindow->SetAllowLeftDragHandle(true);
		gToastWindow->SetVrPersistentIdle(true);

		ImGui::ToastConfig &cfg = gToastWindow->GetConfig();
		cfg.max_visible = 3;
		cfg.min_width = 300.0f;
		cfg.max_width = 520.0f;
		cfg.fade_in_sec = 0.15f;
		cfg.fade_out_sec = 0.25f;
		cfg.force_opaque_backdrop = true;
		cfg.show_progress_bar = true;
		cfg.show_dismiss_button = true;
		cfg.allow_body_consume = true;

		// Persist user-dragged 2D toast placement across X-Plane sessions.
		xraas_ui_prefs().Bind("toast_alerts", *gToastWindow);
		ImGui::SetCurrentContext(prevCtx);
	}
	return gToastWindow.get();
}

ImGui::ToastSeverity ToImGeeSeverity(xraas_toast_severity_t sev)
{
	switch (sev) {
	case XRAAS_TOAST_SUCCESS:
		return ImGui::ToastSeverity::Success;
	case XRAAS_TOAST_WARNING:
		return ImGui::ToastSeverity::Warning;
	case XRAAS_TOAST_ERROR:
		return ImGui::ToastSeverity::Error;
	case XRAAS_TOAST_INFO:
	default:
		return ImGui::ToastSeverity::Info;
	}
}

} // namespace

extern "C" {

void toast_overlay_post(const char *title, const char *body,
    xraas_toast_severity_t severity, int priority, float duration_sec,
    bool_t use_markdown, const char *action_hint, const char *dedupe_key,
    bool_t open_settings_on_click)
{
	ImgToastWindow *win = EnsureToastWindow();
	if (!win) {
		return;
	}

	ImGui::ToastRequest req;
	if (title && title[0] != '\0') {
		req.title = title;
	}
	if (body && body[0] != '\0') {
		req.body = body;
	}
	req.severity = ToImGeeSeverity(severity);
	req.priority = priority;
	req.duration_sec = duration_sec;
	req.pause_on_hover = true;
	req.use_markdown = (use_markdown != B_FALSE);
	if (action_hint && action_hint[0] != '\0') {
		req.action_hint = action_hint;
	}
	if (dedupe_key && dedupe_key[0] != '\0') {
		req.dedupe_key = dedupe_key;
	}
	if (open_settings_on_click != B_FALSE) {
		req.on_click = []() {
			gui_show_setup_window();
		};
	}

	win->Post(std::move(req));
}

void toast_overlay_clear(void)
{
	if (gToastWindow) {
		gToastWindow->DismissAll();
	}
}

void toast_overlay_fini(void)
{
	xraas_ui_prefs_save_if_dirty();
	if (gToastWindow) {
		gToastWindow->DismissAll();
		gToastWindow.reset();
	}
}

} // extern "C"
