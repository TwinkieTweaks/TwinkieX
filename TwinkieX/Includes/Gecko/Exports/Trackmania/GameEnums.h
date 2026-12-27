#pragma once
#include <Trackmania/TMTypes.h>
#include <string>
#include <string_view>
#include <vector>

class asIScriptEngine;
class asITypeInfo;

namespace Gecko::Exports::Trackmania::GameEnums
{
	std::string TypeName(std::string_view RawName);
	std::string ValueName(std::string_view RawName, uint32_t Index);

	void Register(asIScriptEngine* Engine);
	void Clear();

	std::string MemberType(const CMwMemberInfo* Member);
	std::string ParamType(uint32_t EnumId);
	std::vector<std::string> ValueNames(const CMwMemberInfo* Member);
	bool Exists(const std::string& Type);
	bool IsGameEnum(const asITypeInfo* Type);
}
