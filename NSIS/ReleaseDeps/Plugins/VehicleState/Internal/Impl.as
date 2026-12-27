#if TMNEXT
namespace VehicleState
{
	CSmPlayer@ GetViewingPlayer()
	{
		auto playground = GetApp().CurrentPlayground;
		if (playground is null || playground.GameTerminals.Length != 1) {
			return null;
		}
		return cast<CSmPlayer>(playground.GameTerminals[0].GUIPlayer);
	}

	CSceneVehicleVis@ ViewingPlayerVis()
	{
		auto app = GetApp();

		auto sceneVis = app.GameScene;
		if (sceneVis is null) {
			return null;
		}
		CSceneVehicleVis@ vis = null;

		auto player = GetViewingPlayer();
		if (player !is null) {
			@vis = VehicleState::GetVis(sceneVis, player);
		} else {
			@vis = VehicleState::GetSingularVis(sceneVis);
		}

		return vis;
	}

	CSceneVehicleVisState@ ViewingPlayerState()
	{
		auto app = GetApp();
		auto vis = ViewingPlayerVis();
		if (vis is null) {
			return null;
		}

		uint entityId = VehicleState::GetEntityId(vis);
		if ((entityId & 0xFF000000) == 0x04000000) {
			// If the entity ID has this mask, then we are either watching a replay, or placing
			// down the car in the editor. So, we will check if we are currently in the editor,
			// and stop if we are.
			if (cast<CGameCtnEditorFree>(app.Editor) !is null) {
				return null;
			}
		}

		return vis.AsyncState;
	}
}
#endif
