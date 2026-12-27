#pragma once
#include <filesystem>
#include <string>

class asIScriptEngine;

namespace Gecko::ApiExport
{
	std::string GameBuildDate();
	void Write(asIScriptEngine* Engine, const std::filesystem::path& Folder);
}
