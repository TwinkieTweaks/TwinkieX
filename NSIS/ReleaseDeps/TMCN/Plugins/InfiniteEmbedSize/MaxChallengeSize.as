// Max challenge size is the the maximum filesize that maps will be loaded for and played by a
// server. This does not impact anything on clients.

IntPtr GetMaxChallengeSizePtr()
{
	string pattern = "3B ?? ?? ?? ?? ?? 77 0F 33 C0";
	int patternOffset = 2;

	auto ptr = Dev::FindPattern(pattern);
	if (ptr == 0) {
		warn("Unable to find max challenge size pointer!");
		return 0;
	}

	int ptrOffset = Dev::ReadInt32(ptr + patternOffset);
	return ptr + patternOffset + 4 + ptrOffset;
}
