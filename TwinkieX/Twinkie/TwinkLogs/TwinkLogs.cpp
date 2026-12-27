#include "pch.h"
#include "Twinkie/TwinkLogs/TwinkLogs.h"
#include <Twinkie/TwinkUi/TwinkUi.h>

TwinkLogs::TwinkLogs() 
{
	push_back(&LoggertTwink);
	push_back(&LoggertCpp);
	push_back(&LoggertAngelscript);
}

TwinkLogs::~TwinkLogs()
{
	std::lock_guard Lock(ILoggert::Mutex());
	ILoggert::FileSink = nullptr;
	LogFile.flush();
	LogFile.close();
}

void TwinkLogs::push_back(ILoggert* Loggert)
{
	Loggerts.push_back(Loggert);
}

void TwinkLogs::GetPreview(std::string& Result)
{
	LogPreview.seekp(0);
	Result = LogPreview.str();
}

void TwinkLogs::Clear()
{
	LogPreview.clear();
}

void TwinkLogs::PullFromLoggerts()
{
	std::lock_guard Lock(ILoggert::Mutex());
	for (auto& Loggert : Loggerts)
	{
		Loggert->LoggertStreamForPreview.seekg(0);
		Loggert->LoggertStreamForFile.seekg(0);

		LogPreview << Loggert->LoggertStreamForPreview.str();
		LogFile << Loggert->LoggertStreamForFile.str();

		Loggert->LoggertStreamForPreview.str("");
		Loggert->LoggertStreamForPreview.clear();
		
		Loggert->LoggertStreamForFile.str("");
		Loggert->LoggertStreamForFile.clear();
	}
}

void TwinkLogs::Render()
{
	using namespace ImGui;

	PullFromLoggerts();

	if (not Visible) return;

	if (not Begin("Logs##Twinkie", &Visible, ImGuiWindowFlags_MenuBar | TwinkUiState::DefaultWindowFlags()))
	{
		End();
		return;
	}

	if (BeginMenuBar())
	{
		if (MenuItem("Clear"))
		{
			LogPreview.str("");
			LogPreview.clear();
		}

		EndMenuBar();
	}

	auto LastPos = LogPreview.tellg();
	LogPreview.seekg(0);

	std::string Line;
	while (std::getline(LogPreview, Line))
	{
		Text(Line.c_str());
	}

	// clear doesn't clear the stream and i think someone deserves a real good firing from the c++ standard committee
	// clear removes any flags like "is eof" and "has read failed"
	LogPreview.clear();
	LogPreview.seekg(LastPos);

	End();
}

void TwinkLogs::OpenLogFile(const std::filesystem::path& Folder, const std::filesystem::path& PreviousFolder)
{
	std::string Name = std::format("Twinkie{}.log", GetGameName());
	std::string OldName = std::format("Twinkie{}-Old.log", GetGameName());

	std::error_code Error;
	std::filesystem::rename(PreviousFolder / OldName, Folder / OldName, Error);
	std::filesystem::rename(PreviousFolder / Name, Folder / Name, Error);
	std::filesystem::rename(Folder / Name, Folder / OldName, Error);

	LogFile.open(Folder / Name, std::ios::out, _SH_DENYWR);

	std::lock_guard Lock(ILoggert::Mutex());
	for (auto& Loggert : Loggerts)
	{
		LogFile << Loggert->LoggertStreamForFile.str();
		Loggert->LoggertStreamForFile.str("");
		Loggert->LoggertStreamForFile.clear();
	}
	LogFile.flush();
	ILoggert::FileSink = &LogFile;
}