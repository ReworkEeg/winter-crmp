#!/usr/bin/env bash
# Выполняется НА виртуальной машине (Debian 12). Ставит сервер CRMP как службу systemd.
# Ожидает рядом: winter-server.tar.gz (папка server/ из репозитория + файлы сервера CRMP).
set -euo pipefail

DIR=/opt/crmp
ARCHIVE="${1:-/tmp/winter-server.tar.gz}"

echo ">> Ставлю 32-битные библиотеки"
dpkg --add-architecture i386
apt-get update -qq
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq libc6:i386 libstdc++6:i386 >/dev/null

id crmp >/dev/null 2>&1 || useradd --system --home "$DIR" --shell /usr/sbin/nologin crmp
mkdir -p "$DIR"

# Не затираем базу аккаунтов и рабочий конфиг при повторном деплое.
tar xzf "$ARCHIVE" -C "$DIR" --exclude='scriptfiles/winter.db' --exclude='server.cfg'

BIN=$(find "$DIR" -maxdepth 2 -type f \( -name 'samp03svr' -o -name '*svr' \) | head -1 || true)
if [ -z "$BIN" ]; then
  echo "!! Не найден исполняемый файл сервера CRMP (samp03svr) в архиве." >&2
  exit 1
fi
chmod +x "$BIN"
chmod +x "$(dirname "$BIN")/samp-npc" 2>/dev/null || true
SRV_DIR=$(dirname "$BIN")

if [ "$SRV_DIR" != "$DIR" ]; then
  cp -r "$DIR/gamemodes" "$DIR/npcmodes" "$DIR/scriptfiles" "$SRV_DIR/" 2>/dev/null || true
  chmod +x "$SRV_DIR/samp-npc" 2>/dev/null || true
fi
mkdir -p "$SRV_DIR/scriptfiles"

if [ ! -f "$SRV_DIR/server.cfg" ]; then
  RCON=$(tr -dc 'A-Za-z0-9' </dev/urandom | head -c 16)
  sed "s/^rcon_password .*/rcon_password $RCON/" "$DIR/server.cfg.example" > "$SRV_DIR/server.cfg"
  echo "$RCON" > /root/crmp-rcon-password.txt
  chmod 600 /root/crmp-rcon-password.txt
fi
chown -R crmp:crmp "$DIR"

cat > /etc/systemd/system/crmp.service <<UNIT
[Unit]
Description=Winter RP CRMP server
After=network-online.target

[Service]
User=crmp
WorkingDirectory=$SRV_DIR
ExecStart=$BIN
Restart=always
RestartSec=5

[Install]
WantedBy=multi-user.target
UNIT

systemctl daemon-reload
systemctl enable --now crmp
systemctl restart crmp
sleep 3
systemctl --no-pager --lines=15 status crmp || true
echo ">> RCON-пароль: $(cat /root/crmp-rcon-password.txt 2>/dev/null || echo 'смотри server.cfg')"
