#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT=$PWD
SDK="$ROOT/build/sdk"
HOME_SDK="${ANDROID_HOME:-$SDK}"
T="${TOOLS:-$HOME_SDK/build-tools/35.0.0}"
JAR="${ANDROID_JAR:-$HOME_SDK/platforms/android-35/android.jar}"
OUT="$ROOT/build/mobile"
for dir in classes dex assets; do if [[ -d "$OUT/$dir" ]]; then rm -r "$OUT/$dir"; fi; done
mkdir -p "$OUT"/{assets/imgg,classes,dex}
cp presets.txt "$OUT/assets/"
while read -r id name; do cp "imggg/${id}_Mascot_Preview.png" "$OUT/assets/imgg/$id.png"; done < presets.txt
"$T/aapt2" compile --dir android/res -o "$OUT/res.zip"
"$T/aapt2" link -I "$JAR" -A "$OUT/assets" --manifest android/AndroidManifest.xml -o "$OUT/base.apk" "$OUT/res.zip"
java -jar "$SDK/ecj.jar" -1.8 -proc:none -encoding UTF-8 -bootclasspath "$JAR:$T/core-lambda-stubs.jar" -d "$OUT/classes" android/src/*.java
"$T/d8" --min-api 26 --lib "$JAR" --output "$OUT/dex" $(find build/mobile/classes -name '*.class')
cd "$OUT/dex"
zip -q ../base.apk classes.dex
"$T/zipalign" -f 4 ../base.apk ../aligned.apk
KEY="${XDG_DATA_HOME:-$HOME/.local/share}/beatpet/signing"
mkdir -p "$KEY"
if [[ ! -e "$KEY/app.p12" ]]; then
 (umask 077
 openssl rand -hex 32 > "$KEY/password"
 keytool -genkeypair -keystore "$KEY/app.p12" -storepass:file "$KEY/password" -alias beatpet -keyalg RSA -keysize 3072 -validity 10000 -dname "CN=BeatMochi Local")
fi
"$T/apksigner" sign --ks "$KEY/app.p12" --ks-pass "file:$KEY/password" --out "$ROOT/BeatMochi.apk" ../aligned.apk
"$T/apksigner" verify --verbose "$ROOT/BeatMochi.apk"
