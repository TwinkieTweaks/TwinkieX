namespace VehicleState
{
	shared enum FallingState {
		FallingAir = 0,
		FallingWater = 2,
		RestingGround = 4,
		RestingWater = 6,
		GlidingGround = 8
	}

	shared enum TurboLevel {
		None,
		Normal,
		Super,
		RouletteNormal,
		RouletteSuper,
		RouletteUltra
	}

	shared enum VehicleType {
		CharacterPilot,
		CarSport,  // stadium
		CarSnow,
		CarRally,
		CarDesert
#if !TMNEXT
		, CarIsland,
		CarBay,
		CarCoast
#endif
	}
}

#if !TMNEXT
shared enum EPlugSurfaceMaterialId
{
	Concrete,
	Pavement,
	Grass,
	Ice,
	Metal,
	Sand,
	Dirt,
	Turbo_Deprecated,
	DirtRoad,
	Rubber,
	SlidingRubber,
	Test,
	Rock,
	Water,
	Wood,
	Danger,
	Asphalt,
	WetDirtRoad,
	WetAsphalt,
	WetPavement,
	WetGrass,
	Snow,
	ResonantMetal,
	GolfBall,
	GolfWall,
	GolfGround,
	Turbo2_Deprecated,
	Bumper_Deprecated,
	NotCollidable,
	FreeWheeling_Deprecated,
	TurboRoulette_Deprecated,
	WallJump,
	MetalTrans,
	Stone,
	Player,
	Trunk,
	TechLaser,
	SlidingWood,
	PlayerOnly,
	Tech,
	TechArmor,
	TechSafe,
	OffZone,
	Bullet,
	TechHook,
	TechGround,
	TechWall,
	TechArrow,
	TechHook2,
	Forest,
	Wheat,
	TechTarget,
	PavementStair,
	TechTeleport,
	Energy,
	TechMagnetic,
	TurboTechMagnetic_Deprecated,
	Turbo2TechMagnetic_Deprecated,
	TurboWood_Deprecated,
	Turbo2Wood_Deprecated,
	FreeWheelingTechMagnetic_Deprecated,
	FreeWheelingWood_Deprecated,
	TechSuperMagnetic,
	TechNucleus,
	TechMagneticAccel,
	MetalFence,
	TechGravityChange,
	TechGravityReset,
	RubberBand,
	Gravel,
	Hack_NoGrip_Deprecated,
	Bumper2_Deprecated,
	NoSteering_Deprecated,
	NoBrakes_Deprecated,
	RoadIce,
	RoadSynthetic,
	Green,
	Free1,
	Free2,
	Free3,
	XXX_Null
}

shared enum ESceneVehicleVisReactorBoostLvl
{
	None,
	Lvl1,
	Lvl2
}

shared enum ESceneVehicleVisReactorBoostType
{
	None,
	Up,
	Down,
	UpAndDown
}

shared enum CSceneVehicleVisOffsets
{
#if TM1
	Turbo = 0x1E4,
	WheelCount = 0x18C,
	WheelList = 0x190,
	WheelSize = 0x290,
	WheelDamperLen = 0x278,
	WheelRotSpeed = 0xAC,
	WheelContact = 0xB0,
	WheelMaterial = 0xB4,
	WheelSlip = 0xB8,
	WheelRot = 0xD8,
	WheelSteerAngle = 0xDC
#elif TMO || TMS
	Turbo = 0x368,
	Water = 0x35C,
	WheelCount = 0x310,
	WheelList = 0x314,
	WheelSize = 0x2F4,
	WheelDamperLen = 0x2DC,
	WheelRotSpeed = 0xAC,
	WheelContact = 0xB0,
	WheelMaterial = 0xB4,
	WheelSlip = 0xB8,
	WheelRot = 0xD8,
	WheelSteerAngle = 0xDC
#elif ESWC
	Turbo = 0x390,
	Water = 0x384,
	WheelCount = 0xD0,
	WheelList = 0xD4,
	WheelSize = 0x2F8,
	WheelDamperLen = 0xB4,
	WheelRotSpeed = 0x120,
	WheelContact = 0x124,
	WheelMaterial = 0x128,
	WheelSlip = 0x12C,
	WheelRot = 0x14C,
	WheelSteerAngle = 0x150
#elif TMU
	InputGas = 0x50,
	InputBrake = 0x54,
	InputSteer = 0x58,
	Tunings = 0x64,
	RPM = 0x5A0,
	Gear = 0x5B4,
	Turbo = 0x5D4,
	FreeWheeling = 0x5E0,
	Water = 0x5C8,
	WheelCount = 0x2F4,
	WheelList = 0x2F8,
	WheelSize = 0x2F8,
	WheelDamperLen = 0xB4,
	WheelRotSpeed = 0x120,
	WheelContact = 0x124,
	WheelMaterial = 0x128,
	WheelSlip = 0x12C,
	WheelRot = 0x14C,
	WheelSteerAngle = 0x150
#endif
}

