#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/sdk
cd build/sdk
fetch(){
    if [[ ! -f "$1" ]]; then curl -fL --retry 2 "$2" -o "$1.tmp"; mv "$1.tmp" "$1"; fi
    echo "$3  $1" | sha256sum -c -
}
base=https://dl.google.com/android/repository
fetch platform-35_r02.zip "$base/platform-35_r02.zip" 0988cacad01b38a18a47bac14a0695f246bc76c1b06c0eeb8eb0dc825ab0c8e0
fetch build-tools_r35_linux.zip "$base/build-tools_r35_linux.zip" bd3a4966912eb8b30ed0d00b0cda6b6543b949d5ffe00bea54c04c81e1561d88
fetch ecj.jar https://repo.maven.apache.org/maven2/org/eclipse/jdt/ecj/3.38.0/ecj-3.38.0.jar 97c566b120009c203a2fc8b291f4a9adbc171cf1ccb70f06f6b4e1828c00ce8e
unzip -qo platform-35_r02.zip
unzip -qo build-tools_r35_linux.zip
