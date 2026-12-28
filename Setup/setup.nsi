; TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

Unicode true
!include MUI2.nsh
!include LogicLib.nsh
!include nsDialogs.nsh
!include FileFunc.nsh
!include WordFunc.nsh
!include TextFunc.nsh
!ifndef VERSION
!define VERSION "1.0.0"
!endif
!define NAME "TWDSASMULTI Mod by Droopy"
!define KEY "Software\TWDSASMULTI"
!define UKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\TWDSASMULTI"
!define METADIR "skydance-interactive-the-walking-dead-saints-sinners-chapter-2-retribution"
!define GAMEDIR "The Walking Dead Saints & Sinners - Chapter 2 Retribution"
!define EXE "TWD\Binaries\Win64\TWD-Win64-Shipping.exe"
!ifndef LATEST
!define LATEST "https://github.com/DroopyDude/TWDSASMULTI/releases/download/Latest"
!endif
!define DISCORD "https://discord.gg/A5dEg4REcP"
Name "${NAME}"
OutFile "TWDSASMULTI_Setup-Base.exe"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
InstallDir ""
ShowInstDetails nevershow
ShowUninstDetails nevershow
BrandingText "TWDSASMULTI v${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${NAME}"
VIAddVersionKey "FileDescription" "TWDSASMULTI Setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Droopy"
Var Mode
Var Installed
Var KeepSaves
Var RbInstall
Var NewVer
Var NewZip
Var NewSum
Var Tools
Var Fresh
Var RbRemove
!define MUI_ICON "icon.ico"
!define MUI_UNICON "icon.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "head.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Welcome to TWDSASMULTI"
!define MUI_WELCOMEPAGE_TEXT "This adds co-op for up to 5 players to The Walking Dead: Saints && Sinners - Chapter 2: Retribution.$\r$\n$\r$\nYour singleplayer saves are never changed.$\r$\n$\r$\nPlease close the game, then click Next."
!insertmacro MUI_PAGE_WELCOME
Page custom ModePage ModeLeave
!define MUI_PAGE_CUSTOMFUNCTION_PRE DirPre
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE DirLeave
!define MUI_PAGE_HEADER_TEXT "Game folder"
!define MUI_PAGE_HEADER_SUBTEXT "Where Retribution is installed."
!define MUI_DIRECTORYPAGE_TEXT_TOP "We looked for the game in your Steam and Oculus libraries. If the folder below is wrong or empty, click Browse and pick the game's folder."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "Retribution folder"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "All done!"
!define MUI_FINISHPAGE_TEXT "$Mode"
!define MUI_FINISHPAGE_LINK "Join the Discord for help and updates"
!define MUI_FINISHPAGE_LINK_LOCATION "${DISCORD}"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

!macro GameRunning un
Function ${un}GameRunning
  again:
  nsExec::ExecToStack 'cmd /c tasklist /FI "IMAGENAME eq TWD-Win64-Shipping.exe" /NH | find /I "TWD-Win64"'
  Pop $0
  Pop $1
  ${If} $0 == "0"
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "The game is still running.$\r$\n$\r$\nClose it, then click Retry." /SD IDCANCEL IDRETRY again
    Abort
  ${EndIf}
FunctionEnd
!macroend
!insertmacro GameRunning ""
!insertmacro GameRunning "un."

