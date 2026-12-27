Patch Info from TwinkieX for TrackmaniaChina

TwinkieX for TMCN includes extra .exes that are patched versions from the normal Trackmania.exe included with TMCN.
Trackmania.exe itself is not changed.
Includes:
- TrackmaniaCN.exe: the normal Trackmania.exe in Chinese, without the time limit and the word censor, and with car skins that can be changed offline.
- TrackmaniaUS.exe: the same fixes, but the game is in English, and the Chinese car skins and stadium textures are off.

TrackmaniaUS.exe also needs GameData\updater_nochn.txt. The installer makes it from your GameData\updater_files.txt, and doesn't change the original.

Deleting these extra files does not change Twinkie's behavior, and are just simple byte-patches of the original .exe.

If you are skeptical, below are instructions on how to patch YOUR Trackmania.exe to the same TrackmaniaCN.exe/TrackmaniaUS.exe files shipped with Twinkie.
The offsets are positions in the file.
Open Trackmania.exe (MD5 1aaffc4227ba3fc4bd824de8e2aa2ac0) in a hex editor, and save the result under a new name.

For both files:
- Time limit: at 0x848b1e, change "c0 65 52 00" to "ff ff ff ff"
- Time limit: at 0x848b39, change "74 05" to "75 40"
- Word censor: at 0x1005f0, change "40 55 41" to "31 c0 c3"
- Car skins: at 0xadeecc, change "8b 45 df" to "31 c0 90"
- Car skins: at 0xae1bde, change "48 8b d8 48 85" to "e9 90 00 00 00"
- Car skins: at 0x8a1064, change "41 89 75 00" to "0f 1f 40 00"
- Car skins: at 0x9dc674, change "e8 07 d1 0a 00" to "0f 1f 44 00 00"

Only for TrackmaniaCN.exe (MD5 af0fdb66c777d5bf4480190f0fd10cc1):
- Time limit: at 0x848b6c, change "e8 3f 31 28 00" to "66 48 90 f2 90"
- Language: at 0x16885b8, change "65 00 6e 00 2d 00 55 00 53 00" to "7a 00 68 00 2d 00 43 00 4e 00"
- Language: at 0x1689260, change "65 00 6e 00 2d 00 75 00 73 00" to "7a 00 68 00 2d 00 43 00 4e 00"

Only for TrackmaniaUS.exe (MD5 8ec78725671e24fddc929db36734d0ea):
- Time limit: at 0x848b6c, change "e8 3f 31 28 00" to "f2 48 90 48 90"
- Language: at 0xfa994, change "74" to "75" (accepts a language file that doesn't match)
- Language: at 0x29da36, change "ff d0" to "90 90" (an extra check that closes the game otherwise)
- Language: at 0x1873e80, change "7a 68 2d 43 4e" to "65 6e 2d 55 53"
- Chinese car skins: at 0x9a0220, change "40" to "c3"
- Chinese stadium textures: at 0x81b87c, change "a8 f4 07 01" to "58 f6 02 01"
- Chinese stadium textures: at 0x18a5eb0, change "75 00 70 00 64 00 61 00 74 00 65 00 72 00 5f 00 66 00 69 00 6c 00 65 00 73 00 2e 00 74 00 78 00 74 00" to "75 00 70 00 64 00 61 00 74 00 65 00 72 00 5f 00 6e 00 6f 00 63 00 68 00 6e 00 2e 00 74 00 78 00 74 00"
- Then copy GameData\updater_files.txt to GameData\updater_nochn.txt, and in the copy move the whole <file> entry of Skins_Stadium_China.pak from the "Common" group to the "Titles" group

Have fun driving!
