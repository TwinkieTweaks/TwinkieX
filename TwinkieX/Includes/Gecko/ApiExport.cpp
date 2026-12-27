#include "pch.h"
#include "ApiExport.h"
#include <Gecko/Exports/Trackmania/Trackmania.h>
#include <Gecko/Exports/Trackmania/GameEnums.h>
#include <Twinkie/Twinkie.h>
#include <Utils/Folders.h>
#include <Version.h>
#include <chrono>
#include <cmath>
#include <fstream>
#include <unordered_set>

#pragma warning(disable : 4623 4626 4866 4868 5027)
#pragma warning(push, 0)
#include <nlohmann/json.hpp>
#pragma warning(pop)

namespace Gecko::ApiExport
{
	namespace GT = Exports::Trackmania;

	using Json = nlohmann::basic_json<nlohmann::ordered_map, std::vector, std::string, bool, int64_t, uint64_t, float>;

	static std::string_view Text(const char* Value)
	{
		return Value ? std::string_view(Value) : std::string_view();
	}

	static std::string Utf8(std::string_view Value)
	{
		if (Value.empty() or MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, Value.data(), (int)Value.size(), nullptr, 0) > 0) return std::string(Value);

		std::wstring Wide(Value.size(), L'\0');
		int Size = MultiByteToWideChar(1252, 0, Value.data(), (int)Value.size(), Wide.data(), (int)Wide.size());
		Wide.resize((size_t)(Size > 0 ? Size : 0));
		return GT::ToUtf8(Wide);
	}

	static std::string TypeDecl(asIScriptEngine* Engine, int TypeId)
	{
		std::string_view Decl = Text(Engine->GetTypeDeclaration(TypeId, true));
		return Decl.empty() or Decl.starts_with('<') ? "?" : std::string(Decl);
	}

	static std::string FunctionDecl(const asIScriptFunction* Function)
	{
		static constexpr std::string_view Accessor = " property";
		std::string Decl(Text(Function->GetDeclaration(false, false, true)));
		if (Decl.ends_with(Accessor)) Decl.resize(Decl.size() - Accessor.size());
		return Decl;
	}

	static std::string_view GroupOf(std::string_view Namespace, std::string_view Name)
	{
		static constexpr std::string_view MathTypes[] = { "vec2", "vec3", "vec4", "int2", "int3", "nat2", "nat3", "iso3", "iso4", "mat3", "mat4", "quat" };
		auto IsMath = [](std::string_view Type) { return std::find(std::begin(MathTypes), std::end(MathTypes), Type) != std::end(MathTypes); };

		if (Namespace.empty()) return IsMath(Name) ? "Math" : "Core";
		if (IsMath(Namespace)) return "Math";
		if (Namespace == "nvg") return "NanoVG";
		if (Namespace == "UI::Font") return "UI";
		return Namespace;
	}

	static void AddDocs(Json& Out, std::string_view Namespace, std::string_view Name)
	{
		Out["group"] = GroupOf(Namespace, Name);
		Out["desc"] = "";
		Out["flags"] = Json::array();
	}

	static void AddType(Json& Out, asIScriptEngine* Engine, const std::string& Prefix, int TypeId, asDWORD Flags)
	{
		if (asITypeInfo* Type = Engine->GetTypeInfoById(TypeId))
		{
			Out[Prefix + "typeid"] = TypeId;
			Out[Prefix + "typename"] = Text(Type->GetName());
		}
		Out[Prefix + "typedecl"] = TypeDecl(Engine, TypeId);
		Out[Prefix + "typeflags"] = Flags;
	}

	static void AddSignature(Json& Out, asIScriptEngine* Engine, const asIScriptFunction* Function)
	{
		asDWORD ReturnFlags = 0;
		int ReturnType = Function->GetReturnTypeId(&ReturnFlags);
		AddType(Out, Engine, "return", ReturnType, ReturnFlags);

		Json Args = Json::array();
		for (asUINT ArgIdx = 0; ArgIdx < Function->GetParamCount(); ArgIdx++)
		{
			int TypeId = 0;
			asDWORD Flags = 0;
			const char* Name = nullptr;
			const char* Default = nullptr;
			Function->GetParam(ArgIdx, &TypeId, &Flags, &Name, &Default);

			Json Arg;
			AddType(Arg, Engine, "", TypeId, Flags);
			Arg["name"] = Text(Name);
			if (Default) Arg["default"] = Default;
			Args.push_back(std::move(Arg));
		}
		Out["args"] = std::move(Args);
		Out["decl"] = FunctionDecl(Function);
	}

	static void AddNamespace(Json& Out, std::string_view Namespace)
	{
		if (not Namespace.empty()) Out["ns"] = Namespace;
	}

	static bool IsGameClass(std::string_view Name)
	{
		return GT::ClassNameToInfo.contains(std::string(Name));
	}

	static bool IsTemplateInstance(const asITypeInfo* Type)
	{
		asITypeInfo* SubType = Type->GetSubTypeCount() ? Type->GetSubType() : nullptr;
		return Type->GetSubTypeCount() and not (SubType and SubType->GetFlags() & asOBJ_TEMPLATE_SUBTYPE);
	}

	static Json BuildClass(asIScriptEngine* Engine, const asITypeInfo* Type)
	{
		std::string_view Namespace = Text(Type->GetNamespace());
		std::string_view Name = Text(Type->GetName());

		Json Out;
		AddNamespace(Out, Namespace);
		Out["id"] = Type->GetTypeId();
		Out["name"] = Name;
		AddDocs(Out, Namespace, Name);

		Json Behaviours = Json::array();
		for (asUINT Idx = 0; Idx < Type->GetBehaviourCount(); Idx++)
		{
			asEBehaviours Behaviour = asBEHAVE_CONSTRUCT;
			asIScriptFunction* Function = Type->GetBehaviourByIndex(Idx, &Behaviour);
			if (not Function) continue;

			Json Signature;
			Signature["name"] = std::format("$beh{}", (int)Behaviour);
			AddSignature(Signature, Engine, Function);

			Json Entry;
			Entry["type"] = (int)Behaviour;
			Entry["func"] = std::move(Signature);
			Behaviours.push_back(std::move(Entry));
		}
		Out["behaviors"] = std::move(Behaviours);

		Json Methods = Json::array();
		for (asUINT Idx = 0; Idx < Type->GetMethodCount(); Idx++)
		{
			asIScriptFunction* Function = Type->GetMethodByIndex(Idx);
			Json Method;
			Method["name"] = Text(Function->GetName());
			AddSignature(Method, Engine, Function);
			Methods.push_back(std::move(Method));
		}
		Out["methods"] = std::move(Methods);

		Json Properties = Json::array();
		for (asUINT Idx = 0; Idx < Type->GetPropertyCount(); Idx++)
		{
			const char* PropertyName = nullptr;
			int TypeId = 0;
			Type->GetProperty(Idx, &PropertyName, &TypeId);
			Json Property;
			AddType(Property, Engine, "", TypeId, 0);
			Property["name"] = Text(PropertyName);
			Properties.push_back(std::move(Property));
		}
		Out["props"] = std::move(Properties);
		return Out;
	}

	static Json BuildCore(asIScriptEngine* Engine)
	{
		Json Out;
		Out["op"] = OPENPLANET_VERSION " (" OPENPLANET_VERSION_GIT_BRANCH ", " OPENPLANET_BUILD_INFO ", " OPENPLANET_VERSION_GIT_COMMIT ")";
		Out["tx"] = TWINKIEX_VERSION;

		Json Functions = Json::array();
		for (asUINT Idx = 0; Idx < Engine->GetGlobalFunctionCount(); Idx++)
		{
			asIScriptFunction* Function = Engine->GetGlobalFunctionByIndex(Idx);
			std::string_view Namespace = Text(Function->GetNamespace());
			std::string_view Name = Text(Function->GetName());
			Json Entry;
			AddNamespace(Entry, Namespace);
			Entry["name"] = Name;
			AddSignature(Entry, Engine, Function);
			AddDocs(Entry, Namespace, Name);
			Functions.push_back(std::move(Entry));
		}
		Out["functions"] = std::move(Functions);

		Json Classes = Json::array();
		for (asUINT Idx = 0; Idx < Engine->GetObjectTypeCount(); Idx++)
		{
			asITypeInfo* Type = Engine->GetObjectTypeByIndex(Idx);
			if (Text(Type->GetNamespace()).empty() and IsGameClass(Text(Type->GetName()))) continue;
			if (not IsTemplateInstance(Type)) Classes.push_back(BuildClass(Engine, Type));
		}
		Out["classes"] = std::move(Classes);

		Json Enums = Json::array();
		for (asUINT Idx = 0; Idx < Engine->GetEnumCount(); Idx++)
		{
			asITypeInfo* Type = Engine->GetEnumByIndex(Idx);
			std::string_view Namespace = Text(Type->GetNamespace());
			std::string_view Name = Text(Type->GetName());
			if (GT::GameEnums::IsGameEnum(Type)) continue;

			Json Entry;
			AddNamespace(Entry, Namespace);
			Entry["id"] = Type->GetTypeId();
			Entry["name"] = Name;
			AddDocs(Entry, Namespace, Name);

			Json Values = Json::object();
			for (asUINT ValueIdx = 0; ValueIdx < Type->GetEnumValueCount(); ValueIdx++)
			{
				asINT64 Value = 0;
				std::string ValueName(Text(Type->GetEnumValueByIndex(ValueIdx, &Value)));
				Values[ValueName]["v"] = Value;
			}
			Entry["values"] = std::move(Values);
			Enums.push_back(std::move(Entry));
		}
		Out["enums"] = std::move(Enums);

		Json Funcdefs = Json::array();
		for (asUINT Idx = 0; Idx < Engine->GetFuncdefCount(); Idx++)
		{
			asITypeInfo* Type = Engine->GetFuncdefByIndex(Idx);
			std::string_view Namespace = Text(Type->GetNamespace());
			std::string_view Name = Text(Type->GetName());
			Json Entry;
			AddNamespace(Entry, Namespace);
			Entry["id"] = Type->GetTypeId();
			Entry["name"] = Name;
			AddDocs(Entry, Namespace, Name);
			AddSignature(Entry, Engine, Type->GetFuncdefSignature());
			Funcdefs.push_back(std::move(Entry));
		}
		Out["funcdefs"] = std::move(Funcdefs);

		Json Properties = Json::array();
		for (asUINT Idx = 0; Idx < Engine->GetGlobalPropertyCount(); Idx++)
		{
			const char* Name = nullptr;
			const char* Namespace = nullptr;
			int TypeId = 0;
			Engine->GetGlobalPropertyByIndex(Idx, &Name, &Namespace, &TypeId);
			Json Entry;
			AddType(Entry, Engine, "", TypeId, 0);
			AddNamespace(Entry, Text(Namespace));
			Entry["name"] = Text(Name);
			AddDocs(Entry, Text(Namespace), Text(Name));
			Properties.push_back(std::move(Entry));
		}
		Out["props"] = std::move(Properties);
		return Out;
	}

	struct ScriptMembers
	{
		std::unordered_map<std::string_view, int> Properties;
		std::unordered_map<std::string_view, asIScriptFunction*> Methods;

		explicit ScriptMembers(const asITypeInfo* Type)
		{
			if (not Type) return;
			for (asUINT Idx = 0; Idx < Type->GetPropertyCount(); Idx++)
			{
				const char* Name = nullptr;
				int TypeId = 0;
				Type->GetProperty(Idx, &Name, &TypeId);
				Properties.emplace(Text(Name), TypeId);
			}
			for (asUINT Idx = 0; Idx < Type->GetMethodCount(); Idx++)
			{
				asIScriptFunction* Function = Type->GetMethodByIndex(Idx);
				Methods.emplace(Text(Function->GetName()), Function);
			}
		}

		asIScriptFunction* Find(const std::string& Name) const
		{
			auto Found = Methods.find(Name);
			return Found == Methods.end() ? nullptr : Found->second;
		}
	};

	static std::string ProcArgs(asIScriptEngine* Engine, const asIScriptFunction* Function, CMwMemberInfo* Member)
	{
		std::vector<std::string> Names;
		bool HasReturn = false;
		for (const CMwMemberInfoProc::Param& Param : ((CMwMemberInfoProc*)Member)->GetParams())
		{
			if (not HasReturn and not (Param.Flags & CMwMemberInfoProc::PARAM_IN)) HasReturn = true;
			else Names.emplace_back(Text(Param.Name));
		}

		std::string Args;
		for (asUINT ArgIdx = 0; ArgIdx < Function->GetParamCount(); ArgIdx++)
		{
			int TypeId = 0;
			asDWORD Flags = 0;
			Function->GetParam(ArgIdx, &TypeId, &Flags);
			if (ArgIdx) Args += ", ";
			Args += TypeDecl(Engine, TypeId);
			if ((Flags & asTM_INOUTREF) == asTM_OUTREF) Args += "&out";
			if (ArgIdx < Names.size() and not Names[ArgIdx].empty()) Args += " " + Names[ArgIdx];
		}
		return Args;
	}

	static Json BuildGameEnum(const std::string& Name, const CMwEnumView& View)
	{
		Json Values = Json::array();
		for (uint32_t Idx = 0; Idx < View.ValueCount; Idx++) Values.push_back(Utf8(GT::GameEnums::ValueName(Text(View.GetValueName(Idx)), Idx)));

		Json Out;
		Out["n"] = Utf8(Name);
		Out["v"] = std::move(Values);
		return Out;
	}

