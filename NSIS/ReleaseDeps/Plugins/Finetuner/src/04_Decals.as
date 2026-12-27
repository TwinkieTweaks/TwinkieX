#if TMNEXT
[Setting category="Decals"
	name="Override texture decals settings"
	description="Disabling the override will not take effect until the map is exited."]
bool Setting_Decals = false;

[Setting category="Decals"
	name="3D Decals"
	description="Decals utilized for 3D grass and bushes. Will only be applied after the map is exited."
	if="Setting_Decals"]
bool Setting_3dDecals = true;

void SetDecals()
{
	GetSystemConfig().Display.Decals_3D__TextureDecals_ = Setting_3dDecals;

}
#endif
