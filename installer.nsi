!include "MUI2.nsh"

!ifndef BUILD_DIR
!define BUILD_DIR "build\Release"
!endif

Name "Witcher 3 Next-Gen External Trainer v3.0"
OutFile "Witcher3_NextGen_Trainer_Setup_v3.0.exe"
Unicode True
InstallDir "$PROGRAMFILES64\Witcher3NextGenTrainer"
RequestExecutionLevel admin

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "SimpChinese"
!insertmacro MUI_LANGUAGE "English"

Section "MainSection" SEC01
  SetOutPath "$INSTDIR"
  File "${BUILD_DIR}\Witcher3_NextGen_Trainer.exe"
  File "README.md"
  File "items_atlas.png"
  File "npcs_atlas.png"
  CreateDirectory "$SMPROGRAMS\Witcher 3 Next-Gen Trainer"
  CreateShortCut "$SMPROGRAMS\Witcher 3 Next-Gen Trainer\Witcher 3 Next-Gen Trainer.lnk" "$INSTDIR\Witcher3_NextGen_Trainer.exe"
  CreateShortCut "$DESKTOP\Witcher 3 Next-Gen Trainer.lnk" "$INSTDIR\Witcher3_NextGen_Trainer.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\Witcher 3 Next-Gen Trainer.lnk"
  Delete "$SMPROGRAMS\Witcher 3 Next-Gen Trainer\Witcher 3 Next-Gen Trainer.lnk"
  RMDir "$SMPROGRAMS\Witcher 3 Next-Gen Trainer"
  Delete "$INSTDIR\Witcher3_NextGen_Trainer.exe"
  Delete "$INSTDIR\README.md"
  Delete "$INSTDIR\items_atlas.png"
  Delete "$INSTDIR\npcs_atlas.png"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
