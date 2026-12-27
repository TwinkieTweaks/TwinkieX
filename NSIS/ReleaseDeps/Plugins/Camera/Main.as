CHmsCamera@ g_currentCamera = null;

mat4 g_projection = mat4::Identity();
vec3 g_position = vec3();

vec2 g_displayPos;
vec2 g_displaySize;

#if !TMNEXT
bool IsSceneCamera(CHmsCamera@ camera)
{
#if TM1
	return camera.IsEnable;
#else
	return camera.UseViewDependantRendering;
#endif
}
#endif

CHmsCamera@ FindCurrentCamera()
{
	auto viewport = GetApp().Viewport;
	if (viewport is null) {
		return null;
	}
	for (int i = int(viewport.Cameras.Length) - 1; i >= 0; i--) {
		auto camera = viewport.Cameras[i];
#if TMNEXT
		if (camera.m_IsOverlay3d) {
			continue;
		}
#else
		if (camera.NearZ >= 100.0f || !IsSceneCamera(camera)) {
			continue;
		}
#endif
		return camera;
	}
	return null;
}

void RenderEarly()
{
	@g_currentCamera = FindCurrentCamera();
	if (g_currentCamera !is null) {
#if TM1
		iso4 camLoc = g_currentCamera.NextLocation;
		float camFov = g_currentCamera.FovY;
#else
		iso4 camLoc = g_currentCamera.Location;
		float camFov = g_currentCamera.Fov;
#endif
		float camNearZ = g_currentCamera.NearZ;
		float camFarZ = g_currentCamera.FarZ;
#if TMNEXT
		float camAspect = g_currentCamera.Width_Height;
#else
		float camAspect = g_currentCamera.RatioXY;
#endif

		mat4 projection = mat4::Perspective(camFov, camAspect, camNearZ, camFarZ);
		mat4 translation = mat4::Translate(vec3(camLoc.tx, camLoc.ty, camLoc.tz));
		mat4 rotation = mat4::Inverse(mat4::Inverse(translation) * mat4(camLoc));

		g_projection = projection * mat4::Inverse(translation * rotation);
		g_position = vec3(camLoc.tx, camLoc.ty, camLoc.tz);

		vec2 topLeft = 1 - (g_currentCamera.DrawRectMax + 1) / 2;
		vec2 bottomRight = 1 - (g_currentCamera.DrawRectMin + 1) / 2;
		g_displaySize = Display::GetSize();
		g_displayPos = topLeft * g_displaySize;
		g_displaySize *= bottomRight - topLeft;
	}
}
