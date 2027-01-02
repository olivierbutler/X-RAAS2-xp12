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

#include "manual_window.h"
#include "xp_img_window.h"
#include "xraas2.h"
#include "contrib/ImgDocWindow.h"
#include "contrib/ImgWindowPrefs.h"

#include <acfutils/helpers.h>

#include <memory>
#include <string>

namespace {

std::unique_ptr<ImgWindowPrefs> g_ui_prefs;

std::string build_ui_prefs_path()
{
	if (xraas_prefsdir != nullptr && xraas_prefsdir[0] != '\0') {
		return std::string(xraas_prefsdir) + DIRSEP_S "X-RAAS-ui.prf";
	}
	return "Output/preferences/X-RAAS-ui.prf";
}

XPLMMenuID g_docs_menu = nullptr;
int g_user_manual_item = -1;
int g_avionics_guide_item = -1;

void sync_menu_check(int item_idx, bool visible)
{
	if (g_docs_menu != nullptr && item_idx >= 0) {
		XPLMCheckMenuItem(g_docs_menu, item_idx,
		    visible ? xplm_Menu_Checked : xplm_Menu_Unchecked);
	}
}

class XRaasDocWindow final : public ImgDocWindow {
public:
	XRaasDocWindow(const std::string &title, const std::string &mdRelPath,
	    const std::string &pdfRelPath, int *menuItemPtr)
	    : ImgDocWindow(title, 880, 700)
	    , mMenuItemPtr(menuItemPtr)
	{
		SetWindowResizingLimits(640, 480, 2400, 1800);
		SetFallbackMarkdown(
		    "# " + title + "\n\n"
		    "> [!WARNING]\n"
		    "> `" + mdRelPath + "` was not found inside the X-RAAS2 plugin folder.\n\n"
		    "Please make sure the complete `X-RAAS2/Documentation/` folder "
		    "(including Markdown guides, `images/`, and companion PDFs) is installed.\n");
		LoadMarkdownFile(mdRelPath);
		SetCompanionPdfPath(pdfRelPath);
		SetAutoReloadOnDiskChange(true);

		// Never trap X-Plane cockpit hotkeys on passive clicks inside documentation.
		SetCaptureKeyboardOnMouseFocus(false);
		auto &cfg = GetViewerConfig();
		cfg.showSearchButton = true;
		cfg.enableSearchShortcut = false;

		// Clear visual hierarchy: H1/H2 underlined, H3/H4 clean bold subheaders without rules.
		if (const ImGui::MarkdownConfig *defMd = ImGui::GetDefaultMarkdownConfig()) {
			mMdConfig = *defMd;
		}
		mMdConfig.headingFormats[0].separator   = true;
		mMdConfig.headingFormats[0].scale       = 1.80f;
		mMdConfig.headingFormats[0].spaceBefore = 2.0f;
		mMdConfig.headingFormats[0].spaceAfter  = 4.0f;

		mMdConfig.headingFormats[1].separator   = true;
		mMdConfig.headingFormats[1].scale       = 1.36f;
		mMdConfig.headingFormats[1].spaceBefore = 10.0f;
		mMdConfig.headingFormats[1].spaceAfter  = 4.0f;

		mMdConfig.headingFormats[2].separator   = false;
		mMdConfig.headingFormats[2].scale       = 1.12f;
		mMdConfig.headingFormats[2].spaceBefore = 6.0f;
		mMdConfig.headingFormats[2].spaceAfter  = 1.0f;

		mMdConfig.headingFormats[3].separator   = false;
		mMdConfig.headingFormats[3].scale       = 1.02f;
		mMdConfig.headingFormats[3].spaceBefore = 4.0f;
		mMdConfig.headingFormats[3].spaceAfter  = 0.0f;
		cfg.markdownConfig = &mMdConfig;

		SetTransparentHud(true);
		SetWindowOpacity(0.92f);
		SetTheme(static_cast<int>(ImGui::DocumentViewerTheme_Charcoal));
	}

protected:
	void onDocumentClosed() override
	{
		if (mMenuItemPtr != nullptr) {
			sync_menu_check(*mMenuItemPtr, false);
		}
		xraas_ui_prefs_save_if_dirty();
	}

private:
	ImGui::MarkdownConfig mMdConfig;
	int *mMenuItemPtr = nullptr;
};

std::unique_ptr<XRaasDocWindow> g_user_manual_win;
std::unique_ptr<XRaasDocWindow> g_avionics_guide_win;

std::string resolve_doc_rel_path(const char *primaryRel, const char *legacyRel)
{
	if (xraas_plugindir != nullptr && xraas_plugindir[0] != '\0') {
		char *p = mkpathname(xraas_plugindir, primaryRel, NULL);
		const bool exists = (p != nullptr && file_exists(p, nullptr));
		free(p);
		if (exists) {
			return primaryRel;
		}
		if (legacyRel != nullptr && legacyRel[0] != '\0') {
			char *lp = mkpathname(xraas_plugindir, legacyRel, NULL);
			const bool lexists = (lp != nullptr && file_exists(lp, nullptr));
			free(lp);
			if (lexists) {
				return legacyRel;
			}
		}
	}
	return primaryRel;
}

XRaasDocWindow *ensure_user_manual()
{
	if (!g_user_manual_win) {
		if (!XPImgWindowInit()) {
			return nullptr;
		}
		g_user_manual_win = std::make_unique<XRaasDocWindow>(
		    "X-RAAS 2.8 User Manual",
		    resolve_doc_rel_path("Documentation/md/UserManual.md",
		                         "Documentation/X-RAAS2_User_Manual.md"),
		    resolve_doc_rel_path("Documentation/UserManual.pdf",
		                         "Documentation/X-RAAS2_User_Manual.pdf"),
		    &g_user_manual_item);
		xraas_ui_prefs().Bind("user_manual", *g_user_manual_win);
	}
	return g_user_manual_win.get();
}

XRaasDocWindow *ensure_avionics_guide()
{
	if (!g_avionics_guide_win) {
		if (!XPImgWindowInit()) {
			return nullptr;
		}
		g_avionics_guide_win = std::make_unique<XRaasDocWindow>(
		    "X-RAAS 2 Avionics Integration Guide",
		    resolve_doc_rel_path("Documentation/md/AvionicsIntegrationGuide.md",
		                         "Documentation/AvionicsIntegrationGuide.md"),
		    "Documentation/AvionicsIntegrationGuide.pdf",
		    &g_avionics_guide_item);
		xraas_ui_prefs().Bind("avionics_guide", *g_avionics_guide_win);
	}
	return g_avionics_guide_win.get();
}

} // namespace

