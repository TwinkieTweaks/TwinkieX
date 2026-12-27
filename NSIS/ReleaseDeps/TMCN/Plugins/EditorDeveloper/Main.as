[Setting name="Disable edge camera movement"]
bool Setting_DisableEdgeCamera = true;

[Setting name="Show Nadeo developer tools"]
bool Setting_NadeoDeveloperTools = false;

[Setting name="Show offzone button"]
bool Setting_OffzoneButton = true;

PatternPatch@ g_patchEnableOffzone;

CControlBase@ g_frameLightTools;

void RenderMenu()
{
	if (g_frameLightTools !is null && UI::MenuItem("\\$cf9" + Icons::Sun + "\\$z Show light tools bar", "", g_frameLightTools.IsVisible)) {
		g_frameLightTools.IsVisible = !g_frameLightTools.IsVisible;
	}
}

CGameCtnEditorFree@ GetEditor()
{
	return cast<CGameCtnEditorFree>(GetApp().Editor);
}

CControlBase@ FindControl(CControlContainer@ container, const string &in id)
{
	for (uint i = 0; i < container.Childs.Length; i++) {
		auto child = container.Childs[i];
		if (child.IdName == id) {
			return child;
		}

		auto childContainer = cast<CControlContainer>(child);
		if (childContainer !is null) {
			CControlBase@ ret = FindControl(childContainer, id);
			if (ret !is null) {
				return ret;
			}
		}
	}
	return null;
}

void OnEditorOpened()
{
	auto editor = GetEditor();
	if (editor.EditorInterface is null || editor.EditorInterface.InterfaceScene is null || editor.EditorInterface.InterfaceScene.Mobils.Length == 0) {
		return;
	}
	auto root = cast<CControlContainer>(editor.EditorInterface.InterfaceScene.Mobils[0]);
	if (root is null) {
		return;
	}

	// Nadeo's developer tools
	if (Setting_NadeoDeveloperTools) {
		auto frameDeveloperTools = cast<CControlContainer>(FindControl(root, "FrameDeveloperTools"));
		if (frameDeveloperTools !is null) {
			frameDeveloperTools.Show();

			for (uint i = 0; i < frameDeveloperTools.Childs.Length; i++) {
				frameDeveloperTools.Childs[i].Show();
			}
		}
	}

	// Offzone
	if (Setting_OffzoneButton) {
		auto frameEditTools = cast<CControlContainer>(FindControl(root, "FrameEditTools"));
		if (frameEditTools !is null) {
			auto buttonOffZone = FindControl(frameEditTools, "ButtonOffZone");
			if (buttonOffZone !is null) {
				buttonOffZone.Show();

				try {
					g_patchEnableOffzone.Apply();
				} catch {
					warn("Unable to find offzone patch!");
				}
			}
		}
	}

	// Light tools
	@g_frameLightTools = FindControl(root, "FrameLightTools");
}

void OnEditorClosed()
{
	if (g_patchEnableOffzone !is null && g_patchEnableOffzone.IsApplied()) {
		g_patchEnableOffzone.Revert();
	}

	@g_frameLightTools = null;
}

void OnDestroyed()
{
	OnEditorClosed();
}

void Main()
{
	@g_patchEnableOffzone = PatternPatch(
		"0F 84 ?? ?? ?? ?? 4C 8D 45 ?? BA 13",
		"90 90 90 90 90 90"
	);

	bool hadEditor = false;
	while (true) {
		auto editor = GetEditor();

		bool hasEditorNow = editor !is null;
		if (!hadEditor && hasEditorNow) {
			OnEditorOpened();
		} else if (hadEditor && !hasEditorNow) {
			OnEditorClosed();
		}
		hadEditor = hasEditorNow;

		if (editor !is null && editor.OrbitalCameraControl !is null) {
			if (Setting_DisableEdgeCamera) {
				editor.OrbitalCameraControl.m_ParamScrollAreaStart = 1.1f;
				editor.OrbitalCameraControl.m_ParamScrollAreaMax = 1.1f;
			} else {
				editor.OrbitalCameraControl.m_ParamScrollAreaStart = 0.7f;
				editor.OrbitalCameraControl.m_ParamScrollAreaMax = 0.98f;
			}
		}

		yield();
	}
}
