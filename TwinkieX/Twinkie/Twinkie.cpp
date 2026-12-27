// Precompiled headers.
#include "pch.h"

// Includes class definitions for the Twinkie class, used by (Twinkie gTwinkie).freopen_s((FILE**)stdout, "CONOUT$", "wb", stdout);
#include <Twinkie/Twinkie.h>
#include <Gecko/Gecko.h>
#include <Gecko/ApiExport.h>
#include <Gecko/ProtocolUrl.h>
#include <ZipArchive/ZipArchive.h>
#include <Utils/Folders.h>
#include <fstream>

// The global Twinkie object, used to manage all other managers.
Twinkie gTwinkie;

// Behaviors

// Ctor and initializer, also registers some settings for TwinkUi
Twinkie::Twinkie()
{
	MinHookStatus = MH_Initialize();

#ifndef NDEBUG
	AllocConsole();
	freopen_s((FILE**)stdout, "CONOUT$", "w", stdout);
#endif

	DocumentsFolderPath = Folders::Documents();
	if (DocumentsFolderPath.empty()) throw;



	GameFolderPath = Folders::Ensure(DocumentsFolderPath / "TwinkieX" / "Games" / GetGameName());
	UiMgr.Logger.OpenLogFile(GameFolderPath, DocumentsFolderPath / "TwinkieX");

	Veridian::Register("Twinkie", "UiVisible", "Show UI", Veridian::VSettingType::VBool, &TwinkUiState::RenderUi,  true);

	Veridian::Register("Twinkie", "UiScale", "UI Scale", Veridian::VSettingType::VFloat, &this->UiMgr.UiScale);

	Veridian::Register("Twinkie", "FontPath", "Font path", Veridian::VSettingType::VString, &UiMgr.FontPath, false, { .AfterRender = [this](Veridian::VSetting*) 
	{
		ImGui::SameLine();
		if (ImGui::Button("Pick font file"))
		{
			if (this->UiMgr.FilePicker) delete this->UiMgr.FilePicker;
			this->UiMgr.FilePicker = new TwinkFilePicker(TwinkFilePicker::FilePickerPurpose::PickFont, Folders::Ensure(DocumentsFolderPath / "TwinkieX\\Fonts"));
		}
		ImGui::SameLine();
		if (ImGui::Button("X"))
		{
			this->UiMgr.DestroyCurrentFont = true;
		}
		return true;
		} 
	});

	Veridian::Register("Twinkie", "LogsVisible", "Show logs", Veridian::VSettingType::VBool, &UiMgr.Logger.Visible, true);

	Veridian::Register("Scripting", "PreferredEditor", "Preferred text editor", Veridian::VSettingType::VInt, &PreferredTextEditor, false, { .Render = [this](Veridian::VSetting*)
	{
		static const char* const Editors[] = { "System default", "Notepad++", "Sublime Text", "Visual Studio Code", "VSCodium", "Vim", "Neovim", "Helix" };
		int Current = PreferredTextEditor >= 0 and PreferredTextEditor < (int64_t)std::size(Editors) ? (int)PreferredTextEditor : 0;
		if (ImGui::Combo("Preferred text editor", &Current, Editors, (int)std::size(Editors))) PreferredTextEditor = Current;
		return true;
	}
	});

	Veridian::Register("Overlay", "EnableWindowCollapsing", "Enable window collapsing", Veridian::VSettingType::VBool, &UiMgr.EnableWindowCollapsing);
	Veridian::Register("Overlay", "EnableWindowDocking", "Enable window docking", Veridian::VSettingType::VBool, &UiMgr.EnableWindowDocking);
	Veridian::Register("Overlay", "EnableWindowDockingWithShift", "Enable window docking with shift", Veridian::VSettingType::VBool, &UiMgr.EnableWindowDockingWithShift);

	TwinkSettings::Register(Options);
}

Twinkie::~Twinkie()
{
	if (not TwinkUiState::ImGuiInit or TwinkUiState::ProcessTerminating) return;

	delete Gecko::TheScriptManager;
	
	MH_Uninitialize();
	ImPlot::DestroyContext();
#ifdef X64
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#else
	ImGui_ImplDX9_Shutdown();

	// PLEASE NOTE: DX9 shutdown IMMEDIATELY shuts down the current process. ANY CODE PAST THIS POINT WILL NOT BE RUN ON DX9.

	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif
}

// END Behaviors

// Methods

static bool EndsWithNoCase(std::u8string_view Text, std::u8string_view Suffix)
{
	if (Text.size() < Suffix.size()) return false;
	return std::equal(Suffix.rbegin(), Suffix.rend(), Text.rbegin(), [](char8_t A, char8_t B)
	{
		return std::tolower((unsigned char)A) == std::tolower((unsigned char)B);
	});
}

