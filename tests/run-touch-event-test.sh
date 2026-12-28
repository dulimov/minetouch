#!/usr/bin/env bash
# Сборка и запуск юнит-теста заполнения GameActivity MotionEvent.
# Нужны настоящие android-support-headers BC-250:
#   ANDROID_SUPPORT_INCLUDE=~/Applications/minetouch/src/android-support-headers/include
set -euo pipefail

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
INC=${ANDROID_SUPPORT_INCLUDE:-}
if [ -z "$INC" ]; then
    INC="${MINETOUCH_HOME:-${HOME}/Applications/minetouch}/src/android-support-headers/include"
fi
[ -r "$INC/android/input.h" ] || { echo "нет $INC/android/input.h" >&2; exit 2; }

# game_activity_events.h требует jni.h: JNI_INCLUDE, иначе JDK, иначе libjnivm.
JNI_INC=${JNI_INCLUDE:-}
if [ -z "$JNI_INC" ] || [ ! -r "$JNI_INC/jni.h" ]; then
    JNI_INC=$(dirname "$(find /usr/lib/jvm /usr/java -name jni.h 2>/dev/null | head -1)" 2>/dev/null || true)
fi
if [ -z "$JNI_INC" ] || [ ! -r "$JNI_INC/jni.h" ]; then
    JNI_INC=$(cd "$INC/../.." 2>/dev/null && pwd)/libjnivm/include
fi
[ -r "$JNI_INC/jni.h" ] || { echo "не найден jni.h: задайте JNI_INCLUDE" >&2; exit 2; }

out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for t in test_touch_event test_touch_gestures; do
    g++ -std=c++17 -O1 -Wall -Wextra -Werror \
        -I"$HERE/src" -I"$INC" -I"$JNI_INC" -I"$JNI_INC/linux" \
        "$HERE/tests/$t.cpp" -o "$out/$t"
    printf '%s: ' "$t"
    "$out/$t"
done