shared class CSceneVehicleVisState
{
	CSceneMobil@ m_mobil;
	CConstructionPlayer@ m_player;

	CSceneVehicleVisState(CSceneMobil@ mobil, CConstructionPlayer@ player = null)
	{
		@m_mobil = mobil;
		@m_player = player;
	}

	bool IsValid() { return m_mobil !is null && m_mobil.Item !is null && m_mobil.Item.Corpuss.Length > 0; }

	uint64 GetWheel(uint index)
	{
		if (!IsValid() || index >= Dev::GetOffsetUint32(m_mobil, CSceneVehicleVisOffsets::WheelCount)) return 0;
		uint64 wheels = Dev::GetOffsetUint32(m_mobil, CSceneVehicleVisOffsets::WheelList);
		return wheels == 0 ? 0 : wheels + index * CSceneVehicleVisOffsets::WheelSize;
	}

	float GetWheelFloat(uint index, uint offset) { uint64 wheel = GetWheel(index); return wheel == 0 ? 0.0f : Dev::ReadFloat(wheel + offset); }
	bool  GetWheelFlag(uint index, uint offset)  { uint64 wheel = GetWheel(index); return wheel != 0 && Dev::ReadUInt32(wheel + offset) != 0; }

	EPlugSurfaceMaterialId GetWheelMaterial(uint index)
	{
		uint64 wheel = GetWheel(index);
		if (wheel == 0 || Dev::ReadUInt32(wheel + CSceneVehicleVisOffsets::WheelContact) == 0) return EPlugSurfaceMaterialId::XXX_Null;
		return EPlugSurfaceMaterialId(Dev::ReadUInt16(wheel + CSceneVehicleVisOffsets::WheelMaterial));
	}

	iso4 get_Location() { if (!IsValid()) return iso4();             return m_mobil.Item.Corpuss[0].Location; }
	vec3 get_Left()     { if (!IsValid()) return vec3(); iso4 loc = Location; return vec3(loc.xx, loc.yx, loc.zx); }
	vec3 get_Up()       { if (!IsValid()) return vec3(); iso4 loc = Location; return vec3(loc.xy, loc.yy, loc.zy); }
	vec3 get_Dir()      { if (!IsValid()) return vec3(); iso4 loc = Location; return vec3(loc.xz, loc.yz, loc.zz); }
	vec3 get_Position() { if (!IsValid()) return vec3(); iso4 loc = Location; return vec3(loc.tx, loc.ty, loc.tz); }
	vec3 get_LocalVel() { if (!IsValid()) return vec3();             return m_mobil.Item.LinearSpeed; }
	vec3 get_WorldVel() { vec3 vel = LocalVel;                       return Left * vel.x + Up * vel.y + Dir * vel.z; }
	vec3 get_WorldCarUp() { return Up; }

	float get_FrontSpeed() { return LocalVel.z; }
	float get_SideSpeed()  { return LocalVel.x; }

#if TMU
	float get_InputSteer()      { if (!IsValid()) return 0.0f;  return Dev::GetOffsetFloat(m_mobil, CSceneVehicleVisOffsets::InputSteer); }
	float get_InputGasPedal()   { if (!IsValid()) return 0.0f;  return Dev::GetOffsetFloat(m_mobil, CSceneVehicleVisOffsets::InputGas); }
	float get_InputBrakePedal() { if (!IsValid()) return 0.0f;  return Dev::GetOffsetFloat(m_mobil, CSceneVehicleVisOffsets::InputBrake); }
	uint  get_CurGear()         { if (!IsValid()) return 0;     return Dev::GetOffsetUint32(m_mobil, CSceneVehicleVisOffsets::Gear); }
	float get_RPM()             { if (!IsValid()) return 0.0f;  return Dev::GetOffsetFloat(m_mobil, CSceneVehicleVisOffsets::RPM); }
	bool  get_EngineOn()        { if (!IsValid()) return false; return Dev::GetOffsetUint32(m_mobil, CSceneVehicleVisOffsets::FreeWheeling) == 0; }
#else
	CSceneToyVehicle@ get_Car() { return cast<CSceneToyVehicle>(m_mobil); }

	float get_InputSteer()      { if (Car is null) return 0.0f;  return Car.InputSteer; }
	float get_InputGasPedal()   { if (Car is null) return 0.0f;  return Car.InputGas; }
	float get_InputBrakePedal() { if (Car is null) return 0.0f;  return Car.InputBrake; }
	uint  get_CurGear()         { if (Car is null) return 0;     return uint(Math::Max(Car.CurGear, 0)); }
	float get_RPM()             { if (Car is null) return 0.0f;  return Car.CurRPM; }
	bool  get_EngineOn()        { return Car !is null; }
#endif
	bool  get_InputIsBraking() { return InputBrakePedal > 0.0f; }
	float get_InputVertical()  { return 0.0f; }

	bool  get_IsTurbo()   { if (!IsValid()) return false; return Dev::GetOffsetUint32(m_mobil, CSceneVehicleVisOffsets::Turbo) != 0; }
	float get_TurboTime() { if (!IsTurbo) return 0.0f;    return Dev::GetOffsetFloat(m_mobil, CSceneVehicleVisOffsets::Turbo + 0x4); }
	float get_TurboBoost() { if (!IsValid()) return 0.0f; return Dev::GetOffsetFloat(m_mobil, CSceneVehicleVisOffsets::Turbo + 0x8); }

#if TM1
	bool get_IsInWater() { return false; }
#else
	bool get_IsInWater() { if (!IsValid()) return false; return Dev::GetOffsetUint32(m_mobil, CSceneVehicleVisOffsets::Water) != 0; }
#endif

	uint get_RaceStartTime()
	{
#if TM1
		auto app = cast<CTrackMania>(GetApp());
		if (app is null || app.Races is null) return 0;
		for (uint i = 0; i < app.Races.Nods.Length; i++) {
			auto race = cast<CTrackManiaRace>(app.Races.Nods[i]);
			if (race !is null) return race.StartTime;
		}
		return 0;
#else
		if (m_player is null) return 0;
		auto info = cast<CTrackManiaPlayerInfo>(m_player.PlayerInfo);
		return info is null ? 0 : info.RaceStartTime;
#endif
	}

	bool get_IsGroundContact() { return FLGroundContact || FRGroundContact || RRGroundContact || RLGroundContact; }
	bool get_IsTopContact()    { return false; }

	float get_GroundDist()         { return 0.0f; }
	float get_SimulationTimeCoef() { return 1.0f; }
	float get_BulletTimeNormed()   { return 0.0f; }
	float get_AirBrakeNormed()     { return 0.0f; }
	float get_SpoilerOpenNormed()  { return 0.0f; }
	float get_WingsOpenNormed()    { return 0.0f; }

	ESceneVehicleVisReactorBoostLvl  get_ReactorBoostLvl()  { return ESceneVehicleVisReactorBoostLvl::None; }
	ESceneVehicleVisReactorBoostType get_ReactorBoostType() { return ESceneVehicleVisReactorBoostType::None; }
	vec3 get_ReactorAirControl()   { return vec3(); }
	bool get_ReactorInputsX()      { return false; }
	bool get_IsReactorGroundMode() { return false; }

	float get_FLDamperLen()     { return GetWheelFloat(0, CSceneVehicleVisOffsets::WheelDamperLen); }
	float get_FLWheelRot()      { return GetWheelFloat(0, CSceneVehicleVisOffsets::WheelRot); }
	float get_FLWheelRotSpeed() { return GetWheelFloat(0, CSceneVehicleVisOffsets::WheelRotSpeed); }
	float get_FLSteerAngle()    { return GetWheelFloat(0, CSceneVehicleVisOffsets::WheelSteerAngle); }
	float get_FLSlipCoef()      { return GetWheelFlag(0, CSceneVehicleVisOffsets::WheelSlip) ? 1.0f : 0.0f; }
	bool  get_FLGroundContact() { return GetWheelFlag(0, CSceneVehicleVisOffsets::WheelContact); }
	float get_FLIcing01()          { return 0.0f; }
	float get_FLTireWear01()       { return 0.0f; }
	float get_FLBreakNormedCoef()  { return 0.0f; }
	EPlugSurfaceMaterialId get_FLGroundContactMaterial() { return GetWheelMaterial(0); }

	float get_FRDamperLen()     { return GetWheelFloat(1, CSceneVehicleVisOffsets::WheelDamperLen); }
	float get_FRWheelRot()      { return GetWheelFloat(1, CSceneVehicleVisOffsets::WheelRot); }
	float get_FRWheelRotSpeed() { return GetWheelFloat(1, CSceneVehicleVisOffsets::WheelRotSpeed); }
	float get_FRSteerAngle()    { return GetWheelFloat(1, CSceneVehicleVisOffsets::WheelSteerAngle); }
	float get_FRSlipCoef()      { return GetWheelFlag(1, CSceneVehicleVisOffsets::WheelSlip) ? 1.0f : 0.0f; }
	bool  get_FRGroundContact() { return GetWheelFlag(1, CSceneVehicleVisOffsets::WheelContact); }
	float get_FRIcing01()          { return 0.0f; }
	float get_FRTireWear01()       { return 0.0f; }
	float get_FRBreakNormedCoef()  { return 0.0f; }
	EPlugSurfaceMaterialId get_FRGroundContactMaterial() { return GetWheelMaterial(1); }

	float get_RRDamperLen()     { return GetWheelFloat(2, CSceneVehicleVisOffsets::WheelDamperLen); }
	float get_RRWheelRot()      { return GetWheelFloat(2, CSceneVehicleVisOffsets::WheelRot); }
	float get_RRWheelRotSpeed() { return GetWheelFloat(2, CSceneVehicleVisOffsets::WheelRotSpeed); }
	float get_RRSteerAngle()    { return GetWheelFloat(2, CSceneVehicleVisOffsets::WheelSteerAngle); }
	float get_RRSlipCoef()      { return GetWheelFlag(2, CSceneVehicleVisOffsets::WheelSlip) ? 1.0f : 0.0f; }
	bool  get_RRGroundContact() { return GetWheelFlag(2, CSceneVehicleVisOffsets::WheelContact); }
	float get_RRIcing01()          { return 0.0f; }
	float get_RRTireWear01()       { return 0.0f; }
	float get_RRBreakNormedCoef()  { return 0.0f; }
	EPlugSurfaceMaterialId get_RRGroundContactMaterial() { return GetWheelMaterial(2); }

	float get_RLDamperLen()     { return GetWheelFloat(3, CSceneVehicleVisOffsets::WheelDamperLen); }
	float get_RLWheelRot()      { return GetWheelFloat(3, CSceneVehicleVisOffsets::WheelRot); }
	float get_RLWheelRotSpeed() { return GetWheelFloat(3, CSceneVehicleVisOffsets::WheelRotSpeed); }
	float get_RLSteerAngle()    { return GetWheelFloat(3, CSceneVehicleVisOffsets::WheelSteerAngle); }
	float get_RLSlipCoef()      { return GetWheelFlag(3, CSceneVehicleVisOffsets::WheelSlip) ? 1.0f : 0.0f; }
	bool  get_RLGroundContact() { return GetWheelFlag(3, CSceneVehicleVisOffsets::WheelContact); }
	float get_RLIcing01()          { return 0.0f; }
	float get_RLTireWear01()       { return 0.0f; }
	float get_RLBreakNormedCoef()  { return 0.0f; }
	EPlugSurfaceMaterialId get_RLGroundContactMaterial() { return GetWheelMaterial(3); }
}

shared class CSceneVehicleVis
{
	CSceneMobil@ m_mobil;
	uint EntityId = 0;

	CSceneVehicleVisState@ AsyncState;

	CSceneVehicleVis(CSceneMobil@ mobil, CConstructionPlayer@ player = null, uint entityId = 0)
	{
		@m_mobil = mobil;
		EntityId = entityId;
		@AsyncState = CSceneVehicleVisState(mobil, player);
	}

	float get_Turbo() { return AsyncState.TurboTime; }
}
#endif