static bool FileHasContents(const std::filesystem::path& Path, const std::vector<char8_t>& Data)
{
	std::error_code Error;
	if (std::filesystem::file_size(Path, Error) != Data.size() or Error) return false;

	std::ifstream In(Path, std::ios::binary);
	std::vector<char8_t> Existing(Data.size());
	return In.read((char*)Existing.data(), (std::streamsize)Existing.size()) and Existing == Data;
}

void Twinkie::LoadModuleArchive(const std::filesystem::path& ArchivePath)
{
#ifdef X64
	constexpr std::u8string_view Suffix = u8"X64.dll";
#else
	constexpr std::u8string_view Suffix = u8"X86.dll";
#endif
	std::string ArchiveName = ArchivePath.filename().string();

	ZipArchive Archive(ArchivePath);
	for (auto& File : Archive)
	{
		std::u8string_view Name = File.Filename;
		if (Name.find_first_of(u8"/\\") != std::u8string_view::npos or not EndsWithNoCase(Name, Suffix)) continue;

		std::error_code Error;
		std::filesystem::path Folder = std::filesystem::temp_directory_path(Error) / "TwinkieX" / "Modules" / ArchivePath.stem();
		std::filesystem::create_directories(Folder, Error);
		std::filesystem::path Extracted = Folder / std::filesystem::path(Name);
		LoggertTwink.verbose(LogFormat("Using {} from module {}, extracted to {}", (const char*)std::u8string(Name).c_str(), ArchiveName, Extracted.string()));

		if (not FileHasContents(Extracted, File.Data))
		{
			std::ofstream Out(Extracted, std::ios::binary | std::ios::trunc);
			if (not Out.write((const char*)File.Data.data(), (std::streamsize)File.Data.size()))
			{
				LoggertTwink.error(LogFormat("Couldn't extract module {} to {}", ArchiveName, Extracted.string()));
				return;
			}
		}

		LoggertTwink.print(LogFormat("Loading module {}", ArchiveName));
		if (HMODULE Module = LoadLibraryW(Extracted.wstring().c_str())) LoggertTwink.verbose(LogFormat("Loaded module {} at {:#x}", ArchiveName, (uintptr_t)Module));
		else LoggertTwink.error(LogFormat("Couldn't load module {}: error {}", ArchiveName, GetLastError()));
		return;
	}

	LoggertTwink.print(LogFormat("Module {} has no *{} at its root, skipping it", ArchiveName, (const char*)std::u8string(Suffix).c_str()));
}

void Twinkie::AddPlugins()
{
	for (const Gecko::PluginFile& File : Gecko::TheScriptManager->FindPluginFiles(true)) Gecko::TheScriptManager->AddFromFile(File.Path, u8"", File.FromApplicationFolder);
}

void Twinkie::Update()
{
	auto Start = std::chrono::steady_clock::now();
	LoggertTwink.print(u8"Creating the script engine");
	Gecko::TheScriptManager = new Gecko::ScriptManager();
	TwinkSettings::ApplyScriptEngineOptions();
	LoggertTwink.print(LogFormat("Script engine created in {} ms", LogMsSince(Start)));

	wchar_t ExePath[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, ExePath, MAX_PATH);
	std::filesystem::path ApplicationFolder = std::filesystem::path(ExePath).parent_path() / "TwinkieX";
	Gecko::TheScriptManager->ApplicationScriptsPath = ApplicationFolder / "Scripts";
	Gecko::TheScriptManager->UserImportsPath = DocumentsFolderPath / "TwinkieX\\Imports";
	Gecko::TheScriptManager->ApplicationPluginsPath = ApplicationFolder / "Plugins";
	Gecko::TheScriptManager->UserPluginsPath = DocumentsFolderPath / "TwinkieX\\Plugins";
	Gecko::TheScriptManager->UserScriptsPath = Folders::Ensure(DocumentsFolderPath / "TwinkieX\\Scripts");
	Gecko::TheScriptManager->MovePluginsOutOfScripts();

	Gecko::ApiExport::Write(Gecko::TheScriptManager->Engine, GameFolderPath);

	AddPlugins();

	std::error_code FolderError;
	auto ModulesFolder = Folders::Ensure(DocumentsFolderPath / "TwinkieX\\Modules");
	for (const auto& File : std::filesystem::directory_iterator(ModulesFolder, FolderError))
	{
		if (File.path().extension() != ".txm")
		{
			LoggertTwink.verbose(LogFormat("Skipping {}, it isn't a .txm module", File.path().filename().string()));
			continue;
		}

		LoadModuleArchive(File.path());
	}
	if (FolderError) LoggertTwink.warn(LogFormat("Couldn't read the modules folder {}: {}", ModulesFolder.string(), FolderError.message()));

	Gecko::TheScriptManager->BuildAll();
#ifdef X64
	Gecko::ProtocolUrl::QueueFromCommandLine();
#endif

	LoggertTwink.print(u8"Setting up the overlay");
	this->UiMgr.Update(DocumentsFolderPath);
}

// END Methods