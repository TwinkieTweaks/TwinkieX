#include "pch.h"
#include "Utils.h"
#include <Gecko/Exports/GeckoAutoExport.h>
#include <Gecko/Exports/Fids/Fids.h>
#include <Gecko/Exports/Net/Http/HttpReq.h>
#include <Gecko/Exports/Trackmania/Trackmania.h>
#include <ModuleApi/Fids.h>
#include <ModuleApi/Utils.h>
#include <Twinkie/Twinkie.h>
#include <Twinkie/TwinkNotifications/TwinkNotifications.h>

#ifdef X86
namespace Gecko::Exports::Utils
{
	static std::vector<GeckoExport> s_Exports;
#define UTILS_FN(Decl_, Fn_) GECKO_EXPORT_FN(s_Exports, "TwinkieX::Utils", Decl_, Fn_)
	using Gecko::Exports::Trackmania::FromUtf8;
	using Gecko::Exports::Trackmania::ToUtf8;

	static std::shared_ptr<HttpTransfer> s_Download;
	static CMwNod* s_PlayNod = nullptr;
	static CMwNod* s_PlayInfo = nullptr;

	using LoadChallengeFn = void(__thiscall*)(uintptr_t, int32_t*, CMwNod*, CMwNod**, uint32_t);
	static LoadChallengeFn s_LoadChallenge = nullptr;

	static bool Fail(const std::string& Message)
	{
		LoggertAngelscript.warn(LogFormat("TwinkieX::Utils: {}", Message));
		ShowNotification("Couldn't play the map", Message);
		return false;
	}

	static uintptr_t GetMenus()
	{
		CMwNod* App = gTwinkie.TrackmaniaMgr.GetApp();
		return App ? (uintptr_t)gTwinkie.TrackmaniaMgr.ParamGet<CMwNod*>(App, "MenuManager") : 0;
	}

	static void SetPlayNod(CMwNod* Nod)
	{
		if (Nod) ReadAddr(int32_t, (uintptr_t)Nod + O_M_CMWNOD_REFCOUNT)++;
		if (s_PlayNod) ReadAddr(int32_t, (uintptr_t)s_PlayNod + O_M_CMWNOD_REFCOUNT)--;
		s_PlayNod = Nod;
	}

	static void __fastcall LoadChallengeHook(uintptr_t App, void*, int32_t* State, CMwNod* Fid, CMwNod** Out, uint32_t ClassId)
	{
		uintptr_t Menus = s_PlayNod ? GetMenus() : 0;
		if (!Menus or *State == -1 or ClassId != O_CLASSID_CHALLENGE or ReadAddr(CMwNod*, Menus + O_M_CTRACKMANIAMENUS_SELECTEDCHALLENGEINFO) != s_PlayInfo)
		{
			s_LoadChallenge(App, State, Fid, Out, ClassId);
			return;
		}

		if (*State or (Fid and Fids::LoadedNod(Fid) == s_PlayNod))
		{
			s_LoadChallenge(App, State, Fid, Out, ClassId);
			if (*State != -1) return;
			if (!*Out)
			{
				s_PlayNod = nullptr;
				return;
			}
		}
		else if (O_V_CCONSTRUCTIONCHALLENGE_PREPARE)
		{
			using PrepareFn = void(__thiscall*)(CMwNod*);
			((PrepareFn)Virtual(O_V_CCONSTRUCTIONCHALLENGE_PREPARE, s_PlayNod))(s_PlayNod);
		}
		*Out = s_PlayNod;
		*State = -1;
		SetPlayNod(nullptr);
	}

	static bool HookLoadChallenge()
	{
		if (s_LoadChallenge) return true;

		auto Target = (LPVOID)Virtual(O_V_CTRACKMANIA_LOADCHALLENGE, gTwinkie.TrackmaniaMgr.GetApp());
		MH_STATUS Status = MH_CreateHook(Target, (LPVOID)&LoadChallengeHook, (LPVOID*)&s_LoadChallenge);
		if (Status == MH_OK)
		{
			Status = MH_EnableHook(Target);
			if (Status != MH_OK) MH_RemoveHook(Target);
		}
		if (Status == MH_OK) return true;

		s_LoadChallenge = nullptr;
		LoggertAngelscript.warn(LogFormat("Couldn't hook the game's map loader at {:#x}: {}", (uintptr_t)Target, MH_StatusToString(Status)));
		return false;
	}

