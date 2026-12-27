CTrackMania@ g_app;

bool g_updateQueued = false;

Discord::User@ g_joinRequest;

NotifyInt g_statusMode = -1;
NotifyInt g_inServerTimeStart;

#if TMNEXT
const string ApplicationId = "1520334169883017348";
const string GameName = "TrackmaniaChina";
#elif TM1
const string ApplicationId = "1520353467095449681";
const string GameName = "TrackMania (2003)";
#elif TMO
const string ApplicationId = "1520334569847521390";
const string GameName = "TrackMania Original";
#elif TMS
const string ApplicationId = "1520352680260931645";
const string GameName = "TrackMania Sunrise";
#elif ESWC
const string ApplicationId = "1520353733261656134";
const string GameName = "TrackMania Nations ESWC";
#else
const string ApplicationId = "1535605022023225425";
const string GameName = "TrackMania United";
#endif

#if TMNEXT
CGameCtnChallenge@ GetCurrentMap()
{
	return g_app.RootMap;
}

string GetMapName(CGameCtnChallenge@ challenge)
{
	return Text::StripFormatCodes(challenge.MapName);
}

CGameCtnNetServerInfo@ GetServerInfo()
{
	return cast<CGameCtnNetServerInfo>(g_app.Network.ServerInfo);
}

string GetServerLogin(CGameCtnNetServerInfo@ serverInfo)
{
	return serverInfo.ServerLogin;
}
#else
CConstructionChallenge@ GetCurrentMap()
{
	return g_app.Challenge;
}

string GetMapName(CConstructionChallenge@ challenge)
{
	string name = challenge.ChallengeName;
	return Text::StripFormatCodes(name);
}

CConstructionNetworkServerInfo@ GetServerInfo()
{
	if (g_app.Network is null) {
		return null;
	}
	return cast<CConstructionNetworkServerInfo>(g_app.Network.ServerInfo);
}

string GetServerLogin(CConstructionNetworkServerInfo@ serverInfo)
{
#if TM1
	return serverInfo.ServerName;
#else
	return serverInfo.ServerHostName;
#endif
}

CConstructionRace@ GetCurrentRace()
{
#if TM1
	return g_app.Race;
#else
	return g_app.CurrentRace;
#endif
}
#endif

void OnDisabled()
{
	Discord::Shutdown();
}

void OnSettingsChanged()
{
	g_updateQueued = true;
}

string Nth(int n)
{
	switch (n % 100) {
		case 11:
		case 12:
		case 13: return n + "th";
	}

	switch (n % 10) {
		case 1: return n + "st";
		case 2: return n + "nd";
		case 3: return n + "rd";
	}

	return n + "th";
}

int GetSecondsForTime(string _time)
{
	if (_time == "") {
		return 0;
	}

	_time = Text::StripFormatCodes(_time);
	auto parse = _time.Split(":");

	int hours = 0;
	int minutes = 0;
	int seconds = 0;

	if (parse.Length == 3) {
		hours = Text::ParseInt(parse[0]);
		minutes = Text::ParseInt(parse[1]);
		seconds = Text::ParseInt(parse[2]);
	} else if (parse.Length == 2) {
		minutes = Text::ParseInt(parse[0]);
		seconds = Text::ParseInt(parse[1]);
	} else if (parse.Length == 1) {
		seconds = Text::ParseInt(parse[0]);
	}

	return (hours * 3600) + (minutes * 60) + seconds;
}

Discord::Status GetGameStatus()
{
	Discord::Status status;
	status.LargeImageText = GameName;
	return status;
}

bool IsSpectating()
{
#if TM1
	return false;
#else
	if (g_app.Network is null) {
		return false;
	}

	return g_app.Network.Spectator;
#endif
}

int GetServerPosition()
{
#if TMU
	auto network = cast<CTrackManiaNetwork>(g_app.Network);
	if (network !is null && network.PlayerInfo !is null) {
		return int(network.PlayerInfo.CurrentRaceRank);
	}
#endif

	return 0;
}

int GetSecondsLeft()
{
#if TMNEXT
	if (g_app.CurrentPlayground is null || g_app.Network.ClientManiaAppPlayground is null) {
		return 0;
	}

	auto layers = g_app.Network.ClientManiaAppPlayground.UILayers;
	for (uint i = 0; i < layers.Length; i++) {
		auto page = layers[i].LocalPage;
		if (page is null || page.MainFrame is null || page.MainFrame.Controls.Length == 0) {
			continue;
		}
		auto pageFrame = cast<CGameManialinkFrame>(page.MainFrame.Controls[0]);
		if (pageFrame is null || pageFrame.Controls.Length != 1) {
			continue;
		}
		if (pageFrame.Controls[0].ControlId != "Race_Countdown") {
			continue;
		}
		auto labelCountdown = cast<CGameManialinkLabel>(pageFrame.GetFirstChild("label-countdown"));
		if (labelCountdown is null) {
			continue;
		}
		return GetSecondsForTime(labelCountdown.Value);
	}
#elif TMO || TMS || ESWC
	auto race = cast<CTrackManiaRace>(GetCurrentRace());
	if (race !is null && int(race.TimeCountDown) > 0) {
		return int(race.TimeCountDown) / 1000;
	}
#endif

	return 0;
}

