#!/usr/bin/env bash
# Build NOAH's Android APK without Gradle or aapt2, so it works on any host the
# NDK supports (including linux-arm64, where Google ships no aapt2/zipalign).
#
# Needs: CMake, zip, a JDK (javac, javap, java, keytool), the NDK,
# an Android platform (android.jar) and build-tools (only d8.jar and
# apksigner.jar are used). See the Android section of README.md.
#
# Environment overrides:
#   ANDROID_HOME      SDK root               (default: ~/Android/Sdk)
#   ANDROID_NDK_HOME  NDK root               (default: newest $ANDROID_HOME/ndk/*)
#   JAVA_HOME         JDK 17+                (default: javac on PATH)
#   ABIS              ABIs to build          (default: "arm64-v8a armeabi-v7a x86_64")
#   BUILD_TYPE        CMake build type       (default: RelWithDebInfo; the APK
#                                             gets stripped copies, the debug info
#                                             stays in android/build/symbols/)
#   KEYSTORE          signing keystore       (default: ~/.android/debug.keystore,
#                                             created if missing)
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(dirname "$HERE")"
OUT="$HERE/build"

PACKAGE=org.noah.arcturus
VERSION_NAME=0.3.5
VERSION_CODE=1
MIN_SDK=23        # oldest API level the NDK (r28+) still targets
TARGET_SDK=35

SDL_VERSION=3.4.22
SDL_SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
SDL_DIR="$HERE/deps/SDL3-$SDL_VERSION"

FFMPEG_VERSION=8.1.4
FFMPEG_SHA256=8155bdaf6640bfcec206d543a152832d1737a225eb64edf7d9e4f912f0f04bac
FFMPEG_SRC="$HERE/deps/ffmpeg-$FFMPEG_VERSION"

ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}"
newest() { ls -d "$@" 2>/dev/null | sort -V | tail -n 1; }
ANDROID_NDK_HOME="${ANDROID_NDK_HOME:-$(newest "$ANDROID_HOME"/ndk/*)}"
ANDROID_JAR="${ANDROID_JAR:-$(newest "$ANDROID_HOME"/platforms/android-*/android.jar)}"
BUILD_TOOLS="${BUILD_TOOLS:-$(newest "$ANDROID_HOME"/build-tools/*)}"
ABIS="${ABIS:-arm64-v8a armeabi-v7a x86_64}"
BUILD_TYPE="${BUILD_TYPE:-RelWithDebInfo}"
KEYSTORE="${KEYSTORE:-$HOME/.android/debug.keystore}"

if [[ -n "${JAVA_HOME:-}" ]]; then JBIN="$JAVA_HOME/bin/"; else JBIN=""; fi

die() { echo "build.sh: $*" >&2; exit 1; }
[[ -f "$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" ]] || die "NDK not found (set ANDROID_NDK_HOME)"
[[ -f "$ANDROID_JAR" ]] || die "android.jar not found (install an SDK platform or set ANDROID_JAR)"
[[ -f "$BUILD_TOOLS/lib/d8.jar" && -f "$BUILD_TOOLS/lib/apksigner.jar" ]] || die "build-tools not found (set BUILD_TOOLS)"
command -v "${JBIN}javac" >/dev/null || die "javac not found (set JAVA_HOME to a JDK)"

HOST_TAG="$(basename "$(newest "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*)")"
LLVM_BIN="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/$HOST_TAG/bin"

# --- SDL3 source ------------------------------------------------------------
if [[ ! -f "$SDL_DIR/CMakeLists.txt" ]]; then
    echo "==> Fetching SDL $SDL_VERSION"
    mkdir -p "$HERE/deps"
    tarball="$HERE/deps/SDL3-$SDL_VERSION.tar.gz"
    curl -fsSL -o "$tarball" \
        "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VERSION/SDL3-$SDL_VERSION.tar.gz"
    echo "$SDL_SHA256  $tarball" | sha256sum -c - >/dev/null || die "SDL tarball checksum mismatch"
    tar -xzf "$tarball" -C "$HERE/deps"
    rm -f "$tarball"
fi

# --- FFmpeg source (LGPL, shared libraries packed into the APK) -------------
if [[ ! -f "$FFMPEG_SRC/configure" ]]; then
    echo "==> Fetching FFmpeg $FFMPEG_VERSION"
    mkdir -p "$HERE/deps"
    tarball="$HERE/deps/ffmpeg-$FFMPEG_VERSION.tar.xz"
    curl -fsSL -o "$tarball" "https://ffmpeg.org/releases/ffmpeg-$FFMPEG_VERSION.tar.xz"
    echo "$FFMPEG_SHA256  $tarball" | sha256sum -c - >/dev/null || die "FFmpeg tarball checksum mismatch"
    tar -xJf "$tarball" -C "$HERE/deps"
    rm -f "$tarball"
