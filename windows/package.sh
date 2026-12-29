#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
target=build/BeatMochi-Windows-x64
if [[ "${1:-}" != "--package-only" ]]; then
  dotnet publish windows/BeatMochi.csproj -c Release -o "$target"
fi
test -s "$target/BeatMochi.exe"
mkdir -p "$target/licenses"
packages="${NUGET_PACKAGES:-$HOME/.nuget/packages}"
for family in microsoft.netcore.app.runtime.win-x64 microsoft.windowsdesktop.app.runtime.win-x64; do
  version=$(python3 -c 'import sys,json;print(next(k["version"] for k in json.load(open(sys.argv[1]))["runtimeOptions"]["includedFrameworks"] if k["name"].lower()+".runtime.win-x64"==sys.argv[2]))' windows/bin/Release/net8.0-windows10.0.19041.0/win-x64/BeatMochi.runtimeconfig.json "$family")
  for item in "$packages/$family/$version"/{LICENSE*,THIRD-PARTY*}; do
    if [[ -f "$item" ]]; then cp "$item" "$target/licenses/$family-${item##*/}"; fi
  done
done
sed 's/Copyright (c) .NET Foundation and Contributors/Copyright (c) Mark Heath 2023/' "$target/licenses/microsoft.netcore.app.runtime.win-x64-LICENSE.TXT" > "$target/licenses/NAudio.txt"
cp windows/使用说明.txt "$target/"
(cd build && zip -qr -0 ../BeatMochi-Windows-x64.zip BeatMochi-Windows-x64)
unzip -tq BeatMochi-Windows-x64.zip