!macro RemoveMod un
Function ${un}RemoveMod
  Delete "$INSTDIR\TWD\Content\Paks\TWDMP_P.pak"
  Delete "$INSTDIR\TWD\Binaries\Win64\XINPUT1_3.dll"
  Delete "$INSTDIR\TWD\Binaries\Win64\EOSSDK-Win64-Shipping.dll"
  Delete "$INSTDIR\TWD\Binaries\Win64\TWDMP_EOS.dat"
  Delete "$INSTDIR\TWD\Binaries\Win64\TWDMP*.log"
  ${If} ${FileExists} "$INSTDIR\TWD\Binaries\Win64\XINPUT1_3.dll.before_twdsasmulti"
    Rename "$INSTDIR\TWD\Binaries\Win64\XINPUT1_3.dll.before_twdsasmulti" "$INSTDIR\TWD\Binaries\Win64\XINPUT1_3.dll"
  ${EndIf}
  Delete "$INSTDIR\TWDSASMULTI\TWDSASMULTI.ini"
  Delete "$INSTDIR\TWDSASMULTI\TWDSASMULTI.log"
  Delete "$INSTDIR\TWDSASMULTI\LICENSE.txt"
  Delete /REBOOTOK "$INSTDIR\TWDSASMULTI\Setup.exe"
  Delete "$INSTDIR\TWDSASMULTI\Uninstall.exe"
  RMDir "$INSTDIR\TWDSASMULTI"
  SetShellVarContext current
  ${If} $KeepSaves != "1"
    FindFirst $0 $1 "$LOCALAPPDATA\TWD\Saved*"
    ${DoWhile} $1 != ""
      ${If} ${FileExists} "$LOCALAPPDATA\TWD\$1\SaveGames\*.*"
        Delete "$LOCALAPPDATA\TWD\$1\SaveGames\TWDMP_*"
        RMDir /r "$LOCALAPPDATA\TWD\$1\SaveGames\TWDMP_Saves"
        RMDir /r "$LOCALAPPDATA\TWD\$1\SaveGames\TWDMP_Players"
      ${EndIf}
      FindNext $0 $1
    ${Loop}
    FindClose $0
  ${EndIf}
  Delete "$SMPROGRAMS\TWDSASMULTI\Uninstall TWDSASMULTI.lnk"
  RMDir "$SMPROGRAMS\TWDSASMULTI"
  DeleteRegKey HKLM "${UKEY}"
  DeleteRegKey HKLM "${KEY}"
FunctionEnd
Function ${un}AskSaves
  StrCpy $KeepSaves "1"
  MessageBox MB_YESNO|MB_ICONQUESTION "Do you want to keep your multiplayer saves?" /SD IDYES IDYES +2
  StrCpy $KeepSaves "0"
FunctionEnd
!macroend
!insertmacro RemoveMod ""
!insertmacro RemoveMod "un."

Function CleanLine
  Exch $0
  Push $1
  ${Do}
    StrCpy $1 $0 1 -1
    ${If} $1 == "$\r"
    ${OrIf} $1 == "$\n"
    ${OrIf} $1 == " "
      StrCpy $0 $0 -1
    ${Else}
      ${ExitDo}
    ${EndIf}
  ${Loop}
  Pop $1
  Exch $0
FunctionEnd

Function CheckLatest
  ${If} $Fresh == "1"
    Return
  ${EndIf}
  StrCpy $NewVer ""
  InitPluginsDir
  nsExec::ExecToStack '"$Tools\curl.exe" -fsSL --proto =https --proto-redir =https --connect-timeout 8 --max-time 20 -o "$PLUGINSDIR\version.txt" "${LATEST}/version.txt"'
  Pop $0
  Pop $1
  ${If} $0 != "0"
    Return
  ${EndIf}
  ClearErrors
  FileOpen $2 "$PLUGINSDIR\version.txt" r
  FileRead $2 $3
  FileRead $2 $4
  FileRead $2 $5
  FileClose $2
  ${If} ${Errors}
    ClearErrors
  ${EndIf}
  Push $3
  Call CleanLine
  Pop $3
  Push $4
  Call CleanLine
  Pop $4
  Push $5
  Call CleanLine
  Pop $5
  StrLen $6 $5
  ${If} $6 != 64
    Return
  ${EndIf}
  ${WordFind} "$3" "." "#" $7
  ${If} $7 != 3
    Return
  ${EndIf}
  ${StrFilter} "$3" "1" "." "" $7
  ${If} $7 != $3
    Return
  ${EndIf}
  ${StrFilter} "$4" "12" "._-" "" $7
  ${If} $7 != $4
    Return
  ${EndIf}
  ${If} $4 == ""
    Return
  ${EndIf}
  StrCpy $NewVer $3
  StrCpy $NewZip $4
  StrCpy $NewSum $5
  StrCpy $Fresh "1"
FunctionEnd

