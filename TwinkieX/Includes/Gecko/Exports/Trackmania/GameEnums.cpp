#include "pch.h"
#include "GameEnums.h"
#include <Gecko/Gecko.h>
#include <Twinkie/Twinkie.h>
#include <algorithm>
#include <functional>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace Gecko::Exports::Trackmania::GameEnums
{
	static constexpr std::string_view ScopeSeparator = "::";
	static constexpr std::string_view UnnamedEnum = "UnnamedEnum";

	struct SharedValue
	{
		std::string Name;
		std::optional<uint32_t> Value;
	};

	static std::unordered_map<std::string, std::vector<std::string>> s_Enums;
	static std::unordered_map<std::string, std::vector<SharedValue>> s_UnnamedEnums;
	static std::vector<std::string> s_EnumOrder;
	static std::unordered_map<const CMwMemberInfo*, std::string> s_MemberTypes;
	static std::unordered_map<uint32_t, std::string> s_ParamTypes;
	static std::unordered_set<const asITypeInfo*> s_ScriptTypes;

	static std::string ToIdentifier(std::string_view Value)
	{
		std::string Identifier;
		for (char Char : Value)
		{
			bool IsLetter = (Char >= 'a' and Char <= 'z') or (Char >= 'A' and Char <= 'Z');
			bool IsDigit = Char >= '0' and Char <= '9';
			if (IsDigit and Identifier.empty()) Identifier += '_';

			if (IsLetter or IsDigit) Identifier += Char;
			else if (Char == '+') Identifier += 'P';
			else if (Char == '-') Identifier += 'N';
			else if (Char == '*') Identifier += 'A';
			else if (Char == '>') Identifier += 'G';
			else if (Char == '<') Identifier += 'L';
			else Identifier += '_';
		}
		return Identifier;
	}

	static std::string Join(std::string_view Scope, std::string_view Name)
	{
		return Scope.empty() ? std::string(Name) : std::format("{}{}{}", Scope, ScopeSeparator, Name);
	}

	static std::pair<std::string_view, std::string_view> SplitScope(std::string_view Name)
	{
		size_t ScopeEnd = Name.rfind(ScopeSeparator);
		if (ScopeEnd == std::string_view::npos) return { {}, Name };
		return { Name.substr(0, ScopeEnd), Name.substr(ScopeEnd + ScopeSeparator.size()) };
	}

	std::string TypeName(std::string_view RawName)
	{
		if (RawName.ends_with(ScopeSeparator)) RawName.remove_suffix(ScopeSeparator.size());
		if (RawName.empty()) return std::string(UnnamedEnum);

		auto [Scope, Name] = SplitScope(RawName);
		std::string Identifier = ToIdentifier(Name);
		return Join(Scope, Identifier.starts_with('E') ? Identifier : "E" + Identifier);
	}

	std::string ValueName(std::string_view RawName, uint32_t Index)
	{
		std::string Label(RawName);
		bool HasNote = false;
		for (size_t Open = Label.find('('); Open != std::string::npos; Open = Label.find('('))
		{
			size_t Close = Label.find(')', Open);
			if (Close == std::string::npos) break;
			Label.erase(Open, Close - Open + 1);
			HasNote = true;
		}
		if (HasNote)
		{
			Label.erase(0, (std::min)(Label.find_first_not_of(' '), Label.size()));
			Label.erase(Label.find_last_not_of(' ') + 1);
		}
		return Label.empty() ? std::format("_{:02x}", Index) : ToIdentifier(Label);
	}

	static std::vector<std::string> ReadValueNames(const CMwEnumView& View)
	{
		std::vector<std::string> Names;
		std::unordered_set<std::string> Used;
		for (uint32_t Idx = 0; Idx < View.ValueCount; Idx++)
		{
			const char* RawName = View.GetValueName(Idx);
			std::string Name = ValueName(RawName ? RawName : "", Idx);
			if (Used.contains(Name)) Name += std::format("_{:02x}", Idx);
			Used.insert(Name);
			Names.push_back(std::move(Name));
		}
		return Names;
	}

	static bool AddValues(const std::string& Type, const std::vector<std::string>& Values)
	{
		auto [Enum, IsNew] = s_Enums.try_emplace(Type, Values);
		if (IsNew)
		{
			s_EnumOrder.push_back(Type);
			return true;
		}

		size_t Shared = (std::min)(Enum->second.size(), Values.size());
		if (not std::equal(Values.begin(), Values.begin() + (ptrdiff_t)Shared, Enum->second.begin())) return false;
		if (Values.size() > Enum->second.size()) Enum->second = Values;
		return true;
	}

	static std::string AddUnnamedEnum(const std::string& ClassName, const std::vector<std::string>& Names)
	{
		std::string Type = Join(ClassName, UnnamedEnum);
		AddValues(Type, {});

		std::vector<SharedValue>& Values = s_UnnamedEnums[Type];
		for (uint32_t Idx = 0; Idx < Names.size(); Idx++)
		{
			auto Found = std::ranges::find(Values, Names[Idx], &SharedValue::Name);
			if (Found == Values.end()) Values.push_back({ Names[Idx], Idx });
			else if (Found->Value != Idx) Found->Value.reset();
		}
		return Type;
	}

	static std::string AddEnum(const CMwEnumView& View, const std::string& ClassName, const char* MemberName)
	{
		std::string Type = TypeName(View.TypeName ? View.TypeName : "");
		std::vector<std::string> Values = ReadValueNames(View);
		if (Type == UnnamedEnum) return AddUnnamedEnum(ClassName, Values);

		if (SplitScope(Type).first.empty()) Type = Join(ClassName, Type);
		if (AddValues(Type, Values)) return Type;

		std::string MemberEnum = MemberName and *MemberName ? Join(ClassName, "E" + ToIdentifier(MemberName)) : std::string();
		return not MemberEnum.empty() and AddValues(MemberEnum, Values) ? MemberEnum : std::string();
	}

	static void ForEachClass(const std::function<void(CMwClassInfo*)>& Visit)
	{
		for (CMwEngineInfo* GameEngine : gTwinkie.TrackmaniaMgr.GetEngineManager()->Engines)
		{
			if (not GameEngine) continue;
#ifdef X86
			for (uint32_t Idx = 0; Idx < GameEngine->ClassesAmount; Idx++)
			{
				CMwClassInfo* Class = GameEngine->Classes[Idx];
#else
			for (CMwClassInfo* Class : GameEngine->Classes)
			{
#endif
				if (Class) Visit(Class);
			}
		}
	}

	static void ForEachMember(CMwClassInfo* Class, const std::function<void(CMwMemberInfo*)>& Visit)
	{
		for (uint32_t Idx = 0; Class->GetMembers() and Idx < Class->GetMembersAmount(); Idx++)
		{
			if (CMwMemberInfo* Member = Class->GetMembers()[Idx]) Visit(Member);
		}
	}

#ifdef X64
	static std::string AddEnumInfo(const CMwEnumInfo* Info, const CMwClassInfo* User, const std::unordered_map<uint32_t, std::string>& ClassNames)
	{
		if (not Info->EnumName or not *Info->EnumName) return {};
		auto Owner = ClassNames.find(Info->EnumOwnerClassId);
		if (Owner == ClassNames.end() and Info->EnumOwnerClassId != CMwEnumInfo::NO_OWNER) return {};
		std::string Scope = Owner != ClassNames.end() ? Owner->second : std::string(SplitScope(User->ClassName).first);
		return AddEnum(CMwEnumView{ Info->EnumName, Info->EnumValueNames, Info->EnumValueCount }, Scope, nullptr);
	}

	static const CMwEnumInfo* FindSharedEnums()
	{
		std::unordered_set<const CMwEnumInfo*> Tables;
		ForEachClass([&](CMwClassInfo* Class)
		{
			ForEachMember(Class, [&](CMwMemberInfo* Member)
			{
				if (not CMwMemberInfo::IsEnum(Member->GetType())) return;
				auto MemberAsEnum = (const CMwMemberInfoEnum*)Member;
				if (MemberAsEnum->EnumInfo and CMwEnumInfo::IsSharedId(MemberAsEnum->EnumID)) Tables.insert(MemberAsEnum->EnumInfo - CMwEnumInfo::SharedIndex(MemberAsEnum->EnumID));
			});
		});
		return Tables.size() == 1 ? *Tables.begin() : nullptr;
	}
#endif

	static void Collect()
	{
#ifdef X64
		std::unordered_map<uint32_t, std::string> ClassNames;
		ForEachClass([&](CMwClassInfo* Class) { ClassNames.emplace(Class->ClassID, Class->GetName()); });

		ForEachClass([&](CMwClassInfo* Class)
		{
			for (uint32_t Idx = 0; Class->ClassEnums and Idx < Class->ClassEnumsCount; Idx++)
			{
				if (const CMwEnumInfo* Info = Class->ClassEnums[Idx]) s_ParamTypes[Class->ClassID + Idx] = AddEnumInfo(Info, Class, ClassNames);
			}
		});

		const CMwEnumInfo* SharedEnums = FindSharedEnums();
#endif

		ForEachClass([&](CMwClassInfo* Class)
		{
			ForEachMember(Class, [&](CMwMemberInfo* Member)
			{
				CMwEnumView View = Member->GetEnumView();
#ifdef X64
				if (Member->GetType() == CMwMemberInfo::PROC)
				{
					for (const CMwMemberInfoProc::Param& Param : ((CMwMemberInfoProc*)Member)->GetParams())
					{
						uint32_t EnumId = Param.Type.AdditionalInfo;
						if (Param.Type.Kind != CMwMemberInfoProc::Type::ENUM or not CMwEnumInfo::IsSharedId(EnumId) or not SharedEnums or s_ParamTypes.contains(EnumId)) continue;
						s_ParamTypes[EnumId] = AddEnumInfo(SharedEnums + CMwEnumInfo::SharedIndex(EnumId), Class, ClassNames);
					}
					return;
				}
				if (View.EnumInfo)
				{
					std::string Type = AddEnumInfo(View.EnumInfo, Class, ClassNames);
					if (not Type.empty())
					{
						s_MemberTypes[Member] = Type;
						return;
					}
				}
				if (CMwMemberInfo::IsEnumArray(Member->GetType())) return;
#endif
				if (CMwMemberInfo::IsEnum(Member->GetType())) s_MemberTypes[Member] = AddEnum(View, Class->GetName(), Member->GetName().c_str());
			});
		});
	}

	void Register(asIScriptEngine* Engine)
	{
		Clear();
		Collect();

		std::unordered_set<std::string> Failed;
		for (const std::string& Type : s_EnumOrder)
		{
			auto [Scope, Name] = SplitScope(Type);
			std::string TypeIdentifier(Name);
			Engine->SetDefaultNamespace(std::string(Scope).c_str());

			int TypeId = Engine->RegisterEnum(TypeIdentifier.c_str());
			if (TypeId < 0)
			{
				LoggertAngelscript.warn(LogFormat("Couldn't register the enum {}: {}", Type, TypeId));
				Failed.insert(Type);
				continue;
			}
			s_ScriptTypes.insert(Engine->GetTypeInfoById(TypeId));

			auto RegisterValue = [&](std::string& ValueName, uint32_t Value)
			{
				if (Engine->ParseToken(ValueName.c_str()) != asTC_IDENTIFIER) ValueName.insert(0, 1, '_');
				Engine->RegisterEnumValue(TypeIdentifier.c_str(), ValueName.c_str(), (asINT64)Value);
			};

			std::vector<std::string>& Values = s_Enums[Type];
			for (uint32_t Idx = 0; Idx < Values.size(); Idx++) RegisterValue(Values[Idx], Idx);

			auto Unnamed = s_UnnamedEnums.find(Type);
			if (Unnamed == s_UnnamedEnums.end()) continue;
			for (SharedValue& Shared : Unnamed->second)
			{
				if (Shared.Value) RegisterValue(Shared.Name, *Shared.Value);
			}
		}
		Engine->SetDefaultNamespace("");

		auto HasFailed = [&](const auto& Entry) { return Entry.second.empty() or Failed.contains(Entry.second); };
		std::erase_if(s_MemberTypes, HasFailed);
		std::erase_if(s_ParamTypes, HasFailed);
	}

	void Clear()
	{
		s_Enums.clear();
		s_UnnamedEnums.clear();
		s_EnumOrder.clear();
		s_MemberTypes.clear();
		s_ParamTypes.clear();
		s_ScriptTypes.clear();
	}

	std::string MemberType(const CMwMemberInfo* Member)
	{
		auto Found = s_MemberTypes.find(Member);
		return Found != s_MemberTypes.end() ? Found->second : std::string();
	}

	std::string ParamType(uint32_t EnumId)
	{
		auto Found = s_ParamTypes.find(EnumId);
		return Found != s_ParamTypes.end() ? Found->second : std::string();
	}

	std::vector<std::string> ValueNames(const CMwMemberInfo* Member)
	{
		auto Found = s_Enums.find(MemberType(Member));
		if (Found != s_Enums.end() and not Found->second.empty()) return Found->second;
		return Member ? ReadValueNames(Member->GetEnumView()) : std::vector<std::string>();
	}

	bool Exists(const std::string& Type)
	{
		return s_Enums.contains(Type);
	}

	bool IsGameEnum(const asITypeInfo* Type)
	{
		return s_ScriptTypes.contains(Type);
	}
}