	static CMwNod* GetChallengeInfo(CMwNod* Fid)
	{
		static const uintptr_t Address = gTwinkie.TrackmaniaMgr.SigScan(O_SIG_GETCHALLENGEINFO);
		if (!Address) return nullptr;

		if (Fid)
		{
			using GetChallengeInfoFn = CMwNod*(__cdecl*)(CMwNod*, void*);
			uintptr_t Folder = (uintptr_t)gTwinkie.TrackmaniaMgr.GetApp() + O_M_CTRACKMANIA_CHALLENGESFOLDER;
			if (!IsGame(EGame::TrackmaniaUnited)) Folder = ReadAddr(uintptr_t, Folder);
			if (CMwNod* Info = ((GetChallengeInfoFn)Address)(Fid, (void*)Folder)) return Info;
		}

		static CMwNod* s_EmptyInfo = nullptr;
		if (!s_EmptyInfo)
		{
			using CreateFn = CMwNod*(__cdecl*)();
			auto Create = ReadAddr(CreateFn, ReadAddr(uintptr_t, Address + O_SIGOFF_GETCHALLENGEINFO_CREATE));
			s_EmptyInfo = Create ? Create() : nullptr;
			if (s_EmptyInfo) ReadAddr(int32_t, (uintptr_t)s_EmptyInfo + O_M_CMWNOD_REFCOUNT)++;
		}
		return s_EmptyInfo;
	}

	static bool PlayMapFromNod(CMwNod* Challenge)
	{
		if (!Challenge or !TwinkTrackmania::IsNodKindOf(Challenge, "CConstructionChallenge")) return Fail("The nod isn't a map");

		uintptr_t Menus = GetMenus();
		if (!Menus) return Fail("The game's menus aren't loaded yet");
		if (!HookLoadChallenge()) return Fail("The game's map loader couldn't be hooked");

		CMwNod* Info = GetChallengeInfo(gTwinkie.TrackmaniaMgr.GetNodFid(Challenge));
		if (!Info) return Fail("The game couldn't make an entry for the map");

		SetPlayNod(Challenge);
		s_PlayInfo = Info;

		auto App = (uintptr_t)gTwinkie.TrackmaniaMgr.GetApp();
		if (IsGame(EGame::TrackmaniaUnited))
		{
			using PlayChallengeFn = void(__thiscall*)(uintptr_t, CMwNod*);
			((PlayChallengeFn)Virtual(O_V_CTRACKMANIA_PLAYCHALLENGE, App))(App, Info);
			return true;
		}

		WriteAddr(CMwNod*, Menus + O_M_CTRACKMANIAMENUS_SELECTEDCHALLENGEINFO, Info);
		if (O_M_CTRACKMANIAMENUS_SELECTEDCAMPAIGN) WriteAddr(uint32_t, Menus + O_M_CTRACKMANIAMENUS_SELECTEDCAMPAIGN, 0xFFFFFFFFU);
		WriteAddr(uint32_t, App + O_M_CTRACKMANIA_PLAYMODE, O_PLAYMODE_SOLO);
		WriteAddr(uint32_t, Menus + O_M_CTRACKMANIAMENUS_REQUEST, 1);
		return true;
	}

	static CMwNod* FindMapsFolder()
	{
		for (auto Root : { Fids::Root::User, Fids::Root::Game })
		{
			CMwNod* Folder = Fids::GetRootFolder(Root);
			for (const char* Path : { "Tracks/Challenges/Downloaded", "GameData/Tracks/Challenges/Downloaded", "Challenges/Downloaded", "GameData/Challenges/Downloaded" })
			{
				if (CMwNod* Maps = TwinkieX::Fids::GetFidsFolder(Folder, Path)) return Maps;
			}
		}
		return nullptr;
	}

	static bool IsForeverMap(const std::vector<uint8_t>& Data)
	{
		std::string_view Text((const char*)Data.data(), std::min<size_t>(Data.size(), 0x4000));
		size_t Version = Text.find("exever=\"");
		return Version != std::string_view::npos and Version + 8 < Text.size() and Text[Version + 8] != '0';
	}

	static bool CheckMap(const std::vector<uint8_t>& Data, const std::string& Source)
	{
		if (Data.size() < 3 or std::memcmp(Data.data(), "GBX", 3) != 0) return Fail(std::format("{} isn't a map", Source));
		if (IsForeverMap(Data)) return Fail("The map was made in TrackMania Forever, which this game can't load");
		return true;
	}

