Unicode True
!include "MUI2.nsh"

Name "巫师3：狂猎 次世代重制版 外部图鉴修改器 v2.0"
OutFile "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/output/Witcher3_NextGen_Trainer_Setup_v2.0.exe"
InstallDir "$LOCALAPPDATA\Witcher3NextGenTrainer"
InstallDirRegKey HKCU "Software\Witcher3NextGenTrainer" "Install_Dir"
RequestExecutionLevel user
SetCompressor /SOLID lzma

!define MUI_ICON "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/app.ico"
!define MUI_UNICON "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/app.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\Witcher3_NextGen_Trainer.exe"
!define MUI_FINISHPAGE_RUN_TEXT "安装完成后立即启动 巫师3外部图鉴修改器"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "SimpChinese"

Section "主程序与全套图鉴资源 (必选)" SecMain
  SectionIn RO
  SetOutPath "$INSTDIR"
  File "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/Witcher3_NextGen_Trainer.exe"
  File "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/使用说明.txt"
  File "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/custom_items_example.csv"
  File "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/custom_npcs_example.csv"

  SetOutPath "$INSTDIR\assets"
  File "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/assets/items_atlas.png"
  File "/working_dir/c_e4e4f89d0039f3dc/artifacts/file_generation/ttl=63d/intermediate/w3_trainer_v2/assets/npcs_atlas.png"

  WriteRegStr HKCU "Software\Witcher3NextGenTrainer" "Install_Dir" "$INSTDIR"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Witcher3NextGenTrainer" "DisplayName" "巫师3：狂猎 次世代重制版 外部图鉴修改器 v2.0"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Witcher3NextGenTrainer" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Witcher3NextGenTrainer" "DisplayVersion" "2.0"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Witcher3NextGenTrainer" "DisplayIcon" "$INSTDIR\Witcher3_NextGen_Trainer.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

Section "创建桌面快捷方式" SecDesktop
  CreateShortcut "$DESKTOP\巫师3外部图鉴修改器.lnk" "$INSTDIR\Witcher3_NextGen_Trainer.exe" "" "$INSTDIR\Witcher3_NextGen_Trainer.exe" 0
SectionEnd

Section "创建开始菜单快捷方式" SecStartMenu
  CreateDirectory "$SMPROGRAMS\巫师3外部图鉴修改器"
  CreateShortcut "$SMPROGRAMS\巫师3外部图鉴修改器\巫师3外部图鉴修改器.lnk" "$INSTDIR\Witcher3_NextGen_Trainer.exe"
  CreateShortcut "$SMPROGRAMS\巫师3外部图鉴修改器\卸载修改器.lnk" "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\巫师3外部图鉴修改器.lnk"
  RMDir /r "$SMPROGRAMS\巫师3外部图鉴修改器"
  Delete "$INSTDIR\Witcher3_NextGen_Trainer.exe"
  Delete "$INSTDIR\使用说明.txt"
  Delete "$INSTDIR\custom_items_example.csv"
  Delete "$INSTDIR\custom_npcs_example.csv"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir /r "$INSTDIR\assets"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "Software\Witcher3NextGenTrainer"
  DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Witcher3NextGenTrainer"
SectionEnd
