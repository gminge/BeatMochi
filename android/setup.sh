#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/sdk
cd build/sdk
fetch(){
    if [[ ! -f "$1" ]]; then curl -fL --retry 2 "$2" -o "$1.tmp"; mv "$1.tmp" "$1"; fi
    echo "$3  $1" | sha256sum -c -
}
sdk="${ANDROID_HOME:-$PWD}"
if [[ ! -f "$sdk/platforms/android-35/android.jar" || ! -d "$sdk/build-tools/35.0.0" ]]; then
    sdkmanager --sdk_root="$sdk" "platforms;android-35" "build-tools;35.0.0"
fi
fetch ecj.jar https://repo.maven.apache.org/maven2/org/eclipse/jdt/ecj/3.38.0/ecj-3.38.0.jar 97c566b120009c203a2fc8b291f4a9adbc171cf1ccb70f06f6b4e1828c00ce8e
