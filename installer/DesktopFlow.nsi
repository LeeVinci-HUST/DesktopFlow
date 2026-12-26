Unicode true
Name "DesktopFlow"
OutFile "DesktopFlow-Setup.exe"
InstallDir "$LOCALAPPDATA\DesktopFlow"
RequestExecutionLevel user
!define MUI_ICON "..\src\flow.ico"
!include "MUI2.nsh"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\DesktopFlow.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "SimpChinese"
Section "DesktopFlow"
  SetOutPath "$INSTDIR"
  File /r "..\dist\*"
  CreateShortcut "$DESKTOP\DesktopFlow.lnk" "$INSTDIR\DesktopFlow.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\DesktopFlow" "DisplayName" "DesktopFlow"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\DesktopFlow" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\DesktopFlow" "InstallLocation" "$INSTDIR"
SectionEnd
Section "Uninstall"
  Delete "$DESKTOP\DesktopFlow.lnk"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "DesktopFlow"
  DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\DesktopFlow"
  Delete "$INSTDIR\DesktopFlow.exe"
  Delete "$INSTDIR\Uninstall.exe"
  Delete "$INSTDIR\*.dll"
  RMDir /r "$INSTDIR\platforms"
  RMDir /r "$INSTDIR\sqldrivers"
  RMDir /r "$INSTDIR\imageformats"
  RMDir /r "$INSTDIR\styles"
  RMDir /r "$INSTDIR\networkinformation"
  RMDir /r "$INSTDIR\tls"
  RMDir /r "$INSTDIR\generic"
  RMDir "$INSTDIR"
SectionEnd