Function GetLatest
  SetDetailsPrint both
  again:
  DetailPrint "Looking for the newest version..."
  Call CheckLatest
  ${If} $Fresh != "1"
    Goto bad
  ${EndIf}
  StrCpy $Fresh "0"
  DetailPrint "Downloading TWDSASMULTI v$NewVer..."
  RMDir /r "$PLUGINSDIR\new"
  Delete "$PLUGINSDIR\new.zip"
  CreateDirectory "$PLUGINSDIR\new"
  nsExec::ExecToStack '"$Tools\curl.exe" -fsSL --proto =https --proto-redir =https --connect-timeout 10 --max-time 900 -o "$PLUGINSDIR\new.zip" "${LATEST}/$NewZip"'
  Pop $0
  Pop $1
  ${If} $0 != "0"
    Goto bad
  ${EndIf}
  DetailPrint "Checking the download..."
  nsExec::ExecToStack 'cmd /c certutil -hashfile "$PLUGINSDIR\new.zip" SHA256 | findstr /I /X /C:"$NewSum"'
  Pop $0
  Pop $1
  ${If} $0 != "0"
    Goto bad
  ${EndIf}
  nsExec::ExecToStack '"$Tools\tar.exe" -xf "$PLUGINSDIR\new.zip" -C "$PLUGINSDIR\new"'
  Pop $0
  Pop $1
  ${If} $0 != "0"
    Goto bad
  ${EndIf}
  ${If} ${FileExists} "$PLUGINSDIR\new\TWD\Content\Paks\TWDMP_P.pak"
  ${AndIf} ${FileExists} "$PLUGINSDIR\new\TWD\Binaries\Win64\XINPUT1_3.dll"
  ${AndIf} ${FileExists} "$PLUGINSDIR\new\TWD\Binaries\Win64\EOSSDK-Win64-Shipping.dll"
  ${AndIf} ${FileExists} "$PLUGINSDIR\new\TWD\Binaries\Win64\TWDMP_EOS.dat"
    Return
  ${EndIf}
  bad:
  MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "The mod couldn't be downloaded from GitHub.$\r$\n$\r$\nCheck your internet, then click Retry.$\r$\n$\r$\nNothing was changed." /SD IDCANCEL IDRETRY again
  Abort
FunctionEnd

Function TryLibrary
  Exch $0
  ${If} $INSTDIR == ""
  ${AndIf} ${FileExists} "$0\steamapps\common\${GAMEDIR}\${EXE}"
    StrCpy $INSTDIR "$0\steamapps\common\${GAMEDIR}"
  ${EndIf}
  Pop $0
FunctionEnd

Function FindGame
  ReadRegStr $1 HKLM "SOFTWARE\WOW6432Node\Valve\Steam" "InstallPath"
  ${If} $1 == ""
    ReadRegStr $1 HKCU "Software\Valve\Steam" "SteamPath"
    ${WordReplace} "$1" "/" "\" "+" $1
  ${EndIf}
  ${If} $1 == ""
    Return
  ${EndIf}
  Push $1
  Call TryLibrary
  ClearErrors
  FileOpen $2 "$1\steamapps\libraryfolders.vdf" r
  ${If} ${Errors}
    Return
  ${EndIf}
  ${Do}
    ClearErrors
    FileRead $2 $3
    ${If} ${Errors}
      ${ExitDo}
    ${EndIf}
    ${WordFind} "$3" '"' "E+2" $4
    ${If} $4 == "path"
      ${WordFind} "$3" '"' "E+4" $5
      ${WordReplace} "$5" "\\" "\" "+" $5
      Push $5
      Call TryLibrary
    ${EndIf}
  ${Loop}
  FileClose $2
FunctionEnd

Function TryMeta
  Exch $0
  ${If} $INSTDIR == ""
  ${AndIf} ${FileExists} "$0\Software\${METADIR}\${EXE}"
    StrCpy $INSTDIR "$0\Software\${METADIR}"
  ${EndIf}
  Pop $0
FunctionEnd

Function MetaDrive
  Push "$9Meta Games"
  Call TryMeta
  Push "$9Oculus"
  Call TryMeta
  Push "$9Oculus Games"
  Call TryMeta
  Push "$9Games"
  Call TryMeta
  Push $0
FunctionEnd

Function FindMeta
  StrCpy $6 0
  ${Do}
    ClearErrors
    EnumRegKey $7 HKCU "Software\Oculus VR, LLC\Oculus\Libraries" $6
    ${If} $7 == ""
      ${ExitDo}
    ${EndIf}
    ReadRegStr $8 HKCU "Software\Oculus VR, LLC\Oculus\Libraries\$7" "OriginalPath"
    ${If} $8 != ""
      Push $8
      Call TryMeta
    ${EndIf}
    IntOp $6 $6 + 1
  ${Loop}
  Push "$PROGRAMFILES64\Oculus\Software"
  Call TryMeta
  Push "$PROGRAMFILES64\Meta Horizon\Software"
  Call TryMeta
  ${GetDrives} "HDD" "MetaDrive"