ImgWindowPrefs &xraas_ui_prefs(void)
{
	if (!g_ui_prefs) {
		g_ui_prefs = std::make_unique<ImgWindowPrefs>(
		    build_ui_prefs_path(), true);
	}
	return *g_ui_prefs;
}

void xraas_ui_prefs_save_if_dirty(void)
{
	if (g_ui_prefs) {
		g_ui_prefs->SaveIfDirty();
	}
}

extern "C" {

void manual_window_open_user_manual(const char *anchor)
{
	XRaasDocWindow *win = ensure_user_manual();
	if (!win) {
		return;
	}
	win->SetVisible(true);
	win->BringWindowToFront();
	if (anchor != nullptr && anchor[0] != '\0') {
		win->JumpToAnchor(anchor);
	}
	sync_menu_check(g_user_manual_item, true);
}

void manual_window_toggle_user_manual(void)
{
	if (g_user_manual_win && g_user_manual_win->GetVisible()) {
		g_user_manual_win->SetVisible(false);
		sync_menu_check(g_user_manual_item, false);
		xraas_ui_prefs_save_if_dirty();
		return;
	}
	manual_window_open_user_manual(nullptr);
}

void manual_window_open_avionics_guide(const char *anchor)
{
	XRaasDocWindow *win = ensure_avionics_guide();
	if (!win) {
		return;
	}
	win->SetVisible(true);
	win->BringWindowToFront();
	if (anchor != nullptr && anchor[0] != '\0') {
		win->JumpToAnchor(anchor);
	}
	sync_menu_check(g_avionics_guide_item, true);
}

void manual_window_toggle_avionics_guide(void)
{
	if (g_avionics_guide_win && g_avionics_guide_win->GetVisible()) {
		g_avionics_guide_win->SetVisible(false);
		sync_menu_check(g_avionics_guide_item, false);
		xraas_ui_prefs_save_if_dirty();
		return;
	}
	manual_window_open_avionics_guide(nullptr);
}

void manual_window_set_menu_items(XPLMMenuID menu, int user_manual_item,
    int avionics_guide_item)
{
	g_docs_menu = menu;
	g_user_manual_item = user_manual_item;
	g_avionics_guide_item = avionics_guide_item;
	sync_menu_check(g_user_manual_item,
	    g_user_manual_win && g_user_manual_win->GetVisible());
	sync_menu_check(g_avionics_guide_item,
	    g_avionics_guide_win && g_avionics_guide_win->GetVisible());
}

void manual_window_fini(void)
{
	g_docs_menu = nullptr;
	g_user_manual_item = -1;
	g_avionics_guide_item = -1;
	xraas_ui_prefs_save_if_dirty();
	g_user_manual_win.reset();
	g_avionics_guide_win.reset();
	g_ui_prefs.reset();
}

} // extern "C"