void SetStatus_Menu()
{
	Discord::Status status = GetGameStatus();
	status.State = "In menu";
	Discord::SetStatus(status);
}

#if TMNEXT
void SetStatus_Editor(CGameEditorBase@ editorBase, CGameCtnEditor@ editor)
{
	Discord::Status status = GetGameStatus();

	if (editor !is null) {
		if (Setting_DisplayLevelNameEditor) {
			auto currentMap = GetCurrentMap();
			if (currentMap !is null) {
				status.Details = GetMapName(currentMap);
			}
		}
		status.State = "Editing map";

		if (cast<CGameEditorMediaTracker>(editor) !is null || cast<CGameCtnMediaTracker>(editor) !is null) {
			status.State = "In Mediatracker";
		}

		if (cast<CGameEditorItem>(editor) !is null) { status.State = "In item editor"; }
		if (cast<CGameEditorMesh>(editor) !is null) { status.State = "In mesh editor"; }
		if (cast<CGameEditorModule>(editor) !is null) { status.State = "In module editor"; }
		if (cast<CGameEditorEditor>(editor) !is null) { status.State = "In editor editor"; }
	} else if (editorBase !is null) {
		if (cast<CGameEditorManialink>(editorBase) !is null) { status.State = "In interface designer"; }
		if (cast<CGameEditorAnimSet>(editorBase) !is null) { status.State = "In animation set editor"; }
	}

	Discord::SetStatus(status);
}
#else
void SetStatus_Editor()
{
	Discord::Status status = GetGameStatus();
	auto currentMap = GetCurrentMap();
	if (Setting_DisplayLevelNameEditor && currentMap !is null) {
		status.Details = GetMapName(currentMap);
	}
	status.State = "Editing map";
	Discord::SetStatus(status);
}
#endif

void SetStatus_Solo()
{
	Discord::Status status = GetGameStatus();
	auto challenge = GetCurrentMap();
	if (Setting_DisplayLevelNameSolo && challenge !is null) {
		status.Details = GetMapName(challenge);
	}
	status.State = "Playing solo";
	Discord::SetStatus(status);
}

void SetStatus_Server()
{
	auto serverInfo = GetServerInfo();
	auto challenge = GetCurrentMap();

#if TMNEXT
	int numPlayers = 0;
	int maxPlayers = 0;
	if (g_app.ChatManagerScript !is null) {
		numPlayers = g_app.ChatManagerScript.CurrentServerPlayerCount - 1;
		maxPlayers = g_app.ChatManagerScript.CurrentServerPlayerCountMax;
	}
#else
	int numPlayers = int(serverInfo.PlayerCount);
	int maxPlayers = int(serverInfo.MaxPlayerCount);
#endif

	int position = GetServerPosition();
	int secondsLeft = GetSecondsLeft();
	bool spectating = IsSpectating();

	Discord::Status status = GetGameStatus();
	if (spectating) {
		status.Details = "Spectating | ";
	} else if (position > 0) {
		status.Details = Nth(position) + " | ";
	}

	if (challenge !is null && Setting_DisplayLevelNameOnline) {
		status.Details += GetMapName(challenge);
	} else {
		status.Details += "In server";
	}

	if (Setting_DisplayServerInfoOnline) {
		string serverName = serverInfo.ServerName;
		status.State = Text::StripFormatCodes(serverName);

		string serverLogin = GetServerLogin(serverInfo);
		status.PartyId = serverLogin;

#if TMNEXT
		if (g_app.LoadedManiaTitle !is null) {
			string serverLink = serverLogin + "@" + g_app.LoadedManiaTitle.IdName;
			status.JoinSecret = serverLink;
			status.SpectateSecret = "spec|" + serverLink;
		}
#endif

		if (maxPlayers > 0) {
			status.PartySize = numPlayers;
			status.PartyMax = maxPlayers;
		}
	}

	if (secondsLeft > 0) {
		status.StartTimestamp = g_inServerTimeStart;
		status.EndTimestamp = Time::Stamp + secondsLeft;
	}

	Discord::SetStatus(status);
}

void SetStatus()
{
	if (g_statusMode == 0) {
		SetStatus_Server();
	} else if (g_statusMode == 1) {
#if TMNEXT
		SetStatus_Editor(g_app.EditorBase, g_app.Editor);
#else
		SetStatus_Editor();
#endif
	} else if (g_statusMode == 2) {
		SetStatus_Solo();
	} else if (g_statusMode == 3) {
		SetStatus_Menu();
	}
}

