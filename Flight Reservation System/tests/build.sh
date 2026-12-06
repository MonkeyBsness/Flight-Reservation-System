#!/usr/bin/env bash
# 在 Linux / macOS / WSL 上编译并运行后端测试（不需要 WinUI）。
# 用法：bash tests/build.sh            （在 "Flight Reservation System/Flight Reservation System" 目录下执行）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${OUT:-/tmp/frs_build}"
mkdir -p "$OUT/stub"
# 测试用的空 pch.h，额外定义 windows.h 中常见的冲突宏，保证代码在 MSVC 下也不会被宏污染
cat > "$OUT/stub/pch.h" <<'H'
#pragma once
#define min(a,b) (((a) < (b)) ? (a) : (b))
#define max(a,b) (((a) > (b)) ? (a) : (b))
#define interface struct
#define small char
#define DELETE (0x00010000L)
#define ERROR 0
#define GetMessage GetMessageW
#define GetObject GetObjectW
#define SendMessage SendMessageW
#define PostMessage PostMessageW
#define CreateWindow CreateWindowW
#define LoadString LoadStringW
#define GetUserName GetUserNameW
#define FindText FindTextW
H
CXX="${CXX:-g++}"
[ -f "$OUT/sqlite3.o" ] || gcc -O1 -c "$ROOT/sqlite/sqlite3.c" -o "$OUT/sqlite3.o"
OBJS=("$OUT/sqlite3.o")
while IFS= read -r -d '' f; do
  o="$OUT/$(echo "${f#$ROOT/}" | tr '/ ' '__').o"
  "$CXX" -std=c++17 -Wall -Wextra -Wno-unused-parameter ${CXXFLAGS:-} -I "$OUT/stub" -c "$f" -o "$o"
  OBJS+=("$o")
done < <(find "$ROOT/Common" "$ROOT/Data" "$ROOT/Repositories" "$ROOT/Services" "$ROOT/tests" -name '*.cpp' -print0)
"$CXX" ${CXXFLAGS:-} -o "$OUT/backend_tests" "${OBJS[@]}" -lpthread -ldl
cd "$OUT" && ./backend_tests
