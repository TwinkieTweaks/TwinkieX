# Includes
Both this folder and `Vendor` are include directories, so include files by their path from either one (`<Gecko/ScriptManager.h>`, `<imgui/imgui.h>`).

| Folder | What it has |
| --- | --- |
| `Gecko` | The Angelscript engine: plugins, scripts and the API in `Gecko/Exports` |
| `ModuleApi` | The API for C++ modules, copied to the example SDK |
| `Modules` | `IModule` and the built-in modules |
| `Resources` | Embedded resources and license texts |
| `TMText` | Trackmania text formatting |
| `Trackmania` | Game types |
| `Twinkie` | Headers of the core, whose sources are in `TwinkieX/Twinkie` |
| `Utils` | Offsets, folders and architecture helpers |
| `Vendor` | Third-party libraries. Changes to one are listed in its `PATCHES.md` |
| `ZipArchive` | A wrapper around libzip |