fi

build_ffmpeg() {
    local abi="$1"
    local prefix="$HERE/deps/ffmpeg-$abi"
    if [[ -f "$prefix/lib/libavcodec.so" && -f "$prefix/.built-$FFMPEG_VERSION" ]]; then
        return
    fi
    local arch triple cpu=()
    case "$abi" in
        arm64-v8a) arch=aarch64; triple=aarch64-linux-android ;;
        armeabi-v7a) arch=arm; triple=armv7a-linux-androideabi; cpu=(--cpu=armv7-a) ;;
        x86_64) arch=x86_64; triple=x86_64-linux-android ;;
        x86) arch=x86; triple=i686-linux-android ;;
        *) die "unsupported ABI $abi" ;;
    esac
    local cc="$LLVM_BIN/${triple}${MIN_SDK}-clang"
    [[ -x "$cc" ]] || die "compiler not found: $cc"
    echo "==> FFmpeg: $abi"
    local bdir="$OUT/ffmpeg-$abi"
    rm -rf "$bdir" "$prefix"
    mkdir -p "$bdir"
    local asm=()
    if [[ "$arch" == x86* ]] && ! command -v nasm >/dev/null && ! command -v yasm >/dev/null; then
        asm=(--disable-x86asm)
    fi
    (
        cd "$bdir"
        "$FFMPEG_SRC/configure" \
            --prefix="$prefix" \
            --enable-cross-compile \
            --target-os=android \
            --arch="$arch" \
            "${cpu[@]}" \
            --cc="$cc" \
            --cxx="${cc}++" \
            --ar="$LLVM_BIN/llvm-ar" \
            --ranlib="$LLVM_BIN/llvm-ranlib" \
            --strip="$LLVM_BIN/llvm-strip" \
            --nm="$LLVM_BIN/llvm-nm" \
            --enable-shared \
            --disable-static \
            --enable-pic \
            --disable-programs \
            --disable-doc \
            --disable-avdevice \
            --disable-avfilter \
            --disable-network \
            --disable-gpl \
            --disable-nonfree \
            --disable-everything \
            --enable-protocol=file \
            --enable-demuxer=avi \
            --enable-decoder=indeo5,msvideo1,pcm_s16le,pcm_u8,pcm_s8 \
            --extra-ldflags="-Wl,-z,max-page-size=16384" \
            "${asm[@]}"
        make -j"$(nproc)"
        make install
    )
    # Android loads lib<name>.so. Install may leave only the versioned file.
    local lib real
    for lib in avutil swresample swscale avcodec avformat; do
        if [[ ! -e "$prefix/lib/lib${lib}.so" ]]; then
            real="$(ls "$prefix/lib/lib${lib}.so."* 2>/dev/null | head -n 1 || true)"
            [[ -n "$real" ]] || die "FFmpeg did not install lib${lib}.so for $abi"
            cp -L "$real" "$prefix/lib/lib${lib}.so"
        fi
    done
    touch "$prefix/.built-$FFMPEG_VERSION"
}

rm -rf "$OUT/apk" "$OUT/classes" "$OUT/symbols"
mkdir -p "$OUT/apk" "$OUT/classes" "$OUT/symbols"

