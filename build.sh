#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build/assets
cp items_atlas.png npcs_atlas.png build/assets/

g++ -std=c++17 -Wall -Wextra -Werror tests/test_trainer.cpp -o build/test_trainer
build/test_trainer

x86_64-w64-mingw32-windres app.rc -O coff -o build/app.res
x86_64-w64-mingw32-g++ -O2 -std=c++17 -Wall -municode -mwindows -static \
  src/main.cpp build/app.res -o build/Witcher3_NextGen_Trainer.exe \
  -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luuid -lgdiplus -lpsapi -ldwmapi

makensis -V2 installer.nsi