	static std::string DownloadName(const HttpTransfer& Finished, const std::string& Url)
	{
		std::string Name;
		auto Header = Finished.ResponseHeaders.find(u8"content-disposition");
		if (Header != Finished.ResponseHeaders.end())
		{
			std::string Value((const char*)Header->second.data(), Header->second.size());
			size_t Start = Value.find("filename=");
			if (Start != std::string::npos)
			{
				Name = Value.substr(Start + 9);
				if (Name.starts_with('"')) Name = Name.substr(1, Name.find('"', 1) - 1);
				else Name = Name.substr(0, Name.find(';'));
			}
		}
		if (!Name.empty()) return Name;

		Name = Url.substr(0, Url.find_first_of("?#"));
		return Name.substr(Name.find_last_of('/') + 1);
	}

	static std::string MapName(std::string Name)
	{
		std::string Lower = Name;
		std::transform(Lower.begin(), Lower.end(), Lower.begin(), [](char Char) { return Char >= 'A' and Char <= 'Z' ? (char)(Char + 32) : Char; });
		if (Lower.ends_with(".gbx")) Name.resize(Name.size() - 4);
		if (Lower.ends_with(".challenge.gbx")) Name.resize(Name.size() - 10);

		std::string Safe;
		for (char Char : Name)
		{
			if (Safe.size() == 60) break;
			bool Kept = (Char >= '0' and Char <= '9') or (Char >= 'a' and Char <= 'z') or (Char >= 'A' and Char <= 'Z') or Char == '-' or Char == '_' or Char == ' ';
			Safe += Kept ? Char : '_';
		}
		return "TwinkieX " + (Safe.empty() ? std::string("Map") : Safe);
	}

	static bool HasContent(const std::filesystem::path& Path, const std::vector<uint8_t>& Data)
	{
		std::ifstream File(Path, std::ios::binary);
		return File and std::equal(std::istreambuf_iterator<char>(File), std::istreambuf_iterator<char>(), Data.begin(), Data.end(), [](char Left, uint8_t Right) { return (uint8_t)Left == Right; });
	}

	static CMwNod* FindFid(CMwNod* Folder, const std::filesystem::path& File)
	{
		std::string Name = ToUtf8(File.filename().wstring());
		if (CMwNod* Fid = TwinkieX::Fids::GetFidsFile(Folder, Name)) return Fid;
		TwinkieX::Fids::UpdateTree(Folder);
		return TwinkieX::Fids::GetFidsFile(Folder, Name);
	}

	static CMwNod* SaveMap(const std::string& Base, const std::vector<uint8_t>& Data)
	{
		CMwNod* Folder = FindMapsFolder();
		if (!Folder)
		{
			Fail("The game's folder of downloaded maps wasn't found");
			return nullptr;
		}

		for (int Copy = 1; Copy < 100; Copy++)
		{
			std::filesystem::path Path = Fids::GetFolderPath(Folder) / (Base + (Copy > 1 ? std::format(" {}", Copy) : std::string()) + ".Challenge.Gbx");
			std::error_code Error;
			if (std::filesystem::exists(Path, Error))
			{
				if (!HasContent(Path, Data)) continue;
			}
			else
			{
				std::ofstream File(Path, std::ios::binary);
				File.write((const char*)Data.data(), (std::streamsize)Data.size());
				File.close();
				if (!File) break;
			}

			CMwNod* Fid = FindFid(Folder, Path);
			if (!Fid) Fail("The game didn't find the saved map");
			return Fid;
		}
		Fail("The map couldn't be saved");
		return nullptr;
	}

	static bool PlayFid(CMwNod* Fid)
	{
		if (!Fid) return false;
		CMwNod* Challenge = Fids::LoadNod(Fid);
		return Challenge ? PlayMapFromNod(Challenge) : Fail("The game couldn't load the map");
	}

	static std::filesystem::path FindFile(const std::filesystem::path& Path)
	{
		std::error_code Error;
		if (Path.is_absolute()) return std::filesystem::is_regular_file(Path, Error) ? std::filesystem::canonical(Path, Error) : std::filesystem::path();

		for (auto Root : { Fids::Root::User, Fids::Root::Game })
		{
			std::filesystem::path Folder = Fids::GetFolderPath(Fids::GetRootFolder(Root));
			if (Folder.empty()) continue;
			for (const auto& Full : { Folder / Path, Folder / "GameData" / Path })
			{
				if (std::filesystem::is_regular_file(Full, Error)) return std::filesystem::canonical(Full, Error);
			}
		}
		return {};
	}

