#if !TMNEXT
namespace VehicleState
{
	CConstructionRace@ GetRace()
	{
		auto app = cast<CTrackMania>(GetApp());
		if (app is null) {
			return null;
		}
#if TM1
		if (app.Races is null) {
			return null;
		}
		for (uint i = 0; i < app.Races.Nods.Length; i++) {
			auto race = cast<CConstructionRace>(app.Races.Nods[i]);
			if (race !is null && race.Players.Length > 0 && race.Players[0] !is null) {
				return race;
			}
		}
		return null;
#else
		return app.CurrentRace;
#endif
	}

	bool IsCar(CSceneMobil@ mobil)
	{
		if (mobil is null || mobil.Item is null || mobil.Item.Corpuss.Length == 0) {
			return false;
		}
#if TMU
		return true;
#else
		return cast<CSceneToyVehicle>(mobil) !is null;
#endif
	}

	CSceneMobil@ GetViewingPlayer()
	{
		auto race = GetRace();
		if (race is null) {
			return null;
		}
#if TM1 || TMO
		if (race.Players.Length == 0 || race.Players[0] is null) {
			return null;
		}
		return race.Players[0].Mobil;
#else
		auto trackmaniaRace = cast<CTrackManiaRace>(race);
		if (trackmaniaRace is null) {
			return null;
		}
		return trackmaniaRace.LocalPlayerMobil;
#endif
	}

	// Get all vehicle vis states. Mostly used for debugging.
	array<CSceneVehicleVis@> GetAllVis(CScene@ sceneVis)
	{
		array<CSceneVehicleVis@> ret;

		auto race = GetRace();
		if (race is null) {
			return ret;
		}

		for (uint i = 0; i < race.Players.Length; i++) {
			auto player = race.Players[i];
			if (player is null || !IsCar(player.Mobil)) {
				continue;
			}
			if (sceneVis !is null && player.Mobil.Scene !is sceneVis) {
				continue;
			}
			ret.InsertLast(CSceneVehicleVis(player.Mobil, player, i + 1));
		}

		return ret;
	}

	// Get entity ID of the given vehicle vis.
	uint GetEntityId(CSceneVehicleVis@ vis)
	{
		return vis.EntityId;
	}

	// Get vehicle vis from a given player.
	CSceneVehicleVis@ GetVis(CScene@ sceneVis, CSceneMobil@ player)
	{
		if (!IsCar(player)) {
			return null;
		}
		auto all = GetAllVis(sceneVis);
		for (uint i = 0; i < all.Length; i++) {
			if (all[i].m_mobil is player) {
				return all[i];
			}
		}
		return CSceneVehicleVis(player);
	}

	// Get the vehicle vis with the given entity ID.
	CSceneVehicleVis@ GetVisFromId(CScene@ sceneVis, uint vehicleEntityId)
	{
		auto all = GetAllVis(sceneVis);
		for (uint i = 0; i < all.Length; i++) {
			if (vehicleEntityId == 0 || all[i].EntityId == vehicleEntityId) {
				return all[i];
			}
		}
		return null;
	}

	// Get the only existing vehicle vis state, if there is only one. Otherwise, this returns null.
	CSceneVehicleVis@ GetSingularVis(CScene@ sceneVis)
	{
		auto all = GetAllVis(sceneVis);
		if (all.Length != 1) {
			return null;
		}
		return all[0];
	}

	CSceneVehicleVis@ ViewingPlayerVis()
	{
		return GetVis(null, GetViewingPlayer());
	}

	CSceneVehicleVisState@ ViewingPlayerState()
	{
		auto vis = ViewingPlayerVis();
		if (vis is null) {
			return null;
		}
		return vis.AsyncState;
	}

	// Get RPM for vehicle vis.
	float GetRPM(CSceneVehicleVisState@ vis)
	{
		return vis.RPM;
	}

	// Get relative side speed for vehicle.
	float GetSideSpeed(CSceneVehicleVisState@ vis)
	{
		return vis.SideSpeed;
	}

