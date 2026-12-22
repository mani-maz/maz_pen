; maz_pen installer (by mani_maz)
Unicode true
!define APPNAME "maz_pen"
!define AUTHOR "mani_maz"
!ifndef VERSION
  !define VERSION "2.0.2"
!endif
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\maz_pen"
Name "${APPNAME}"
BrandingText "${APPNAME} by ${AUTHOR}"
OutFile "..\build\maz_pen-Setup-${VERSION}.exe"
InstallDir "$LOCALAPPDATA\Programs\${APPNAME}"
RequestExecutionLevel user
SetCompressor /SOLID lzma
!include "MUI2.nsh"
!define MUI_ICON "..\res\icon.ico"
!define MUI_UNICON "..\res\icon.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\maz_pen.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Launch ${APPNAME}"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Section "Install"
  SetOutPath "$INSTDIR"
  File "..\build\maz_pen.exe"
  File "..\res\OFL-Vazirmatn.txt"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\maz_pen.exe"
  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\maz_pen.exe"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "${UNKEY}" "DisplayName" "${APPNAME}"
  WriteRegStr HKCU "${UNKEY}" "Publisher" "${AUTHOR}"
  WriteRegStr HKCU "${UNKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNKEY}" "DisplayIcon" "$INSTDIR\maz_pen.exe"
  WriteRegStr HKCU "${UNKEY}" "UninstallString" "$\"$INSTDIR\Uninstall.exe$\""
  WriteRegDWORD HKCU "${UNKEY}" "NoModify" 1
SectionEnd
Section "Uninstall"
  nsExec::Exec 'taskkill /F /IM "maz_pen.exe"'
  Delete "$DESKTOP\${APPNAME}.lnk"
  RMDir /r "$SMPROGRAMS\${APPNAME}"
  RMDir /r "$INSTDIR"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "maz_pen"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "Screen Pen Native"
  DeleteRegKey HKCU "${UNKEY}"
SectionEnd