	static CMwNod* FindGameFid(const std::filesystem::path& File)
	{
		for (auto Root : { Fids::Root::User, Fids::Root::Game })
		{
			CMwNod* Tree = Fids::GetRootFolder(Root);
			std::filesystem::path Folder = Fids::GetFolderPath(Tree);
			if (Folder.empty()) continue;

			std::error_code Error;
			Folder = std::filesystem::canonical(Folder, Error);
			std::filesystem::path Relative = File.parent_path().lexically_relative(Folder);
			if (Error or Relative.empty() or *Relative.begin() == "..") continue;

			CMwNod* Parent = Relative == "." ? Tree : TwinkieX::Fids::GetFidsFolder(Tree, ToUtf8(Relative.wstring()));
			if (CMwNod* Fid = Parent ? FindFid(Parent, File) : nullptr) return Fid;
		}
		return nullptr;
	}

	static bool PlayMapFromFilePath(const std::string& Path)
	{
		std::filesystem::path Wanted(FromUtf8(Path));
		std::filesystem::path Found = FindFile(Wanted);
		if (Found.empty())
		{
			for (auto Root : { Fids::Root::User, Fids::Root::Game })
			{
				CMwNod* Tree = Wanted.is_absolute() ? nullptr : Fids::GetRootFolder(Root);
				if (CMwNod* Fid = Tree ? TwinkieX::Fids::GetFidsFile(Tree, Path) : nullptr) return PlayFid(Fid);
			}
			return Fail(std::format("{} wasn't found", Path));
		}

		std::ifstream File(Found, std::ios::binary);
		std::vector<uint8_t> Data((std::istreambuf_iterator<char>(File)), std::istreambuf_iterator<char>());
		if (!CheckMap(Data, Path)) return false;

		CMwNod* Fid = FindGameFid(Found);
		return PlayFid(Fid ? Fid : SaveMap(MapName(ToUtf8(Found.filename().wstring())), Data));
	}

	static void PlayDownload(const HttpTransfer& Finished)
	{
		std::string Url(Finished.Url.begin(), Finished.Url.end());
		if (!Finished.Error.empty() or Finished.StatusCode != 200)
		{
			std::string Reason = Finished.Error.empty() ? std::format("the server replied {}", Finished.StatusCode) : std::string(Finished.Error.begin(), Finished.Error.end());
			Fail(std::format("Couldn't download {}: {}", Url, Reason));
			return;
		}
		if (CheckMap(Finished.DataOut, Url)) PlayFid(SaveMap(MapName(DownloadName(Finished, Url)), Finished.DataOut));
	}

	static void PlayMapFromUrl(const std::string& Url)
	{
		s_Download = std::make_shared<HttpTransfer>();
		s_Download->Url.assign(Url.begin(), Url.end());
		StartHttpTransfer(s_Download);
	}

	void Tick()
	{
		if (s_Download and s_Download->Done) PlayDownload(*std::exchange(s_Download, nullptr));
	}

	/*
	!CompatMeta
	for     TwinkieX::Utils
	with    bool PlayMapFromNod(CConstructionChallenge@ map)
	with    bool PlayMapFromFilePath(const string&in path)
	with    void PlayMapFromUrl(const string&in url)
	being   function
	declare added
	reason  Plays a map in solo mode from a nod, from a file, or from a direct URL download
	games   TMU, ESWC, TMO, TMS, TM1
	since   v1.0.0
	!CompatMeta
	*/
	UTILS_FN("bool PlayMapFromNod(CConstructionChallenge@ map)", PlayMapFromNod);
	UTILS_FN("bool PlayMapFromFilePath(const string&in path)", PlayMapFromFilePath);
	UTILS_FN("void PlayMapFromUrl(const string&in url)", PlayMapFromUrl);

	void Registrar(asIScriptEngine* Engine)
	{
		RegisterAll(Engine, s_Exports);
	}
}

namespace TwinkieX::Utils
{
	bool PlayMapFromNod(CMwNod* Challenge) { return Gecko::Exports::Utils::PlayMapFromNod(Challenge); }
	bool PlayMapFromFilePath(const std::string& Path) { return Gecko::Exports::Utils::PlayMapFromFilePath(Path); }
	void PlayMapFromUrl(const std::string& Url) { Gecko::Exports::Utils::PlayMapFromUrl(Url); }
}
#endif
