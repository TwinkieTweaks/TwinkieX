#if TMNEXT || TMU || ESWC
[Setting category="LOD"
	name="Override level of detail distance scale"]
bool Setting_LOD = false;

[Setting category="LOD"
	name="Level of detail distance scale"
	description="Scales the distance at which model LODs respond to: a higher multiplier uses low-poly LODs more quickly."
	if="Setting_LOD"
	step=0.1]
float Setting_LODScale = 1.0f;

float g_originalLod = 1.0f;
bool g_lodApplied = false;

void LevelOfDetail()
{
	auto display = GetSystemConfig().Display;
	if (display is null) {
		return;
	}

	if (Setting_LOD) {
		if (!g_lodApplied) {
			g_lodApplied = true;
			g_originalLod = display.GeomLodScaleZ;
		}
		Setting_LODScale = Math::Clamp(Setting_LODScale, 0.0f, 100.0f);
		display.GeomLodScaleZ = Setting_LODScale;
	} else if (g_lodApplied) {
		RestoreLevelOfDetail();
	}
}

void RestoreLevelOfDetail()
{
	if (g_lodApplied && GetSystemConfig().Display !is null) {
		GetSystemConfig().Display.GeomLodScaleZ = g_originalLod;
	}
	g_lodApplied = false;
}
#endif