bool IsEditing()
{
#if TMNEXT
	return g_app.Editor !is null;
#else
	return cast<CTrackManiaEditorCatalog>(g_app.Editor) !is null;
#endif
}

bool IsPlaying()
{
#if TMNEXT
	return GetCurrentMap() !is null;
#else
	return GetCurrentMap() !is null && GetCurrentRace() !is null;
#endif
}

#if TMNEXT
void JoinThread()
{
	while (g_app.ManiaTitles.Length == 0) {
		yield();
	}

	sleep(2000);

	while (true) {
		string joinVerb = "qjoin";
		string joinUrl = "";

		string joinSecret = Discord::GetQueuedJoin();
		if (joinSecret != "") {
			joinUrl = joinSecret;
		} else {
			string spectateSecret = Discord::GetQueuedSpectate();
			if (spectateSecret != "") {
				auto parse = spectateSecret.Split("|", 2);
				if (parse.Length == 2 && parse[0] == "spec") {
					joinVerb = "qspectate";
					joinUrl = parse[1];
				}
			}
		}

		if (joinUrl != "") {
			print("Joining " + joinUrl);
			g_app.ManiaPlanetScriptAPI.OpenLink("#" + joinVerb + "=" + joinUrl, CGameManiaPlanetScriptAPI::ELinkType::ManialinkBrowser);
		}

		if (Discord::GetNumJoinRequests() > 0 && g_joinRequest is null) {
			if (Setting_IgnoreJoinRequests) {
				while (true) {
					auto request = Discord::GetQueuedJoinRequest();
					if (request is null) {
						break;
					}
					Discord::Respond(request.ID, Discord::Response::Ignore);
					print("Automatically ignored a Discord join request from " + request.Name);
				}
			} else {
				@g_joinRequest = Discord::GetQueuedJoinRequest();

				UI::ShowNotification("\\$78d" + Icons::Discord + "\\$z Discord Invite", "\\$ff7" + g_joinRequest.Name + "\\$z wants to join. Open the overlay to accept or reject!");

				auto dialog = Dialogs::Question(g_joinRequest.Name + " is asking to join. Do you want them to join you?", function() {
					print("Responding to " + g_joinRequest.Name + " with YES");
					Discord::Respond(g_joinRequest.ID, Discord::Response::Yes);
					@g_joinRequest = null;
				}, function() {
					print("Responding to " + g_joinRequest.Name + " with NO");
					Discord::Respond(g_joinRequest.ID, Discord::Response::No);
					@g_joinRequest = null;
				});

				dialog.AddButton("Ignore", function() {
					print("Responding to " + g_joinRequest.Name + " with IGNORE");
					Discord::Respond(g_joinRequest.ID, Discord::Response::Ignore);
					@g_joinRequest = null;
				});

				dialog.AddCheckbox("Always ignore join requests in the future", function(checked) {
					Setting_IgnoreJoinRequests = checked;
				});

				dialog.m_title = "Join request";
			}
		}

		yield();
	}
}
#endif

void RenderInterface()
{
	Dialogs::RenderInterface();
}

void Main()
{
	@g_app = cast<CTrackMania>(GetApp());

	print("Initializing Discord...");
	Discord::Initialize(ApplicationId);

	while (!Discord::IsReady()) {
		yield();
	}

	auto user = Discord::GetUser();
	print("Discord is ready: " + user.Name + " (ID " + user.ID + ")");

#if TMNEXT
	startnew(JoinThread);
#else
	while (g_app.CurrentProfile is null) {
		yield();
	}
#endif

	NotifyNod inServerChallenge;
	NotifyInt inServerPlayerCount;
	NotifyInt inServerPosition;
	NotifyBool inServerSpectating;
	NotifyString inMapUid;
	NotifyString inServerLogin;

	while (true) {
		auto serverInfo = GetServerInfo();
		auto currentMap = GetCurrentMap();

		if (serverInfo !is null && GetServerLogin(serverInfo) != "") {
			g_statusMode = 0;
		} else if (IsEditing()) {
			g_statusMode = 1;
		} else if (IsPlaying()) {
			g_statusMode = 2;
		} else {
			g_statusMode = 3;
		}

		if (g_statusMode == 0) {
			inServerLogin = GetServerLogin(serverInfo);

			if (inServerChallenge != currentMap) {
				g_inServerTimeStart = Time::Stamp;
				inServerChallenge = currentMap;
			}

#if TMNEXT
			inServerPlayerCount = int(g_app.Network.PlayerInfos.Length) - 1;
#else
			inServerPlayerCount = int(serverInfo.PlayerCount);
#endif

			int serverPos = GetServerPosition();
			if (serverPos > 0) {
				inServerPosition = serverPos;
			}

			inServerSpectating = IsSpectating();
		}

		inMapUid = currentMap !is null ? currentMap.IdName : "";

		if (g_updateQueued) {
			g_updateQueued = false;
			SetStatus();
		}

		sleep(1000);
	}
}
