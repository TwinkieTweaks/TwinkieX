#include "pch.h"
#include "AboutModule.h"
#include <Version.h>
#include <Modules/ModuleAutoExport.h>
#include <Resources/ResourceLoader.h>
#include <Twinkie/TwinkUi/TwinkUi.h>
#include <Twinkie/TwinkMenus/TwinkMenus.h>
#include <Gecko/ApiExport.h>
#include <Gecko/Exports/imgui/Font/Font.h>
#include <GlyphTable/IconsForkAwesome.h>
#include <angelscript/sdk/angelscript/include/angelscript.h>
#include <implot/implot.h>
#include <sqlite/sqlite3.h>

#pragma warning(push, 0)
#include <tomlplusplus/toml.hpp>
#include <nlohmann/detail/abi_macros.hpp>
#pragma warning(pop)

struct LicenseEntry
{
	const char* Name;
	int Resource;
};

static constexpr LicenseEntry s_Licenses[] = {
	{ "TwinkieX", IDR_LICENSE_TWINKIEX },
	{ "Angelscript", IDR_LICENSE_ANGELSCRIPT },
	{ "Bricolage Grotesque", IDR_LICENSE_BRICOLAGE_GROTESQUE },
	{ "bzip2", IDR_LICENSE_BZIP2 },
	{ "ccpp", IDR_LICENSE_CCPP },
	{ "dear imgui", IDR_LICENSE_DEAR_IMGUI },
	{ "dr_libs", IDR_LICENSE_DR_LIBS },
	{ "Droid Sans", IDR_LICENSE_DROID_SANS },
	{ "IconFontCppHeaders", IDR_LICENSE_ICON_FONT_CPP_HEADERS },
	{ "ImPlot", IDR_LICENSE_IMPLOT },
	{ "libzip", IDR_LICENSE_LIBZIP },
	{ "ManiaIcons", IDR_LICENSE_MANIA_ICONS },
	{ "MinHook", IDR_LICENSE_MINHOOK },
	{ "nanovg", IDR_LICENSE_NANOVG },
	{ "nlohmann json", IDR_LICENSE_NLOHMANN_JSON },
	{ "OpenAL Soft", IDR_LICENSE_OPENAL_SOFT },
	{ "SQLite", IDR_LICENSE_SQLITE },
	{ "stb", IDR_LICENSE_STB },
	{ "toml++", IDR_LICENSE_TOMLPLUSPLUS },
	{ "zlib", IDR_LICENSE_ZLIB },
};

static constexpr LicenseEntry s_PluginLicenses[] = {
	{ "Big decors", IDR_LICENSE_PLUGIN_BIG_DECOR },
	{ "Camera", IDR_LICENSE_PLUGIN_CAMERA },
	{ "Controls", IDR_LICENSE_PLUGIN_CONTROLS },
	{ "Discord Rich Presence", IDR_LICENSE_PLUGIN_DISCORD },
	{ "Editor Developer Tools", IDR_LICENSE_PLUGIN_EDITOR_DEVELOPER },
	{ "Finetuner", IDR_LICENSE_PLUGIN_FINETUNER },
	{ "Infinite embed size", IDR_LICENSE_PLUGIN_INFINITE_EMBED_SIZE },
	{ "Play", IDR_LICENSE_PLUGIN_PLAY },
	{ "Stats", IDR_LICENSE_PLUGIN_STATS },
	{ "Useful Information", IDR_LICENSE_PLUGIN_USEFUL_INFORMATION },
	{ "Vehicle state", IDR_LICENSE_PLUGIN_VEHICLE_STATE },
};

static const std::string& LicenseText(int Resource)
{
	static std::unordered_map<int, std::string> Texts;
	auto [Found, Added] = Texts.try_emplace(Resource);
	if (Added)
	{
		ResourceLoader Loader(Resource, L"LICENSE");
		Found->second.assign(Loader.Data.begin(), Loader.Data.end());
	}
	return Found->second;
}

static void RenderLicense(const LicenseEntry& License)
{
	using namespace ImGui;
	if (not BeginMenu(License.Name)) return;
	const std::string& Contents = LicenseText(License.Resource);
	TextUnformatted(Contents.c_str(), Contents.c_str() + Contents.size());
	ImGui::EndMenu();
}

static bool BeginRows(const char* Id)
{
	using namespace ImGui;
	if (not BeginTable(Id, 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) return false;
	TableSetupColumn("Key", ImGuiTableColumnFlags_WidthFixed, GetFontSize() * 11.0f);
	TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed);
	return true;
}

static void Row(const char* Key, const std::string& Value)
{
	using namespace ImGui;
	TableNextRow();
	TableNextColumn();
	Text("%s", Key);
	TableNextColumn();
	TextDisabled("%s", Value.c_str());
}

