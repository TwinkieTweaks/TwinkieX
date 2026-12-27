#pragma once
#include <Utils/Offsets.h>
#include <string>

class CMwNod;

#ifdef X86
namespace TwinkieX::Utils
{
	// Makes the game play the nod itself in solo mode, whether or not it was loaded from a file. Call it while the game is in its menus.
	// Returns false if the nod isn't a CConstructionChallenge.
	TWINKIEX_API bool PlayMapFromNod(CMwNod* Challenge);

	// Loads the map and plays it like PlayMapFromNod. The path is either absolute or inside the game's or the user's folder. A map outside of both is copied to the game's folder of downloaded maps first.
	// Returns false if the file isn't a map the game can load.
	TWINKIEX_API bool PlayMapFromFilePath(const std::string& Path);

	// Downloads the map into the game's folder of downloaded maps without blocking, then plays it like PlayMapFromFilePath.
	TWINKIEX_API void PlayMapFromUrl(const std::string& Url);
}
#endif