# --- Native libraries -------------------------------------------------------
for abi in $ABIS; do
    build_ffmpeg "$abi"
    echo "==> Native build: $abi"
    bdir="$OUT/cmake-$abi"
    cmake -S "$ROOT" -B "$bdir" \
        -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="$abi" \
        -DANDROID_PLATFORM="android-$MIN_SDK" \
        -DANDROID_STL=c++_static \
        -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
        -DNOAH_SDL3_SOURCE_DIR="$SDL_DIR" \
        -DNOAH_FFMPEG_ROOT="$HERE/deps/ffmpeg-$abi" >/dev/null
    cmake --build "$bdir" --target noah SDL3-shared -j"$(nproc)"
    mkdir -p "$OUT/apk/lib/$abi" "$OUT/symbols/$abi"
    for so in "$bdir/libmain.so" "$bdir/SDL3/libSDL3.so"; do
        "$LLVM_BIN/llvm-strip" --strip-unneeded -o "$OUT/apk/lib/$abi/$(basename "$so")" "$so"
        # Unstripped copy for android/tools/symbolize.sh.
        cp "$so" "$OUT/symbols/$abi/"
    done
    # The linker records FFmpeg's versioned soname, e.g. libavcodec.so.62.
    for lib in avutil swresample swscale avcodec avformat; do
        src="$HERE/deps/ffmpeg-$abi/lib/lib${lib}.so"
        "$LLVM_BIN/llvm-strip" --strip-unneeded -o "$OUT/apk/lib/$abi/lib${lib}.so" "$src"
        soname="$("$LLVM_BIN/llvm-readelf" -d "$src" | sed -n 's/.*Library soname: \[\(.*\)\]/\1/p')"
        if [[ -n "$soname" && "$soname" != "lib${lib}.so" ]]; then
            cp "$OUT/apk/lib/$abi/lib${lib}.so" "$OUT/apk/lib/$abi/$soname"
        fi
    done
    "$LLVM_BIN/llvm-readelf" -n "$bdir/libmain.so" | sed -n 's/.*Build ID: *\([0-9a-f]*\).*/\1/p' \
        > "$OUT/symbols/$abi/libmain.so.build-id"
done

# --- Java -> dex ------------------------------------------------------------
echo "==> Java"
mapfile -t java_srcs < <(find "$SDL_DIR/android-project/app/src/main/java" "$HERE/java" -name '*.java')
"${JBIN}javac" -source 8 -target 8 -bootclasspath "$ANDROID_JAR" -Xlint:-options -nowarn \
    -encoding UTF-8 -d "$OUT/classes" "${java_srcs[@]}"
mapfile -t classes < <(find "$OUT/classes" -name '*.class')
"${JBIN}java" -cp "$BUILD_TOOLS/lib/d8.jar" com.android.tools.r8.D8 \
    --release --min-api "$MIN_SDK" --lib "$ANDROID_JAR" --output "$OUT/apk" "${classes[@]}"

# --- Manifest ---------------------------------------------------------------
echo "==> Manifest"
sed -e "s/@PACKAGE@/$PACKAGE/" -e "s/@VERSION_NAME@/$VERSION_NAME/" \
    -e "s/@VERSION_CODE@/$VERSION_CODE/" -e "s/@MIN_SDK@/$MIN_SDK/" \
    -e "s/@TARGET_SDK@/$TARGET_SDK/" "$HERE/AndroidManifest.xml" > "$OUT/AndroidManifest.xml"
mkdir -p "$OUT/tools"
"${JBIN}javac" -d "$OUT/tools" "$HERE/tools/Axml.java"
"${JBIN}java" -cp "$OUT/tools" Axml --android-jar "$ANDROID_JAR" --javap "${JBIN}javap" \
    "$OUT/AndroidManifest.xml" "$OUT/apk/AndroidManifest.xml"

# --- Package and sign -------------------------------------------------------
echo "==> APK"
rm -f "$OUT/unsigned.apk" "$OUT/noah.apk"
mkdir -p "$OUT/apk/res/drawable"
cp "$ROOT/packaging/NOAH.png" "$OUT/apk/res/drawable/noah.png"
cp "$HERE/resources.arsc" "$OUT/apk/resources.arsc"
# resources.arsc must be stored uncompressed.
(cd "$OUT/apk" && zip -q -X -0 "$OUT/unsigned.apk" resources.arsc && zip -q -X -r "$OUT/unsigned.apk" AndroidManifest.xml classes.dex lib res)

if [[ ! -f "$KEYSTORE" ]]; then
    echo "==> Creating debug keystore $KEYSTORE"
    mkdir -p "$(dirname "$KEYSTORE")"
    "${JBIN}keytool" -genkeypair -keystore "$KEYSTORE" -storepass android -keypass android \
        -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
        -dname "CN=Android Debug,O=Android,C=US" >/dev/null
fi
"${JBIN}java" -jar "$BUILD_TOOLS/lib/apksigner.jar" sign \
    --ks "$KEYSTORE" --ks-pass pass:android --ks-key-alias androiddebugkey --key-pass pass:android \
    --out "$OUT/noah.apk" "$OUT/unsigned.apk"
"${JBIN}java" -jar "$BUILD_TOOLS/lib/apksigner.jar" verify "$OUT/noah.apk"
rm -f "$OUT/unsigned.apk"

echo "==> Done: $OUT/noah.apk ($(du -h "$OUT/noah.apk" | cut -f1))"