#ifdef X64
	static Json RangeValue(float Value)
	{
		if (std::trunc(Value) == Value and std::abs(Value) < 1e15f) return (int64_t)Value;
		return Value;
	}
#endif

	static Json BuildMember(asIScriptEngine* Engine, const ScriptMembers& Script, CMwMemberInfo* Member, uint32_t Index)
	{
		std::string Name = Member->GetName();
		CMwMemberInfo::EType Type = Member->GetType();

		Json Out;
		Out["n"] = Utf8(Name);
		Out["i"] = Index;
		if (Type == CMwMemberInfo::ACTION)
		{
			Out["t"] = 0;
		}
		else if (Type == CMwMemberInfo::PROC)
		{
			asIScriptFunction* Function = Script.Find(Name);
			Out["t"] = 1;
			Out["r"] = Function ? TypeDecl(Engine, Function->GetReturnTypeId()) : std::string("UnknownType");
			Out["a"] = Function ? Utf8(ProcArgs(Engine, Function, Member)) : std::string();
		}
		else
		{
			auto Property = Script.Properties.find(Name);
			asIScriptFunction* Getter = Script.Find("get_" + Name);

			std::string TypeName = "UnknownType";
			if (Property != Script.Properties.end()) TypeName = TypeDecl(Engine, Property->second);
			else if (Getter) TypeName = TypeDecl(Engine, Getter->GetReturnTypeId());

			Out["t"] = TypeName;
			if (TwinkTrackmania::IsReadOnly(Member)) Out["c"] = 1;
#ifdef X64
			if (Type == CMwMemberInfo::REALRANGE)
			{
				auto Range = (const CMwMemberInfoRealRange*)Member;
				if (std::isfinite(Range->ValueMin) and std::isfinite(Range->ValueMax)) Out["r"] = Json::array({ RangeValue(Range->ValueMin), RangeValue(Range->ValueMax) });
			}
			else if (Type == CMwMemberInfo::INTRANGE)
			{
				auto Range = (const CMwMemberInfoIntRange*)Member;
				Out["r"] = Json::array({ Range->ValueMin, Range->ValueMax });
			}
			else if (Type == CMwMemberInfo::NATURALRANGE)
			{
				auto Range = (const CMwMemberInfoIntRange*)Member;
				Out["r"] = Json::array({ (uint32_t)Range->ValueMin, (uint32_t)Range->ValueMax });
			}
#endif
			if (CMwMemberInfo::IsEnum(Type))
			{
				CMwEnumView View = Member->GetEnumView();
				bool IsNamed = View.TypeName and *View.TypeName;
				Out["e"] = BuildGameEnum(IsNamed ? GT::GameEnums::TypeName(View.TypeName) : TypeName.substr(TypeName.rfind(':') + 1), View);
			}
		}
#ifdef X64
		if (Member->MemberFlags2 & CMwMemberInfo::SCRIPT_API) Out["m"] = 1;
#endif
		return Out;
	}

	static Json BuildGameClass(asIScriptEngine* Engine, CMwClassInfo* Class)
	{
		std::string Name = Class->GetName();
		Json Out;
		Out["i"] = std::format("{:X}", Class->ClassID);
#ifdef X64
		Out["s"] = Class->Size;
#endif
		if (Class->GetCtorFn()) Out["c"] = 1;
		if (Class->ParentClassInfo) Out["p"] = Class->ParentClassInfo->GetName();
#ifdef X64
		if (Class->FileExtName and *Class->FileExtName) Out["f"] = Utf8(Class->FileExtName);
		if (const CMwClassDescription* Description = Class->Description)
		{
			Json Members = Json::array();
			for (uint32_t Idx = 0; Description->Members and Idx < Description->MembersAmount; Idx++)
			{
				const CMwMemberDescription& Member = Description->Members[Idx];
				Members.push_back(Json::array({ Member.MemberID & 0xFFF, Utf8(Text(Member.Text)), Member.Unknown, Member.Unknown2 }));
			}

			Json Entry;
			if (Description->Text) Entry["d"] = Utf8(Description->Text);
			Entry["o"] = std::move(Members);
			Out["d"] = std::move(Entry);
		}
		if (Class->ClassEnums and Class->ClassEnumsCount)
		{
			Json Enums = Json::array();
			for (uint32_t Idx = 0; Idx < Class->ClassEnumsCount; Idx++)
			{
				const CMwEnumInfo* Enum = Class->ClassEnums[Idx];
				if (Enum) Enums.push_back(BuildGameEnum(GT::GameEnums::TypeName(Text(Enum->EnumName)), CMwEnumView{ Enum->EnumName, Enum->EnumValueNames, Enum->EnumValueCount, Enum }));
			}
			Out["e"] = std::move(Enums);
		}
#endif
		if (Class->GetMembers() and Class->GetMembersAmount())
		{
			ScriptMembers Script(Engine->GetTypeInfoByName(Name.c_str()));
			Json Members = Json::array();
			for (uint32_t Idx = 0; Idx < Class->GetMembersAmount(); Idx++)
			{
				if (CMwMemberInfo* Member = Class->GetMembers()[Idx]) Members.push_back(BuildMember(Engine, Script, Member, Idx));
			}
			uint32_t UnlistedIndex = Class->GetMembersAmount();
			for (const std::string& Member : GT::UnlistedMembers(Name))
			{
				auto Property = Script.Properties.find(Member);
				asIScriptFunction* Getter = Script.Find("get_" + Member);
				if (Property == Script.Properties.end() and not Getter) continue;

				Json Entry;
				Entry["n"] = Member;
				Entry["i"] = UnlistedIndex++;
				Entry["t"] = TypeDecl(Engine, Getter ? Getter->GetReturnTypeId() : Property->second);
				if (Getter) Entry["c"] = 1;
				Members.push_back(std::move(Entry));
			}
			Out["m"] = std::move(Members);
		}
		return Out;
	}

	std::string GameBuildDate()
	{
		auto Base = (const uint8_t*)GetModuleHandleW(nullptr);
		auto Headers = (const IMAGE_NT_HEADERS*)(Base + ((const IMAGE_DOS_HEADER*)Base)->e_lfanew);
		return std::format("{:%Y-%m-%d %H:%M:%S}", std::chrono::sys_seconds(std::chrono::seconds(Headers->FileHeader.TimeDateStamp)));
	}

	static Json BuildGame(asIScriptEngine* Engine)
	{
		Json Out;
		Out["op"] = OPENPLANET_VERSION;
		Out["mp"] = GameBuildDate();
		Out["tx"] = TWINKIEX_VERSION;
		Out["game"] = GetGameName();

		Json Namespaces = Json::object();
		for (CMwEngineInfo* GameEngine : gTwinkie.TrackmaniaMgr.GetEngineManager()->Engines)
		{
			if (not GameEngine) continue;

			std::vector<CMwClassInfo*> Classes;
#ifdef X86
			for (uint32_t Idx = 0; Idx < GameEngine->ClassesAmount; Idx++)
			{
				CMwClassInfo* Class = GameEngine->Classes[Idx];
#else
			for (CMwClassInfo* Class : GameEngine->Classes)
			{
#endif
				if (not Class) continue;
				auto Registered = GT::ClassNameToInfo.find(Class->GetName());
				if (Registered != GT::ClassNameToInfo.end() and Registered->second == Class) Classes.push_back(Class);
			}
			if (Classes.empty()) continue;

			Json Entries;
			for (CMwClassInfo* Class : Classes) Entries[Class->GetName()] = BuildGameClass(Engine, Class);
			Namespaces[std::string(Text(GameEngine->EngineName))] = std::move(Entries);
		}
		Out["ns"] = std::move(Namespaces);
		return Out;
	}

	static bool HasContent(const std::filesystem::path& Path, const std::string& Content)
	{
		std::error_code Error;
		if (std::filesystem::file_size(Path, Error) != Content.size() or Error) return false;
		std::ifstream File(Path, std::ios::binary);
		std::string Existing(Content.size(), '\0');
		return File.read(Existing.data(), (std::streamsize)Existing.size()) and Existing == Content;
	}

	static void WriteIfChanged(const std::filesystem::path& Path, const std::string& Content)
	{
		if (HasContent(Path, Content)) return;

		std::ofstream File(Path, std::ios::binary | std::ios::trunc);
		if (not File.write(Content.data(), (std::streamsize)Content.size())) LoggertTwink.warn(LogFormat("Couldn't write {}", Path.string()));
	}

	void Write(asIScriptEngine* Engine, const std::filesystem::path& Folder)
	{
		auto Start = std::chrono::steady_clock::now();
		Folders::Ensure(Folder);
		WriteIfChanged(Folder / "TwinkieXCore.json", BuildCore(Engine).dump(-1, ' ', false, Json::error_handler_t::replace));
		WriteIfChanged(Folder / "TwinkieX.json", BuildGame(Engine).dump(-1, ' ', false, Json::error_handler_t::replace));
		LoggertTwink.print(LogFormat("Exported the script API to {} in {} ms", Folder.string(), LogMsSince(Start)));
	}
}
