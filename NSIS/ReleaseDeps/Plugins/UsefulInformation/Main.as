void CopyableItem(const string &in name, const string &in value, bool showValue = true)
{
	string itemText = Icons::Clipboard + " " + name;
	if (showValue) {
		itemText += "\\$999 (" + Text::OpenplanetFormatCodes(value) + ")";
	}

	if (UI::MenuItem(itemText)) {
		IO::SetClipboard(value);
	}
}

void CopyableItem(const string &in name, int value, bool showValue = true) { CopyableItem(name, "" + value, showValue); }
void CopyableItem(const string &in name, uint value, bool showValue = true) { CopyableItem(name, "" + value, showValue); }
void CopyableItem(const string &in name, float value, bool showValue = true) { CopyableItem(name, "" + value, showValue); }

enum ListType
{
	Simple,
	Advanced,
}

string PluginsList(Meta::Plugin@[]@ plugins, ListType listType)
{
	string pluginList = "";
	for (uint i = 0; i < plugins.Length; i++) {
		auto plugin = plugins[i];
		if (listType == ListType::Simple)  {
			pluginList += SimplePluginInfo(plugin);
		} else if (listType == ListType::Advanced) {
			pluginList += AdvancedPluginInfo(plugin);
		}
	}

	return pluginList;
}

string SimplePluginInfo(Meta::Plugin@ plugin)
{
	string enabledText = plugin.Enabled ? "Enabled" : "Disabled";
	return plugin.Name + " | " + plugin.Version + " | " + enabledText + "\n";
}

string AdvancedPluginInfo(Meta::Plugin@ plugin)
{
	string output = plugin.ID + "\n";
	output += "  name: " + plugin.Name + "\n";
	output += "  version: " + plugin.Version + "\n";
	output += "  type: " + tostring(plugin.Type) + "\n";
	output += "  author: " + plugin.Author + "\n";
	output += "  category: " + plugin.Category + "\n";
	output += "  siteId: " + tostring(plugin.SiteID) + "\n";
	output += "  isEnabled: " + tostring(plugin.Enabled) + "\n";
	return output;
}


void RenderMenu()
{
	if (!UI::BeginMenu("\\$9cf" + Icons::InfoCircle + "\\$z Useful information")) {
		return;
	}

	auto app = cast<CTrackMania>(GetApp());
	auto network = cast<CTrackManiaNetwork>(app.Network);

	RenderPlugins();
	RenderLocalUser(network);
	RenderCurrentMap(app);
	RenderCurrentServer(network);

	UI::EndMenu();
}

void RenderPlugins()
{
	auto plugins = Meta::AllPlugins();
	if (plugins !is null && UI::BeginMenu(Icons::Tasks + " Plugins")) {
		if (UI::MenuItem(Icons::Clipboard + " Simple List")) {
			IO::SetClipboard(PluginsList(plugins, ListType::Simple));
		}
		if (UI::MenuItem(Icons::Clipboard + " Advanced List")) {
			IO::SetClipboard(PluginsList(plugins, ListType::Advanced));
		}
		UI::EndMenu();
	}
}

void RenderLocalUser(CTrackManiaNetwork@ network)
{
	if (network is null) {
		return;
	}
	auto userInfo = cast<CTrackManiaPlayerInfo>(network.PlayerInfo);
	if (userInfo !is null && UI::BeginMenu(Icons::User + " Local user")) {
		CopyableItem("Name", userInfo.Name);
#if !TM1
		CopyableItem("Login", userInfo.Login);
#endif
#if TMNEXT
		CopyableItem("Webservices ID", userInfo.WebServicesUserId);
#endif
		UI::EndMenu();
	}
}

#if TMNEXT
void RenderCurrentMap(CTrackMania@ app)
{
	if (app.RootMap is null || app.RootMap.MapInfo is null || !UI::BeginMenu(Icons::Map + " Current map")) {
		return;
	}

	auto mapInfo = app.RootMap.MapInfo;
	CopyableItem("Name", mapInfo.Name);
	CopyableItem("UID", mapInfo.MapUid);
	CopyableItem("Filename", mapInfo.FileName);
	CopyableItem("Coppers", mapInfo.CopperString);
	CopyableItem("Type", mapInfo.MapType);
	UI::Separator();
	CopyableItem("Author", mapInfo.AuthorNickName);
	CopyableItem("Author Login", mapInfo.AuthorLogin);
	UI::Separator();
	CopyableItem("Author Time", Time::Format(mapInfo.TMObjective_AuthorTime));
	CopyableItem("Gold Time", Time::Format(mapInfo.TMObjective_GoldTime));
	CopyableItem("Silver Time", Time::Format(mapInfo.TMObjective_SilverTime));
	CopyableItem("Bronze Time", Time::Format(mapInfo.TMObjective_BronzeTime));
	UI::EndMenu();
}
#else
void MedalItem(const string &in name, uint time)
{
	if (time != 0xFFFFFFFF) {
		CopyableItem(name, Time::Format(time));
	}
}