FunctionEnd

Function .onInit
  SetRegView 64
  ReadRegStr $INSTDIR HKLM "${KEY}" "GameDir"
  ReadRegStr $Installed HKLM "${KEY}" "Version"
  ${If} $INSTDIR != ""
  ${AndIfNot} ${FileExists} "$INSTDIR\${EXE}"
    StrCpy $INSTDIR ""
    StrCpy $Installed ""
  ${EndIf}
  ${If} $INSTDIR == ""
    Call FindGame
  ${EndIf}
  ${If} $INSTDIR == ""
    Call FindMeta
  ${EndIf}
  StrCpy $Tools "$SYSDIR"
  ${If} ${FileExists} "$WINDIR\Sysnative\curl.exe"
    StrCpy $Tools "$WINDIR\Sysnative"
  ${EndIf}
  StrCpy $Mode "install"
FunctionEnd

Function ModePage
  ${If} $Installed == ""
    Abort
  ${EndIf}
  Call CheckLatest
  !insertmacro MUI_HEADER_TEXT "TWDSASMULTI is already installed" "Choose what you'd like to do."
  nsDialogs::Create 1018
  Pop $0
  ${VersionCompare} "$NewVer" "$Installed" $1
  ${If} $NewVer == ""
    StrCpy $2 "Update or repair the mod (needs internet)"
  ${ElseIf} $1 == 1
    StrCpy $2 "Update from v$Installed to v$NewVer (recommended)"
  ${ElseIf} $1 == 0
    StrCpy $2 "Repair v$NewVer (put back any missing files)"
  ${Else}
    StrCpy $2 "Go back from v$Installed to v$NewVer"
  ${EndIf}
  ${NSD_CreateRadioButton} 10u 20u 90% 14u "$2"
  Pop $RbInstall
  ${NSD_CreateRadioButton} 10u 42u 90% 14u "Uninstall the mod"
  Pop $RbRemove
  ${NSD_Check} $RbInstall
  ${NSD_CreateLabel} 10u 72u 90% 30u "Updating keeps all of your multiplayer saves and settings."
  Pop $0
  nsDialogs::Show
FunctionEnd
Function ModeLeave
  ${NSD_GetState} $RbRemove $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Mode "remove"
    Call AskSaves
  ${Else}
    StrCpy $Mode "install"
  ${EndIf}
FunctionEnd
Function DirPre
  ${If} $Mode == "remove"
    Abort
  ${EndIf}
FunctionEnd
Function DirLeave
  ${If} ${FileExists} "$INSTDIR\TWD\Content\Paks\pakchunk12-WindowsNoEditor.pak"
  ${AndIfNot} ${FileExists} "$INSTDIR\TWD\Content\Paks\pakchunk18-WindowsNoEditor.pak"
    MessageBox MB_OK|MB_ICONEXCLAMATION "This is a Chapter 1 folder.$\r$\n$\r$\nTWDSASMULTI is built for Chapter 2: Retribution. Please choose your Chapter 2 folder."
    Abort
  ${EndIf}
  ${IfNot} ${FileExists} "$INSTDIR\${EXE}"
    MessageBox MB_OK|MB_ICONEXCLAMATION "This isn't the Retribution folder.$\r$\n$\r$\nSteam: right-click the game > Manage > Browse local files, then choose that folder here.$\r$\n$\r$\nOculus: look in your Meta library folder, inside Software, for the folder named ${METADIR}."
    Abort
  ${EndIf}
  FileOpen $2 "$INSTDIR\${EXE}" r
  FileSeek $2 60 SET
  FileReadByte $2 $3
  FileReadByte $2 $4
  IntOp $4 $4 * 256
  IntOp $3 $3 + $4
  IntOp $3 $3 + 8
  FileSeek $2 $3 SET
  FileReadByte $2 $3
  FileReadByte $2 $4
  FileReadByte $2 $5
  FileReadByte $2 $6
  FileClose $2
  StrCpy $3 "$3.$4.$5.$6"
  ${If} $3 != "143.158.101.100"
    MessageBox MB_OK|MB_ICONEXCLAMATION "This copy of the game isn't supported.$\r$\n$\r$\nTWDSASMULTI needs the up to date PC version of Chapter 2: Retribution, from Steam or Oculus."
    Abort
  ${EndIf}
FunctionEnd

