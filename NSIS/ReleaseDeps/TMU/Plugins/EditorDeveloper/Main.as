[Setting name="Disable edge camera movement"]
bool Setting_DisableEdgeCamera = true;

PatternPatch@ g_patchDisableScroll;

void OnSettingsChanged()
{
	if (g_patchDisableScroll !is null) {
		bool inEditor = cast<CTrackManiaEditorCatalog>(cast<CTrackMania>(GetApp()).Editor) !is null;
		g_patchDisableScroll.SetApplied(inEditor && Setting_DisableEdgeCamera);
	}
}

void OnDestroyed()
{
	if (g_patchDisableScroll !is null) {
		g_patchDisableScroll.SetApplied(false);
	}
}

void Main()
{
	@g_patchDisableScroll = PatternPatch(
		"83 EC 3C D9 EE",
		"C2 0C 00"
	);

	bool hadEditor = false;
	while (true) {
		bool hasEditor = cast<CTrackManiaEditorCatalog>(cast<CTrackMania>(GetApp()).Editor) !is null;
		if (hasEditor != hadEditor) {
			hadEditor = hasEditor;
			OnSettingsChanged();
		}
		yield();
	}
}
