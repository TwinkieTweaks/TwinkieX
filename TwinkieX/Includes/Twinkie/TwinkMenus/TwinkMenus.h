#pragma once
#include <filesystem>

namespace TwinkMenus
{
	void Tick();
	void RenderMainMenus();
	void RenderHelpMenu();

	void OpenFolder(const std::filesystem::path& Folder);
	void OpenUrl(const char* Url);
	std::filesystem::path GameFolder();

	inline constexpr const char* GithubUrl = "https://github.com/TwinkieTweaks/TwinkieX";
	inline constexpr const char* DiscordUrl = "https://discord.gg/kRZ4MdCkVf";
	inline constexpr const char* ReportBugUrl = "https://github.com/TwinkieTweaks/TwinkieX/issues";
	inline constexpr const char* CompatibilityUrl = "https://twinkietweaks.github.io/TwinkieX/";
	inline constexpr const char* OpenplanetDocsUrl = "https://openplanet.dev/docs";
}