Section
  AddSize 80000
  SetRegView 64
  Call GameRunning
  ${If} $Mode == "remove"
    Call RemoveMod
    StrCpy $Mode "TWDSASMULTI has been removed. Your game is back to normal.$\r$\n$\r$\nThanks for playing!$\r$\n- Droopy"
    Return
  ${EndIf}
  Call GetLatest
  ${If} $Installed == ""
  ${AndIf} ${FileExists} "$INSTDIR\TWD\Binaries\Win64\XINPUT1_3.dll"
  ${AndIfNot} ${FileExists} "$INSTDIR\TWD\Content\Paks\TWDMP_P.pak"
    Rename "$INSTDIR\TWD\Binaries\Win64\XINPUT1_3.dll" "$INSTDIR\TWD\Binaries\Win64\XINPUT1_3.dll.before_twdsasmulti"
  ${EndIf}
  ClearErrors
  CopyFiles /SILENT "$PLUGINSDIR\new\TWD\Content\Paks\TWDMP_P.pak" "$INSTDIR\TWD\Content\Paks"
  CopyFiles /SILENT "$PLUGINSDIR\new\TWD\Binaries\Win64\XINPUT1_3.dll" "$INSTDIR\TWD\Binaries\Win64"
  CopyFiles /SILENT "$PLUGINSDIR\new\TWD\Binaries\Win64\EOSSDK-Win64-Shipping.dll" "$INSTDIR\TWD\Binaries\Win64"
  CopyFiles /SILENT "$PLUGINSDIR\new\TWD\Binaries\Win64\TWDMP_EOS.dat" "$INSTDIR\TWD\Binaries\Win64"
  ${If} ${Errors}
    MessageBox MB_OK|MB_ICONSTOP "Some files couldn't be written. Close the game and Steam or the Meta app, then run this again."
    Abort
  ${EndIf}
  SetOutPath "$INSTDIR\TWDSASMULTI"
  File "/oname=LICENSE.txt" "LICENSE"
  ${If} $EXEPATH != "$INSTDIR\TWDSASMULTI\Setup.exe"
    CopyFiles /SILENT "$EXEPATH" "$INSTDIR\TWDSASMULTI\Setup.exe"
  ${EndIf}
  WriteINIStr "$INSTDIR\TWDSASMULTI\TWDSASMULTI.ini" "Mod" "Version" "$NewVer"
  WriteINIStr "$INSTDIR\TWDSASMULTI\TWDSASMULTI.ini" "Mod" "InstalledBy" "Setup"
  WriteUninstaller "$INSTDIR\TWDSASMULTI\Uninstall.exe"
  WriteRegStr HKLM "${KEY}" "GameDir" "$INSTDIR"
  WriteRegStr HKLM "${KEY}" "Version" "$NewVer"
  WriteRegStr HKLM "${UKEY}" "DisplayName" "${NAME}"
  WriteRegStr HKLM "${UKEY}" "DisplayVersion" "$NewVer"
  WriteRegStr HKLM "${UKEY}" "Publisher" "Droopy"
  WriteRegStr HKLM "${UKEY}" "DisplayIcon" "$INSTDIR\TWDSASMULTI\Uninstall.exe"
  WriteRegStr HKLM "${UKEY}" "UninstallString" '"$INSTDIR\TWDSASMULTI\Uninstall.exe"'
  WriteRegDWORD HKLM "${UKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UKEY}" "NoRepair" 1
  SetShellVarContext current
  CreateDirectory "$SMPROGRAMS\TWDSASMULTI"
  CreateShortcut "$SMPROGRAMS\TWDSASMULTI\Uninstall TWDSASMULTI.lnk" "$INSTDIR\TWDSASMULTI\Uninstall.exe"
  StrCpy $Mode "TWDSASMULTI v$NewVer is installed.$\r$\n$\r$\nStart the game as normal and choose Multiplayer on the main menu."
SectionEnd

Function un.onInit
  SetRegView 64
  ReadRegStr $INSTDIR HKLM "${KEY}" "GameDir"
  ${If} $INSTDIR == ""
    MessageBox MB_OK|MB_ICONEXCLAMATION "TWDSASMULTI isn't installed any more."
    Abort
  ${EndIf}
  Call un.AskSaves
FunctionEnd
Section "Uninstall"
  SetRegView 64
  Call un.GameRunning
  Call un.RemoveMod
SectionEnd
