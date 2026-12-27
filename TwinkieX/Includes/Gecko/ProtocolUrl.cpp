#include "pch.h"
#include "ProtocolUrl.h"
#include <Gecko/Gecko.h>
#include <ModuleApi/Meta.h>
#include <ModuleApi/Net.h>
#include <Twinkie/TwinkModules/TwinkModules.h>
#include <Twinkie/Twinkie.h>
#include <mutex>
#include <shellapi.h>

#define COPYDATA_URL 0x4355524C

namespace Gecko::ProtocolUrl
{
	static std::mutex s_Mutex;
	static std::vector<std::string> s_Paths;

	static void Queue(std::string_view Url)
	{
		std::string Prefix = TwinkieX::Meta::UrlProtocol() + "://";
		if (Url.size() <= Prefix.size() or _strnicmp(Url.data(), Prefix.c_str(), Prefix.size()) != 0) return;

		std::lock_guard Lock(s_Mutex);
		s_Paths.emplace_back(Url.substr(Prefix.size()));
	}

	void QueueFromCommandLine()
	{
		int Count = 0;
		wchar_t** Args = CommandLineToArgvW(GetCommandLineW(), &Count);
		if (not Args) return;

		for (int Idx = 1; Idx < Count; Idx++)
		{
			std::u8string Arg = std::filesystem::path(Args[Idx]).u8string();
			std::string_view Url((const char*)Arg.data(), Arg.size());
			if (Url.starts_with("/url=")) Url.remove_prefix(5);
			Queue(Url);
		}
		LocalFree(Args);
	}

	void QueueFromMessage(const COPYDATASTRUCT* Message)
	{
		if (not Message or Message->dwData != COPYDATA_URL or not Message->lpData) return;
		const char* Url = (const char*)Message->lpData;
		Queue(std::string_view(Url, strnlen(Url, Message->cbData)));
	}

	void Deliver()
	{
		std::vector<std::string> Paths;
		{
			std::lock_guard Lock(s_Mutex);
			Paths.swap(s_Paths);
		}

		for (const std::string& Full : Paths)
		{
			size_t Slash = Full.find('/');
			std::string Id = TwinkieX::Net::UrlDecode(Full.substr(0, Slash));
			std::string Path = Slash == std::string::npos ? std::string() : Full.substr(Slash + 1);

			Script* Plugin = TheScriptManager->FindScript(Id);
			if (Plugin and TheScriptManager->InvokeProtocolUrl(*Plugin, Path)) LoggertAngelscript.print(LogFormat("Opened a link to {} with the plugin {}", Path, Id));
			else if (TwinkModules::ProtocolUrl(Id, Path)) LoggertTwink.print(LogFormat("Opened a link to {} with the module {}", Path, Id));
			else LoggertTwink.warn(LogFormat("Skipping a link to {}, no enabled plugin or module opens links under that name", Id));
		}
	}
}
