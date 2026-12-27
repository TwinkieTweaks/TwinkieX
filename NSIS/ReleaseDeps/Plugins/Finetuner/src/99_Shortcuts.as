enum ShortcutMode
{
	Toggle,
	Hold,
	InverseHold,
}

class Shortcut
{
	[Setting name="Use shortcut"] bool Enabled = false;
	[Setting] ShortcutMode Mode = ShortcutMode::Toggle;
	[Setting] VirtualKey Key;

	string ToString() { return Enabled ? tostring(Key) : ""; }

	bool GetNewValue(bool currentValue, bool down, VirtualKey key)
	{
		if (Enabled && key == Key) {
			switch (Mode) {
			case ShortcutMode::Toggle: if (down) { return !currentValue; } break;
			case ShortcutMode::Hold: return down;
			case ShortcutMode::InverseHold: return !down;
			}
		}
		return currentValue;
	}
}

[Setting category="Shortcuts" name="Render distance"]
Shortcut Setting_ZClipShortcut;

#if TMNEXT || TMU || ESWC
[Setting category="Shortcuts" name="LOD"]
Shortcut Setting_LODShortcut;
#endif

#if TMNEXT
[Setting category="Shortcuts" name="Decals"]
Shortcut Setting_DecalsShortcut;
#endif

[Setting category="Shortcuts" name="FPS"]
Shortcut Setting_FPSShortcut;

UI::InputBlocking OnKeyPress(bool down, VirtualKey key)
{
	Setting_ZClip = Setting_ZClipShortcut.GetNewValue(Setting_ZClip, down, key);
#if TMNEXT || TMU || ESWC
	Setting_LOD = Setting_LODShortcut.GetNewValue(Setting_LOD, down, key);
#endif
	Setting_FPS = Setting_FPSShortcut.GetNewValue(Setting_FPS, down, key);
#if TMNEXT
	Setting_Decals = Setting_DecalsShortcut.GetNewValue(Setting_Decals, down, key);
#endif
	return UI::InputBlocking::DoNothing;
}