void RenderCurrentMap(CTrackMania@ app)
{
	auto map = app.Challenge;
	if (map is null || !UI::BeginMenu(Icons::Map + " Current map")) {
		return;
	}

	CopyableItem("Name", map.ChallengeName);
	CopyableItem("UID", map.Name);
	auto fid = GetFidFromNod(map);
	if (fid !is null) {
		CopyableItem("Filename", fid.FileName);
	}
#if !TM1
	CopyableItem("Coppers", map.CopperPrice);
#endif
	UI::Separator();
	CopyableItem("Author", map.Author);
	if (map.ChallengeParameters !is null) {
		UI::Separator();
		MedalItem("Author Time", map.ChallengeParameters.AuthorTime);
		MedalItem("Gold Time", map.ChallengeParameters.GoldTime);
		MedalItem("Silver Time", map.ChallengeParameters.SilverTime);
		MedalItem("Bronze Time", map.ChallengeParameters.BronzeTime);
	}
	UI::EndMenu();
}
#endif

void RenderCurrentServer(CTrackManiaNetwork@ network)
{
	if (network is null) {
		return;
	}

#if TMNEXT
	auto serverInfo = cast<CGameCtnNetServerInfo>(network.ServerInfo);
#else
	auto serverInfo = cast<CConstructionNetworkServerInfo>(network.ServerInfo);
#endif
	if (serverInfo is null) {
		return;
	}

#if TMNEXT
	string serverLogin = serverInfo.ServerLogin;
#elif TM1
	string serverLogin = serverInfo.ServerName;
#else
	string serverLogin = serverInfo.ServerHostName;
#endif
	if (serverLogin == "" || !UI::BeginMenu(Icons::Server + " Current server")) {
		return;
	}

	CopyableItem("Name", serverInfo.ServerName);
#if TMNEXT
	CopyableItem("Login", serverLogin);
	CopyableItem("Joinlink", serverInfo.JoinLink);
	CopyableItem("Version", serverInfo.ServerVersionBuild);
#elif !TM1
	CopyableItem("Hostname", serverLogin);
#endif

#if TMNEXT || TMU
	auto client = network.Client;
	if (client !is null && client.Connections.Length > 0) {
		auto connection = client.Connections[0];
		auto connectionInfo = connection.ClientToServer ? cast<CNetServerInfo>(connection.Info) : null;
		if (connectionInfo !is null) {
			UI::Separator();
			CopyableItem("IP", connectionInfo.RemoteIP);
			CopyableItem("UDP Port", connectionInfo.RemoteUDPPort);
			CopyableItem("TCP Port", connectionInfo.RemoteTCPPort);
		}
	}
#endif

	UI::Separator();
	if (UI::BeginMenu(Icons::Users + " Players")) {
		RenderPlayers(network, serverLogin);
		UI::EndMenu();
	}
	UI::EndMenu();
}

void RenderPlayers(CTrackManiaNetwork@ network, const string &in serverLogin)
{
	auto userInfo = cast<CTrackManiaPlayerInfo>(network.PlayerInfo);
#if TMNEXT
	uint count = network.PlayerInfos.Length;
#else
	uint count = network.Players.Length;
#endif
	for (uint i = 0; i < count; i++) {
#if TMNEXT
		auto playerInfo = cast<CTrackManiaPlayerInfo>(network.PlayerInfos[i]);
#else
		auto playerInfo = cast<CTrackManiaPlayerInfo>(network.Players[i]);
#endif
		if (playerInfo is null || playerInfo is userInfo) {
			continue;
		}
#if !TM1
		if (playerInfo.Login == serverLogin) {
			continue;
		}
#endif
		string name = playerInfo.Name;
		UI::PushID(int(i));
		if (UI::BeginMenu(Icons::User + " " + Text::OpenplanetFormatCodes(name))) {
			CopyableItem("Name", name);
#if !TM1
			CopyableItem("Login", playerInfo.Login);
#endif
#if TMNEXT
			CopyableItem("Webservices ID", playerInfo.WebServicesUserId);
#endif
#if TMNEXT || TMU
			UI::Separator();
			CopyableItem("Language", playerInfo.Language);
#endif
#if TMNEXT
			CopyableItem("Trigram", playerInfo.Trigram);
#endif
			UI::EndMenu();
		}
		UI::PopID();
	}
}
