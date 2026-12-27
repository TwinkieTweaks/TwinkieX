#if !TMNEXT
#if TM1
const uint O_PlayMode = 0x138, O_RaceResult = 0x40, O_EditorResult = 0x24;
const uint PlayMode_Campaign = 1, PlayMode_Solo = 2;
const uint RaceResult_Stopped = 1, RaceResult_Quit = 2, EditorResult_Quit = 9;
#elif TMO || TMS
const uint O_PlayMode = 0x2a0, O_RaceResult = 0x14;
const uint PlayMode_Campaign = 1, PlayMode_Solo = 3;
const uint RaceResult_Stopped = 1, RaceResult_Quit = 10;
#elif ESWC
const uint O_PlayMode = 0x2e8, O_RaceResult = 0x14;
const uint PlayMode_Campaign = 1, PlayMode_Solo = 3;
const uint RaceResult_Stopped = 1, RaceResult_Quit = 11;
#elif TMU
const uint O_PlayMode = 0x2d0, O_RaceResult = 0x14, O_DialogFrame = 0x34c, O_FrameId = 0x18;
const uint PlayMode_Campaign = 1, PlayMode_Solo = 3;
const uint RaceResult_Stopped = 1, RaceResult_Quit = 15;
#else
const uint O_PlayMode = 0, O_RaceResult = 0;
const uint PlayMode_Campaign = 0, PlayMode_Solo = 0;
const uint RaceResult_Stopped = 0, RaceResult_Quit = 0;
#endif

bool InMenus()
{
	auto app = cast<CTrackMania>(GetApp());
	return app.MenuManager !is null && app.Challenge is null && app.Editor is null && app.ActiveMenus.Length > 0;
}

bool InSoloRace()
{
	auto app = cast<CTrackMania>(GetApp());
	uint mode = Dev::GetOffsetUint32(app, O_PlayMode);
	return app.Challenge !is null && (mode == PlayMode_Solo || mode == PlayMode_Campaign);
}

CMwNod@ GetRace()
{
#if TM1
	return cast<CTrackMania>(GetApp()).Race;
#else
	return cast<CTrackMania>(GetApp()).CurrentRace;
#endif
}

bool IsChoosingOpponent()
{
#if TMU
	uint frame = Dev::GetOffsetUint32(cast<CTrackMania>(GetApp()).MenuManager, O_DialogFrame);
	return frame != 0 && MwId(Dev::ReadUInt32(frame + O_FrameId)).GetName() == "FrameDialogQuickChooseGhostOpponents";
#else
	return false;
#endif
}

void QuitRaceStep()
{
	auto app = cast<CTrackMania>(GetApp());
	auto race = GetRace();
	if (race is null || app.MenuManager is null) return;

	uint result = Dev::GetOffsetUint32(race, O_RaceResult);
	bool menuOpen = app.ActiveMenus.Length > 0;

#if TM1
	if (result == RaceResult_Quit) {
		if (app.Editor is null) return;
		uint editorResult = Dev::GetOffsetUint32(app.Editor, O_EditorResult);
		if (editorResult == 0) Dev::SetOffset(app.Editor, O_EditorResult, EditorResult_Quit);
		else if (editorResult == EditorResult_Quit && menuOpen && app.BasicDialogs !is null) app.BasicDialogs.AskYesNo_Yes();
		return;
	}
	bool driving = result <= RaceResult_Stopped;
#else
	bool driving = result == 0;
#endif

	if (menuOpen) {
		if (result == RaceResult_Quit || (result == RaceResult_Stopped && !IsChoosingOpponent())) app.MenuManager.DialogChallengeResult_OnQuit();
		return;
	}
	if (driving) Dev::SetOffset(race, O_RaceResult, RaceResult_Quit);
}

bool ExitRaceAsync()
{
	uint64 start = Time::Now;
	uint64 menusSince = Time::Now;
	while (Time::Now - menusSince < 500) {
		if (!InMenus()) {
			menusSince = Time::Now;
			if (InSoloRace()) QuitRaceStep();
			if (Time::Now - start > 15000) return false;
		}
		yield();
	}
	return true;
}
#endif
