Unicode true
!ifndef APP_VERSION
  !error "Pass /DAPP_VERSION from the CMake build"
!endif
Name "XandMe Equalizer"
!ifdef XM_ROLLBACK_TEST
  OutFile "..\build\XandMe-Equalizer-Rollback-Test.exe"
!else
  OutFile "..\dist\XandMe-Equalizer-Setup-x64.exe"
!endif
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

Var Stage
Var Backup
Var OldExists
Var SetupLock

; Upgrade only an owned installation containing exclusively our known program files.
; Unknown files are preserved, and the update is refused rather than moved or erased.
Function CheckOwned
  ReadRegStr $0 HKCU "${ARP}" "UninstallString"
  StrCmp $0 '"$INSTDIR\Uninstall.exe"' 0 unsafe
  IfFileExists "$INSTDIR\XandMe Equalizer.exe" 0 unsafe
  FindFirst $1 $2 "$INSTDIR\*"
  loop:
    StrCmp $2 "" clean
    StrCmp $2 "." next
    StrCmp $2 ".." next
    IfFileExists "$INSTDIR\$2\*.*" unsafeClose
    StrCmp $2 "XandMe Equalizer.exe" next
    StrCmp $2 "Uninstall.exe" next
    StrCmp $2 "JUCE.md" next
    StrCmp $2 "Steinberg.txt" next
    StrCmp $2 "RNNoise.txt" next
    StrCmp $2 "SpeexDSP.txt" next
    StrCmp $2 "REFERENCES.md" next
    StrCmp $2 "LICENSE-Lucide.txt" next
    StrCmp $2 "XandMe-OBS.lua" next
    Goto unsafeClose
  next:
    FindNext $1 $2
    Goto loop
  clean:
    FindClose $1
    Return
  unsafeClose:
    FindClose $1
  unsafe:
    SetErrorLevel 15
    MessageBox MB_OK "Folder instalasi berisi berkas tidak dikenal atau bukan milik XandMe. Tidak ada berkas yang diubah." /SD IDOK
    Abort
FunctionEnd

!macro RemoveKnown LOCATION
  Delete "${LOCATION}\XandMe Equalizer.exe"
  Delete "${LOCATION}\Uninstall.exe"
  Delete "${LOCATION}\JUCE.md"
  Delete "${LOCATION}\Steinberg.txt"
  Delete "${LOCATION}\RNNoise.txt"
  Delete "${LOCATION}\SpeexDSP.txt"
  Delete "${LOCATION}\REFERENCES.md"
  Delete "${LOCATION}\LICENSE-Lucide.txt"
  Delete "${LOCATION}\XandMe-OBS.lua"
  RMDir "${LOCATION}"
!macroend
!macro StageFile SOURCE
  ClearErrors
  File "${SOURCE}"
  IfErrors stageFailed
!macroend

Function .onInit
  SetShellVarContext current
  SetRegView 64
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\XandMe Equalizer"
  StrCpy $Stage "$INSTDIR.stage"
  StrCpy $Backup "$INSTDIR.previous"
  StrCpy $OldExists 0
  System::Call 'kernel32::CreateMutexW(p 0, i 0, w "Local\XandMeEQ.Setup") p.r0 ?e'
  Pop $1
  StrCpy $SetupLock $0
  StrCmp $0 0 interrupted
  StrCmp $1 183 interrupted
  IfFileExists "$Stage\*.*" interrupted
  IfFileExists "$Backup\*.*" interrupted
  IfFileExists "$INSTDIR\*.*" 0 ready
  Call CheckOwned
  StrCpy $OldExists 1
  Goto ready
  interrupted:
    SetErrorLevel 16
    MessageBox MB_OK "Ada transaksi pemasangan sebelumnya. Folder stage/previous dipertahankan untuk pemulihan. Jangan hapus preset atau data audio." /SD IDOK
    Abort
  ready:
FunctionEnd
Section
  SetShellVarContext current
  SetRegView 64
  ; Stage all files first, on the same volume. No old program file is changed yet.
  ClearErrors
  CreateDirectory "$Stage"
  IfErrors stageFailed
  SetOutPath "$Stage"
  !insertmacro StageFile "..\dist\XandMe Equalizer.exe"
  !insertmacro StageFile "..\build\JUCE.md"
  !insertmacro StageFile "..\build\Steinberg.txt"
  !insertmacro StageFile "..\build\RNNoise.txt"
  !insertmacro StageFile "..\build\SpeexDSP.txt"
  !insertmacro StageFile "..\REFERENCES.md"
  !insertmacro StageFile "..\LICENSE-Lucide.txt"
  !insertmacro StageFile "..\obs\XandMe-OBS.lua"
  ClearErrors
  WriteUninstaller "$Stage\Uninstall.exe"
  IfErrors stageFailed
  SetOutPath "$LOCALAPPDATA\Programs"
  StrCmp $OldExists 1 0 promote
  ExecWait '"$INSTDIR\XandMe Equalizer.exe" --quit' $1
  StrCmp $1 0 0 stageFailed
  StrCpy $0 60
  waitOld:
    System::Call 'kernel32::OpenEventW(i 0x00100000, i 0, w "Local\XandMeEQ.8D11F6.Quit") p.r3'
    StrCmp $3 0 tryRename
    System::Call 'kernel32::CloseHandle(p r3)'
    Goto waitAgain
  tryRename:
    ClearErrors
    Rename "$INSTDIR" "$Backup"
    IfErrors 0 promote
  waitAgain:
    Sleep 250
    IntOp $0 $0 - 1
    IntCmp $0 0 stageFailed stageFailed waitOld
  promote:
  !ifdef XM_ROLLBACK_TEST
    Goto promoteFailed
  !endif
    ClearErrors
    Rename "$Stage" "$INSTDIR"
    IfErrors promoteFailed installed
  promoteFailed:
    StrCmp $OldExists 1 0 stageFailed
    ClearErrors
    Rename "$Backup" "$INSTDIR"
    IfErrors recoveryNeeded stageFailed
  recoveryNeeded:
    SetErrorLevel 18
    MessageBox MB_OK "Pemulihan otomatis belum berhasil. Folder previous dan stage tidak dihapus." /SD IDOK
    Abort
  stageFailed:
    SetOutPath "$LOCALAPPDATA\Programs"
    !insertmacro RemoveKnown "$Stage"
    SetErrorLevel 17
    MessageBox MB_OK "Pemasangan gagal. Versi lama dan data pengguna dipertahankan." /SD IDOK
    Abort
  installed:
  SetOutPath "$INSTDIR"
  CreateShortcut "$SMPROGRAMS\XandMe Equalizer.lnk" "$INSTDIR\XandMe Equalizer.exe"
  CreateShortcut "$DESKTOP\XandMe Equalizer.lnk" "$INSTDIR\XandMe Equalizer.exe"
  WriteRegStr HKCU "${ARP}" "DisplayName" "XandMe Equalizer"
  WriteRegStr HKCU "${ARP}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${ARP}" "DisplayIcon" "$INSTDIR\XandMe Equalizer.exe"
  WriteRegStr HKCU "${ARP}" "Publisher" "XandMe"
  WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${ARP}" "NoModify" 1
  WriteRegDWORD HKCU "${ARP}" "NoRepair" 1
  StrCmp $OldExists 1 0 doneInstall
    !insertmacro RemoveKnown "$Backup"
  doneInstall:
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
