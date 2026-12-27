!macro InstallPlugins
    SetOutPath "$INSTDIR\TwinkieX\Plugins"
    File /nonfatal /r /x .gitkeep "..\ReleaseDeps\Plugins\*.*"
    SetOutPath "$INSTDIR\TwinkieX\Scripts"
    File /r "..\ReleaseDeps\Scripts\*.*"
!macroend

!macro InstallGamePlugins GAME
    SetOutPath "$INSTDIR\TwinkieX\Plugins"
    File /r "..\ReleaseDeps\${GAME}\Plugins\*.*"
!macroend