static void PathRow(const char* Key, const std::filesystem::path& Folder)
{
	std::u8string Path = Folder.generic_u8string();
	Row(Key, std::string((const char*)Path.c_str(), Path.size()) + "/");
	if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
	if (ImGui::IsItemClicked()) TwinkMenus::OpenFolder(Folder);
	ImGui::SetItemTooltip("Open this folder");
}

AboutModule::AboutModule(TwinkTrackmania& Twinkie, ILoggert& Loggert) : IModule{ Twinkie, Loggert, "AboutModule", "About" } {}

AboutModule::~AboutModule() {}

void AboutModule::RenderSupportMenu()
{
	using namespace ImGui;
	if (not BeginMenu("\\$f37" ICON_FK_HEARTBEAT "\\$z Support")) return;

	if (MenuItem(ICON_FK_GITHUB " Github")) TwinkMenus::OpenUrl(TwinkMenus::GithubUrl);
	if (MenuItem(ICON_FK_DISCORD " Discord")) TwinkMenus::OpenUrl(TwinkMenus::DiscordUrl);

	ImGui::EndMenu();
}

void AboutModule::RenderLicensesMenu()
{
	using namespace ImGui;
	if (not BeginMenu("\\$666" ICON_FK_GAVEL "\\$z Licenses")) return;

	PushFont(ScriptFont::GetDefaultMono()->Get(), 0.0f);
	for (const LicenseEntry& License : s_Licenses) RenderLicense(License);

	Separator();
	if (BeginMenu("Openplanet plugins"))
	{
		for (const LicenseEntry& License : s_PluginLicenses) RenderLicense(License);
		ImGui::EndMenu();
	}
	PopFont();

	ImGui::EndMenu();
}

void AboutModule::RenderVersions()
{
	if (not BeginRows("Versions")) return;

	static const std::string GameKey = std::format("\\$3ae" ICON_FK_CIRCLE "\\$z {}", GetGameFullName());
	static const std::string BuildDate = Gecko::ApiExport::GameBuildDate();

	Row("\\$f0f" ICON_FK_PUZZLE_PIECE "\\$z TwinkieX", std::format("{} ({}, {})", TWINKIEX_VERSION, GetGameName(), ILoggert::VerboseEnabled ? "Debug" : "Release"));
	Row(GameKey.c_str(), BuildDate);
	Row("\\$f37" ICON_FK_HEARTBEAT "\\$z Openplanet API", std::format("{} ({}, {}, {})", OPENPLANET_VERSION, OPENPLANET_VERSION_GIT_BRANCH, OPENPLANET_BUILD_INFO, OPENPLANET_VERSION_GIT_COMMIT));
	Row("libzip", zip_libzip_version());
	Row("SQLite", sqlite3_libversion());
	Row("nlohmann::json", std::format("{}.{}.{}", NLOHMANN_JSON_VERSION_MAJOR, NLOHMANN_JSON_VERSION_MINOR, NLOHMANN_JSON_VERSION_PATCH));
	Row("toml++", std::format("{}.{}.{}", TOML_LIB_MAJOR, TOML_LIB_MINOR, TOML_LIB_PATCH));
	Row("Angelscript", asGetLibraryVersion());
	Row("dear imgui", ImGui::GetVersion());
	Row("ImPlot", IMPLOT_VERSION);
	Row("MSVC", std::format("{}", _MSC_VER));

	ImGui::EndTable();
}

void AboutModule::RenderPaths()
{
	ImGui::SeparatorText("Paths");
	if (not BeginRows("Paths")) return;

	PathRow("\\$ff7" ICON_FK_FOLDER "\\$z Data", TwinkUiState::UiMgr->DocumentsFolderPath / "TwinkieX");
	PathRow("\\$ff7" ICON_FK_FOLDER "\\$z App", TwinkMenus::GameFolder());

	ImGui::EndTable();
}

void AboutModule::RenderInterface()
{
	using namespace ImGui;

	if (not AboutWindowVisible) return;

	if (Begin(ICON_FK_INFO_CIRCLE " About TwinkieX###About", &AboutWindowVisible, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_MenuBar | TwinkUiState::DefaultWindowFlags()))
	{
		if (BeginMenuBar())
		{
			RenderSupportMenu();
			RenderLicensesMenu();
			EndMenuBar();
		}

		float TitleSize = GetStyle().FontSizeBase * 1.625f;
		PushFont(ScriptFont::GetDefault()->Get(), TitleSize);
		TextUnformatted("Twinkie");
		PopFont();
		SameLine(0.0f, 0.0f);
		PushFont(ScriptFont::GetDefaultBold()->Get(), TitleSize);
		Text("\\$f0fX");
		PopFont();

		RenderVersions();
		RenderPaths();
	}

	End();
}

void AboutModule::RenderMenu()
{
	if (ImGui::MenuItem(ICON_FK_INFO_CIRCLE " About", nullptr, AboutWindowVisible)) AboutWindowVisible = not AboutWindowVisible;
}

MODULE_EXPORT(AboutModule);
