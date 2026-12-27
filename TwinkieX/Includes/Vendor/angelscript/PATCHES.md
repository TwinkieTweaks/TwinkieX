Behavior changes in AngelScript 2.39.0:
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_compiler.cpp: CompileRefCast lets an explicit cast from a registered type go through its opImplCast to CMwNod, so game classes can be cast to related classes
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_builder.cpp: ValidateVirtualProperty finds the matching get_/set_ accessor with FindAccessorPair instead of searching every function in the engine
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_scriptengine.cpp: looks for a type in the current config group by pointer before searching it by name
- TwinkieX/Includes/Vendor/angelscript/sdk/add_on/scriptarray/scriptarray.cpp: array methods are named like Openplanet's (InsertAt, InsertLast, RemoveAt, Length and so on), Length can be set, and SortNonConst is added
- TwinkieX/Includes/Vendor/angelscript/sdk/add_on/scriptdictionary/scriptdictionary.cpp: dictionary methods are named like Openplanet's (Set, Get, Exists, GetKeys and so on)

Build and warning changes:
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/*.cpp, sdk/add_on/**/*.cpp: include pch.h first
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_config.h, sdk/add_on/**: include AngelScript headers by their full path from Includes/Vendor
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/*.cpp: static_cast instead of reinterpret_cast between related types
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_builder.h, as_compiler.h, as_module.h, as_scriptengine.h: assignment operators are deleted
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_builder.cpp: method lists are taken by reference instead of copied
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_compiler.cpp: passes func->objectType != nullptr to CreateDataTypeFromNode
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_context.cpp: always uses the C++17 branch of the __cplusplus check
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/source/as_array.h: doesn't disable C4345
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/include/angelscript.h: disables C5243 and C4371 for the method pointer code
- TwinkieX/Includes/Vendor/angelscript/sdk/angelscript/include/angelscript.h, sdk/angelscript/source/as_generic.cpp, sdk/add_on/autowrapper/aswrappedcall.h: undefine GetObject from Windows.h
- TwinkieX/Includes/Vendor/angelscript/sdk/add_on/scriptfile/scriptfilesystem.h: undefines DeleteFile and CopyFile from Windows.h
- TwinkieX/Includes/Vendor/angelscript/sdk/add_on/scriptfile/scriptfilesystem.cpp: disables C6262
- TwinkieX/Includes/Vendor/angelscript/sdk/add_on/scriptstdstring/scriptstdstring.cpp: disables C4296
- TwinkieX/Includes/Vendor/angelscript/sdk/add_on/scriptarray/scriptarray.cpp: disables C4005 around one block
- TwinkieX/Includes/Vendor/angelscript/sdk/add_on/datetime/datetime.cpp: uses localtime_s and gmtime_s
