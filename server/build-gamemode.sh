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

# Перекодируем все исходники (мод + модули + NPC-скрипт) в CP1251
SRC="$TOOLS/src"
rm -rf "$SRC"
mkdir -p "$SRC"
while IFS= read -r f; do
  mkdir -p "$SRC/$(dirname "$f")"
  iconv -f UTF-8 -t CP1251 "$f" > "$SRC/$f"
done < <(find gamemodes npcmodes -type f \( -name '*.pwn' -o -name '*.inc' \))

PAWNCC=(env LD_LIBRARY_PATH="$TOOLS/pawnc/lib" "$TOOLS/pawnc/bin/pawncc")
mkdir -p npcmodes
"${PAWNCC[@]}" "$SRC/gamemodes/winter.pwn" "-i$SRC/gamemodes" "${INCLUDES[@]}" -d0 -O1 '-;+' '-(+' -ogamemodes/winter.amx
"${PAWNCC[@]}" "$SRC/npcmodes/winter_npc.pwn" "${INCLUDES[@]}" -d0 -O1 '-;+' '-(+' -onpcmodes/winter_npc.amx
echo ">> Готово: server/gamemodes/winter.amx, server/npcmodes/winter_npc.amx"
