!include "LogicLib.nsh"

Var ListSource
Var ListIn
Var ListOut
Var ListByte
Var ListLine
Var ListPos
Var ListLineStart
Var ListPrefix
Var ListFileStart
Var ListInCommon
Var ListInsertAt
Var ListBlockStart
Var ListBlockEnd
Var ListMade

Function ReadListLine
    StrCpy $ListLineStart $ListPos
    StrCpy $ListLine ""
    ${Do}
        ClearErrors
        FileReadByte $ListIn $ListByte
        ${If} ${Errors}
            ${ExitDo}
        ${EndIf}
        IntOp $ListPos $ListPos + 1
        ${If} $ListByte == 10
            ${ExitDo}
        ${EndIf}
        ${If} $ListByte > 32
        ${OrIf} $ListLine != ""
            IntFmt $ListByte "%c" $ListByte
            StrCpy $ListLine "$ListLine$ListByte"
        ${EndIf}
    ${Loop}
FunctionEnd

Function CopyListBytes
    Exch $1
    Exch
    Exch $0
    FileSeek $ListIn $0 SET
    ${While} $0 < $1
        FileReadByte $ListIn $ListByte
        FileWriteByte $ListOut $ListByte
        IntOp $0 $0 + 1
    ${EndWhile}
    Pop $0
    Pop $1
FunctionEnd

!macro CopyListRange FROM TO
    Push ${FROM}
    Push ${TO}
    Call CopyListBytes
!macroend

Function MakeUpdaterCopy
    StrCpy $ListMade 0
    StrCpy $ListPos 0
    StrCpy $ListFileStart -1
    StrCpy $ListInCommon 0
    StrCpy $ListInsertAt -1
    StrCpy $ListBlockStart -1
    StrCpy $ListBlockEnd -1

    ClearErrors
    FileOpen $ListIn $ListSource r
    ${If} ${Errors}
        Return
    ${EndIf}

    ${Do}
        Call ReadListLine
        ${If} $ListPos == $ListLineStart
            ${ExitDo}
        ${EndIf}

        StrCpy $ListPrefix $ListLine 21
        ${If} $ListPrefix == '<group name="Titles">'
            StrCpy $ListInsertAt $ListPos
        ${ElseIf} $ListPrefix == '<group name="Common">'
            StrCpy $ListInCommon 1
        ${EndIf}

        StrCpy $ListPrefix $ListLine 8
        ${If} $ListPrefix == '</group>'
            StrCpy $ListInCommon 0
        ${EndIf}

        StrCpy $ListPrefix $ListLine 6
        ${If} $ListPrefix == '<file '
        ${OrIf} $ListPrefix == '<file>'
            StrCpy $ListFileStart $ListLineStart
        ${EndIf}

        StrCpy $ListPrefix $ListLine 44
        ${If} $ListPrefix == '<filename>Skins_Stadium_China.pak</filename>'
        ${AndIf} $ListInCommon == 1
            StrCpy $ListBlockStart $ListFileStart
        ${EndIf}

        StrCpy $ListPrefix $ListLine 7
        ${If} $ListPrefix == '</file>'
        ${AndIf} $ListBlockStart != -1
        ${AndIf} $ListBlockEnd == -1
            StrCpy $ListBlockEnd $ListPos
        ${EndIf}
    ${Loop}

    ${If} $ListInsertAt != -1
    ${AndIf} $ListBlockEnd != -1
        InitPluginsDir
        ClearErrors
        FileOpen $ListOut "$PLUGINSDIR\updater_nochn.txt" w
        ${If} $ListInsertAt < $ListBlockStart
            !insertmacro CopyListRange 0 $ListInsertAt
            !insertmacro CopyListRange $ListBlockStart $ListBlockEnd
            !insertmacro CopyListRange $ListInsertAt $ListBlockStart
            !insertmacro CopyListRange $ListBlockEnd $ListPos
        ${Else}
            !insertmacro CopyListRange 0 $ListBlockStart
            !insertmacro CopyListRange $ListBlockEnd $ListInsertAt
            !insertmacro CopyListRange $ListBlockStart $ListBlockEnd
            !insertmacro CopyListRange $ListInsertAt $ListPos
        ${EndIf}
        FileClose $ListOut
        ${IfNot} ${Errors}
            CreateDirectory "$INSTDIR\GameData"
            ClearErrors
            CopyFiles /SILENT "$PLUGINSDIR\updater_nochn.txt" "$INSTDIR\GameData\updater_nochn.txt"
            ${IfNot} ${Errors}
                StrCpy $ListMade 1
            ${EndIf}
        ${EndIf}
    ${EndIf}
    FileClose $ListIn
FunctionEnd

!macro InstallPatchedExes
    SetOutPath $INSTDIR
    File "..\ReleaseDeps\TMCN\TrackmaniaCN.exe"
    File "..\ReleaseDeps\TMCN\README.txt"

    StrCpy $ListSource "$INSTDIR\GameData\updater_files.txt"
    Call MakeUpdaterCopy
    ${If} $ListMade == 0
        ReadEnvStr $ListSource "ProgramData"
        StrCpy $ListSource "$ListSource\Trackmania\updater_files.txt"
        Call MakeUpdaterCopy
    ${EndIf}

    ${If} $ListMade == 1
        DetailPrint "Made GameData\updater_nochn.txt from $ListSource"
        File "..\ReleaseDeps\TMCN\TrackmaniaUS.exe"
    ${Else}
        MessageBox MB_OK|MB_ICONEXCLAMATION "TrackmaniaUS.exe was not installed. It needs a list made from GameData\updater_files.txt, and that file is missing or not the expected one. Everything else is installed normally." /SD IDOK
    ${EndIf}
!macroend
