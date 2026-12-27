Unicode true
!ifndef APP_VERSION
  !error "Pass /DAPP_VERSION from the CMake build"
!endif
Name "XandMe Equalizer"
OutFile "..\dist\XandMe-Equalizer-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\Programs\XandMe Equalizer"
RequestExecutionLevel user
SetCompressor /SOLID zlib
Icon "..\assets\XandMe.ico"
UninstallIcon "..\assets\XandMe.ico"
ShowInstDetails show
ShowUninstDetails show
!include "LogicLib.nsh"
!include "x64.nsh"
!include "MUI2.nsh"
!define MUI_ICON "..\assets\XandMe.ico"
!define MUI_UNICON "..\assets\XandMe.ico"
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\XandMe Equalizer.exe"
!define MUI_FINISHPAGE_RUN_NOTCHECKED
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Indonesian"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\XandMeEqualizer"
!define RUN "Software\Microsoft\Windows\CurrentVersion\Run"

Function .onInit
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\XandMe Equalizer"
  IfFileExists "$INSTDIR\XandMe Equalizer.exe" 0 +3
    MessageBox MB_OK "XandMe sudah terpasang. Copot versi lama sebelum memasang ulang." /SD IDOK
    Abort
FunctionEnd
Section
  SetShellVarContext current
  SetRegView 64
  SetOutPath "$INSTDIR"
  File "..\dist\XandMe Equalizer.exe"
  File "..\build\JUCE.md"
  File "..\build\Steinberg.txt"
  File "..\build\RNNoise.txt"
  File "..\build\SpeexDSP.txt"
  File "..\REFERENCES.md"
  File "..\LICENSE-Lucide.txt"
  File "..\obs\XandMe-OBS.lua"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\XandMe Equalizer.lnk" "$INSTDIR\XandMe Equalizer.exe"
  CreateShortcut "$DESKTOP\XandMe Equalizer.lnk" "$INSTDIR\XandMe Equalizer.exe"
  WriteRegStr HKCU "${ARP}" "DisplayName" "XandMe Equalizer"
  WriteRegStr HKCU "${ARP}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${ARP}" "DisplayIcon" "$INSTDIR\XandMe Equalizer.exe"
  WriteRegStr HKCU "${ARP}" "Publisher" "XandMe"
  WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${ARP}" "NoModify" 1
  WriteRegDWORD HKCU "${ARP}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  SetShellVarContext current
  SetRegView 64
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\XandMe Equalizer"
  SetOutPath "$TEMP"
  IfFileExists "$INSTDIR\XandMe Equalizer.exe" 0 gone
  ExecWait '"$INSTDIR\XandMe Equalizer.exe" --quit' $1
  StrCpy $0 60
  retry:
    ClearErrors
    Delete "$INSTDIR\XandMe Equalizer.exe"
    IfErrors 0 gone
    Sleep 250
    IntOp $0 $0 - 1
    IntCmp $0 0 inuse inuse retry
  inuse:
    MessageBox MB_OK "Tutup XandMe Equalizer dan jalankan uninstaller kembali." /SD IDOK
    SetErrorLevel 12
    Abort
  gone:
  ReadRegStr $1 HKCU "${RUN}" "XandMe Equalizer"
  StrCmp $1 '"$INSTDIR\XandMe Equalizer.exe" --tray' 0 +2
    DeleteRegValue HKCU "${RUN}" "XandMe Equalizer"
  DeleteRegKey HKCU "${ARP}"
  Delete "$DESKTOP\XandMe Equalizer.lnk"
  Delete "$SMPROGRAMS\XandMe Equalizer.lnk"
  Delete "$APPDATA\XandMe Equalizer\session.xml"
  Delete "$APPDATA\XandMe Equalizer\running.marker"
  Delete "$APPDATA\XandMe Equalizer\scan-????????????????????????????????.xml"
  RMDir "$APPDATA\XandMe Equalizer"
  Delete "$INSTDIR\JUCE.md"
  Delete "$INSTDIR\RNNoise.txt"
  Delete "$INSTDIR\SpeexDSP.txt"
  Delete "$INSTDIR\Steinberg.txt"
  Delete "$INSTDIR\XandMe-OBS.lua"
  Delete "$INSTDIR\REFERENCES.md"
  Delete "$INSTDIR\LICENSE-Lucide.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  IfSilent done
  MessageBox MB_YESNO|MB_DEFBUTTON2 "VB-CABLE dipertahankan. Aplikasi lain mungkin memakainya. Buka daftar aplikasi Windows untuk meninjau penghapusannya secara terpisah?" IDNO done
    ExecShell "open" "ms-settings:appsfeatures"
  done:
SectionEnd
