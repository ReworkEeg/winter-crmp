#!/usr/bin/env bash
# Сборка мода: server/gamemodes/winter.pwn -> winter.amx
# Исходник хранится в UTF-8, а клиенты CRMP/SA:MP читают текст в CP1251,
# поэтому перед компиляцией файл перекодируется.
set -euo pipefail
cd "$(dirname "$0")"

TOOLS=".tools"
PAWNC_VER="3.10.10"
mkdir -p "$TOOLS"

if [ ! -x "$TOOLS/pawnc/bin/pawncc" ]; then
  echo ">> Скачиваю компилятор Pawn $PAWNC_VER"
  curl -sSfL "https://github.com/pawn-lang/compiler/releases/download/v$PAWNC_VER/pawnc-$PAWNC_VER-linux.tar.gz" \
    | tar xz -C "$TOOLS"
  mv "$TOOLS/pawnc-$PAWNC_VER-linux" "$TOOLS/pawnc"
fi

# Если положить include-файлы из пакета CRMP в server/pawno/include — возьмутся они.
INCLUDES=()
if [ -f pawno/include/a_samp.inc ]; then
  INCLUDES+=("-ipawno/include")
else
  [ -d "$TOOLS/samp-stdlib" ] || git clone -q --depth 1 https://github.com/pawn-lang/samp-stdlib.git "$TOOLS/samp-stdlib"
  [ -d "$TOOLS/pawn-stdlib" ] || git clone -q --depth 1 https://github.com/pawn-lang/pawn-stdlib.git "$TOOLS/pawn-stdlib"
  INCLUDES+=("-i$TOOLS/samp-stdlib" "-i$TOOLS/pawn-stdlib")
fi

iconv -f UTF-8 -t CP1251 gamemodes/winter.pwn > "$TOOLS/winter.pwn"
LD_LIBRARY_PATH="$TOOLS/pawnc/lib" "$TOOLS/pawnc/bin/pawncc" "$TOOLS/winter.pwn" \
  "${INCLUDES[@]}" -d0 -O1 '-;+' '-(+' -ogamemodes/winter.amx
echo ">> Готово: server/gamemodes/winter.amx"
