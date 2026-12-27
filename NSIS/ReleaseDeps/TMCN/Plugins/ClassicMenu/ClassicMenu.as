bool g_inCustomMenu = false;

bool g_canPlay = false;

void RenderMenu()
{
	auto app = cast<CGameManiaPlanet>(GetApp());
	auto menus = cast<CTrackManiaMenus>(app.MenuManager);

	if (UI::BeginMenu("\\$9cf" + Icons::List + "\\$z Classic menu")) {
		if (UI::MenuItem("Local play", "", false, g_inCustomMenu && g_canPlay)) {
			menus.MenuMultiLocal();
		}

		if (UI::MenuItem("Editors", "", false, g_inCustomMenu && g_canPlay)) {
			menus.MenuEditors();
		}

		UI::EndMenu();
	}
}

void Main()
{
	auto app = GetApp();

	while (true) {
		g_inCustomMenu = false;
		for (uint i = 0; i < app.ActiveMenus.Length; i++) {
			if (app.ActiveMenus[i].CurrentFrame !is null && app.ActiveMenus[i].CurrentFrame.IdName == "FrameMenuCustom") {
				g_inCustomMenu = true;
			}
		}
		g_canPlay = EditorAccess::IsAllowed();
		yield();
	}
}
