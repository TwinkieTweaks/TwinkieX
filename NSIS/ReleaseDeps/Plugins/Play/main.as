// Play parameters sent to play functions that need it. Contains the requested
// map ID and the query parameters specified in the URL.
class PlayParams
{
	string m_id;
	array<string> m_parts;
	QueryMap m_query;
}

// Returns true if the given string looks like a number.
bool IsNumber(const string &in str)
{
	return Regex::IsMatch(str, "^\\d+$");
}

// Helper function to print an error to log and show a UI notification with an
// error style. Should match Openplanet's own error notification styling.
//
// NOTE: We should consider moving this function to the Controls plugin so that
//       the same consistent style can be re-used by every plugin without having
//       to copy the same code everywhere. If you want to copy this function to
//       your plugin, please consider contributing to the Controls dependency
//       as well.
void ShowError(const string &in message)
{
	error("Unable to play map: " + message);
	UI::ShowNotification("\\$f33" + Icons::TimesCircle + "\\$z Unable to play map", message, vec4(0.27f, 0, 0, 1));
}

void OnProtocolUrl(const string &in path)
{
	//TODO: Don't allow a new task to start while another task is still ongoing

#if TMNEXT
	// Don't do anything when the user is in an editor so they don't lose their
	// work
	//
	// NOTE: We could easily call CGameCtnEditorCommon::QuitFromScript_OnOk here
	//       to exit out of the editor, but we would probably want to have a way
	//       for the user to confirm that's actually what they wanted to do, which
	//       means a whole asynchronous dialog confirmation flow. Might be a bit
	//       complex right now, so just show a message instead. At some point we
	//       could implement it nicely in the Controls plugin.
	if (GetApp().Editor !is null) {
		ShowError("Not handling Play URL because you are currently in the editor. Please make sure you save your work first!");
		return;
	}
#endif

	PlayParams params;
	array<string> parts;

	int queryIndex = path.IndexOf("?");
	if (queryIndex != -1) {
		params.m_query = Net::ParseUrlEncodedForm(path.SubStr(queryIndex + 1));
		parts = path.SubStr(0, queryIndex).Split("/");
	} else {
		parts = path.Split("/");
	}

	if (parts[0] == "") {
		ShowError("Improperly formatted URL");

	} else if (parts.Length == 1) {
		params.m_id = parts[0];
		PlayImplicit(params);

	} else if (parts.Length >= 2) {
		params.m_id = parts[1];
		for (uint i = 2; i < parts.Length; i++) {
			params.m_parts.InsertLast(parts[i]);
		}
		PlayExplicit(parts[0], params);
	}
}

// Play the given map using a heuristic on the ID parameter to determine the
// source of the map.
void PlayImplicit(const PlayParams &in params)
{
	// If this is a number, we can assume it's probably a ManiaExchange ID
	if (Setting_MapSource_Mx && IsNumber(params.m_id)) {
		PlayExplicit("mx", params);
		return;
	}

	// Anything else is unknown and should throw an error
	ShowError("Unknown implicit map source for ID \"" + params.m_id + "\"");
}

// Play the given map from an explicit source and parameters.
void PlayExplicit(const string &in source, const PlayParams &in params)
{
	if (Setting_MapSource_Mx && source == "mx") {
		startnew(PlayMxAsync, params);
		return;
	}

	ShowError("Unknown explicit map source \"" + source + "\"");
}

#if TMNEXT
// Play a map directly from the given URL and map type.
void Play(const string &in url, const string &in mapType)
{
	if (!EditorAccess::IsAllowed()) {
		ShowError("Your account does not have access to playing arbitrary maps.");
		return;
	}

	auto modePath = GetModePathForMapType(mapType);
	if (modePath == "") {
		ShowError("This game has no game mode for \"" + mapType + "\" maps.");
		return;
	}

	// We have to exit the playground first before we can do anything else
	ExitPlaygroundAsync();

	auto app = cast<CGameManiaPlanet>(GetApp());
	while (app.ManiaTitleControlScriptAPI is null || !app.ManiaTitleControlScriptAPI.IsReady) {
		yield();
	}
	app.ManiaTitleControlScriptAPI.PlayMap(url, modePath, "");
}

// Exits the current playground asynchronously.
void ExitPlaygroundAsync()
{
	auto app = cast<CGameManiaPlanet>(GetApp());

	// If an in-game menu is displayed, we'll need to close it to avoid locking up
	// when calling BackToMainMenu
	if (app.ManiaPlanetScriptAPI.ActiveContext_InGameMenuDisplayed) {
		app.CurrentPlayground.Interface.ManialinkScriptHandler.CloseInGameMenu(
			CGameScriptHandlerPlaygroundInterface::EInGameMenuResult::Resume);
	}

	// Exit playground to get ready to load another map, and wait to make sure it
	// has been exited
	app.BackToMainMenu();
	while (app.CurrentPlayground !is null) {
		yield();
	}
}

// Returns the gamemode to pass to PlayMap() for the given map type. The map
// type is expected to be in a format like "TrackMania\TM_Race".
string GetModePathForMapType(const string &in mapType)
{
	if (mapType == "TrackMania\\TM_Race") { return "TrackMania/TM_PlayMap_Local"; }

	error("Unknown mode path for map type \"" + mapType + "\"");
	return "";
}
#else
void Play(const string &in url)
{
	if (cast<CTrackMania>(GetApp()).Challenge !is null && !InSoloRace()) {
		ShowError("Go back to the menus first. Only a solo race is left automatically.");
		return;
	}
	if (!ExitRaceAsync()) {
		ShowError("The game didn't go back to its menus.");
		return;
	}
	TwinkieX::Utils::PlayMapFromUrl(url);
}
#endif
