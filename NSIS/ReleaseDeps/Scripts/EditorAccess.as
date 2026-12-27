#if TMNEXT
namespace EditorAccess
{
	bool g_lastAnswer = false;

	bool IsAllowed()
	{
		auto app = cast<CGameManiaPlanet>(GetApp());
		auto users = app.UserManagerScript;
		if (users is null || users.MainUserWebServicesInfo is null) {
			return true;
		}
		if (users.MainUserWebServicesInfo.ConnectionStatus != CNetMasterServerUserInfo::EMasterServerConnectionStatus::Connected) {
			return true;
		}

		auto menus = cast<CTrackManiaMenus>(app.MenuManager);
		if (users.MainUser is null || menus is null || menus.MenuCustom_CurrentManiaApp is null || menus.MenuCustom_CurrentManiaApp.PrivilegeMgr is null) {
			return g_lastAnswer;
		}

		g_lastAnswer = menus.MenuCustom_CurrentManiaApp.PrivilegeMgr.IsPermissionEnabled(users.MainUser.Id, "client_OpenAdvancedMapEditor");
		return g_lastAnswer;
	}
}
#endif