	float GetWheelDirt(CSceneVehicleVisState@ vis, int w)
	{
		return 0;
	}

	// Get wheel falling state, and if in water. For w, use one of the following:
	//  0 = Front Left
	//  1 = Front Right
	//  2 = Rear Left
	//  3 = Rear Right
	FallingState GetWheelFalling(CSceneVehicleVisState@ vis, int w)
	{
		bool contact = false;
		switch (w) {
			case 0: contact = vis.FLGroundContact; break;
			case 1: contact = vis.FRGroundContact; break;
			case 2: contact = vis.RLGroundContact; break;
			case 3: contact = vis.RRGroundContact; break;
		}
		if (vis.IsInWater) {
			return contact ? FallingState::RestingWater : FallingState::FallingWater;
		}
		return contact ? FallingState::RestingGround : FallingState::FallingAir;
	}

	// Get the last turbo level that the vehicle touched. This will return the last level
	// even if the vehicle is not currently in contact with a turbo gate/surface.
	TurboLevel GetLastTurboLevel(CSceneVehicleVisState@ vis)
	{
		float boost = Math::Abs(vis.TurboBoost);
		if (boost == 0) {
			return TurboLevel::None;
		}
#if TM1
		return TurboLevel::Normal;
#else
#if TMU
		uint64 tunings = Dev::GetOffsetUint32(vis.m_mobil, CSceneVehicleVisOffsets::Tunings);
		if (tunings == 0) {
			return TurboLevel::Normal;
		}
		uint current = Dev::ReadUInt32(tunings + 0x24);
		if (current >= Dev::ReadUInt32(tunings + 0x14)) {
			return TurboLevel::Normal;
		}
		uint64 tuning = Dev::ReadUInt32(uint64(Dev::ReadUInt32(tunings + 0x18)) + current * 4);
		if (tuning == 0) {
			return TurboLevel::Normal;
		}
		float normalBoost = Dev::ReadFloat(tuning + 0xF0);
		float superBoost = Dev::ReadFloat(tuning + 0xF4);
#else
		auto tunings = vis.Car.Tunings;
		if (tunings is null) {
			return TurboLevel::Normal;
		}
		uint current = Dev::GetOffsetUint32(tunings, 0x20);
		if (current >= tunings.Tunings.Length || tunings.Tunings[current] is null) {
			return TurboLevel::Normal;
		}
		float normalBoost = tunings.Tunings[current].TurboBoost;
		float superBoost = tunings.Tunings[current].Turbo2Boost;
#endif
		return Math::Abs(boost - superBoost) < Math::Abs(boost - normalBoost) ? TurboLevel::Super : TurboLevel::Normal;
#endif
	}

	float GetReactorFinalTimer(CSceneVehicleVisState@ vis)
	{
		return 0;
	}

	int GetCruiseDisplaySpeed(CSceneVehicleVisState@ vis)
	{
		return 0;
	}

	// Get the current vehicle type.
	VehicleType GetVehicleType(CSceneVehicleVisState@ vis)
	{
		auto challenge = cast<CTrackMania>(GetApp()).Challenge;
		if (challenge is null) {
			return VehicleType::CarSport;
		}
		string name = challenge.VehicleName;
		if ((name == "" || name == "Unassigned") && challenge.Collection !is null) {
			name = challenge.Collection.VehicleName;
		}
		name = name.ToLower();
		if (name.Contains("snow") || name.Contains("alpine")) return VehicleType::CarSnow;
		if (name.Contains("rally")) return VehicleType::CarRally;
		if (name.Contains("american") || name.Contains("speed") || name.Contains("desert")) return VehicleType::CarDesert;
		if (name.Contains("sport") || name.Contains("island")) return VehicleType::CarIsland;
		if (name.Contains("bay")) return VehicleType::CarBay;
		if (name.Contains("coast")) return VehicleType::CarCoast;
		return VehicleType::CarSport;
	}
}
#endif
