[Setting category="Render distance"
	name="Enable render distance limit"]
bool Setting_ZClip = false;

[Setting category="Render distance"
	name="Render distance"
	if="Setting_ZClip"
	min=10 max=2500
	afterrender="Setting_RenderZClipDistanceBlocks"]
float Setting_ZClipDistance = 180;

void Setting_RenderZClipDistanceBlocks()
{
	int blocks = int(Math::Ceil(Setting_ZClipDistance / 32.0f));
	UI::TextDisabled(
		Math::Round(Setting_ZClipDistance) + " meters is approximately " +
		blocks + (blocks == 1 ? " block" : " blocks")
	);
}

#if TMNEXT
[Setting category="Render distance"
	name="Async rendering"
	if="Setting_ZClip"
	description="Enables the viewport's async rendering option. This allows the render distance limit to work when some UI is shown."]
#endif
bool Setting_ZClipAsyncRender = false;

float g_originalFarZ = 0;
float g_appliedFarZ = 0;

void LimitRenderDistance()
{
#if TMNEXT
	auto camera = Camera::GetCurrent();
#else
	auto camera = Camera::FindCurrent();
#endif
	if (camera is null) {
		return;
	}

	if (!Setting_ZClip) {
#if !TMNEXT
		if (g_appliedFarZ != 0 && camera.FarZ == g_appliedFarZ) {
			camera.FarZ = g_originalFarZ;
			g_appliedFarZ = 0;
		}
#endif
		return;
	}

	if (g_appliedFarZ == 0 || camera.FarZ != g_appliedFarZ) {
		g_originalFarZ = camera.FarZ;
	}
	camera.FarZ = Setting_ZClipDistance;
	g_appliedFarZ = camera.FarZ;

#if TMNEXT
	if (Setting_ZClipAsyncRender && GetApp().Editor is null) {
		cast<CVisionViewport>(GetApp().Viewport).AsyncRender = true;
	}
#endif
}
