Changes in the Discord Game SDK:
- TwinkieX/Includes/Vendor/DiscordGameSDK/ffi.h: DiscordCreate is a function pointer instead of an import, so the DLL is optional
- TwinkieX/Includes/Vendor/DiscordGameSDK/types.cpp: defines the DiscordCreate pointer
- TwinkieX/Includes/Vendor/DiscordGameSDK/*.cpp: include pch.h first
