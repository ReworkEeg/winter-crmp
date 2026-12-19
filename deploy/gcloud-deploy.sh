#!/usr/bin/env bash
# Запускать в Google Cloud Shell (console.cloud.google.com -> значок терминала).
#   ./deploy/gcloud-deploy.sh            — создать ВМ и задеплоить
#   ./deploy/gcloud-deploy.sh update     — только залить новую версию мода на существующую ВМ
#
# Переменные (необязательные):
#   ZONE=us-central1-a   — e2-micro бесплатна только в us-central1, us-east1, us-west1.
#                          Европейские зоны (europe-north1-a, europe-central2-a) дадут
#                          меньший пинг из СНГ, но стоят денег (~$7/мес).
#   VM=winter-crmp       — имя машины
#   CRMP_SERVER_URL=...  — ссылка на архив Linux-сервера CRMP (если не положил файл вручную)
set -euo pipefail
cd "$(dirname "$0")/.."

ZONE="${ZONE:-us-central1-a}"
VM="${VM:-winter-crmp}"
PROJECT="$(gcloud config get-value project 2>/dev/null)"
[ -n "$PROJECT" ] || { echo "!! Выбери проект: gcloud config set project ID_ПРОЕКТА"; exit 1; }
echo ">> Проект: $PROJECT, зона: $ZONE, ВМ: $VM"

# --- 1. Файлы сервера CRMP
SRV_PKG=""
for f in server/crmp-server.tar.gz server/crmp-server.tgz server/crmp-server.zip; do
  [ -f "$f" ] && SRV_PKG="$f" && break
done
if [ -z "$SRV_PKG" ] && [ -n "${CRMP_SERVER_URL:-}" ]; then
  SRV_PKG="server/crmp-server.download"
  curl -sSfL "$CRMP_SERVER_URL" -o "$SRV_PKG"
fi
if [ -z "$SRV_PKG" ] && ! ls server/samp03svr >/dev/null 2>&1; then
  cat <<MSG
!! Нет файлов сервера CRMP для Linux.
   Скачай Linux-версию сервера CRMP с официального сайта CRMP и загрузи архив в Cloud Shell
   (меню "⋮" -> Upload), затем положи его как server/crmp-server.tar.gz (или .zip).
   Либо запусти: CRMP_SERVER_URL=<ссылка> ./deploy/gcloud-deploy.sh
MSG
  exit 1
fi

# --- 2. Сборка мода
./server/build-gamemode.sh

# --- 3. Пакуем
STAGE=$(mktemp -d)
mkdir -p "$STAGE/srv"
if [ -n "$SRV_PKG" ]; then
  case "$SRV_PKG" in
    *.zip) unzip -q "$SRV_PKG" -d "$STAGE/srv" ;;
    *) tar xzf "$SRV_PKG" -C "$STAGE/srv" 2>/dev/null || unzip -q "$SRV_PKG" -d "$STAGE/srv" ;;
  esac
fi
# Если архив распаковался в одну подпапку — поднимаем её содержимое наверх.
if [ "$(ls -A "$STAGE/srv" | wc -l)" = "1" ] && [ -d "$STAGE/srv/$(ls "$STAGE/srv")" ]; then
  inner="$STAGE/srv/$(ls "$STAGE/srv")"; mv "$inner"/* "$STAGE/srv/"; rmdir "$inner"
fi
cp server/samp03svr "$STAGE/srv/" 2>/dev/null || true
rm -rf "$STAGE/srv/gamemodes/"*.amx 2>/dev/null || true
mkdir -p "$STAGE/srv/gamemodes" "$STAGE/srv/npcmodes" "$STAGE/srv/scriptfiles"
cp server/gamemodes/winter.amx "$STAGE/srv/gamemodes/"
cp server/npcmodes/winter_npc.amx "$STAGE/srv/npcmodes/"
cp server/server.cfg.example "$STAGE/srv/"
tar czf /tmp/winter-server.tar.gz -C "$STAGE/srv" .
rm -rf "$STAGE"

# --- 4. Инфраструктура
if [ "${1:-}" != "update" ]; then
  gcloud services enable compute.googleapis.com
  gcloud compute firewall-rules describe crmp-7777 >/dev/null 2>&1 || \
    gcloud compute firewall-rules create crmp-7777 \
      --allow udp:7777,tcp:7777 --target-tags crmp --description "CRMP game port"
  gcloud compute instances describe "$VM" --zone "$ZONE" >/dev/null 2>&1 || \
    gcloud compute instances create "$VM" --zone "$ZONE" \
      --machine-type e2-micro \
      --image-family debian-12 --image-project debian-cloud \
      --boot-disk-size 30GB --boot-disk-type pd-standard \
      --tags crmp
  echo ">> Жду загрузки ВМ…"; sleep 30
fi

# --- 5. Заливаем и ставим
gcloud compute scp --zone "$ZONE" /tmp/winter-server.tar.gz deploy/vm-setup.sh "$VM":/tmp/
gcloud compute ssh "$VM" --zone "$ZONE" --command "sudo bash /tmp/vm-setup.sh /tmp/winter-server.tar.gz"

IP=$(gcloud compute instances describe "$VM" --zone "$ZONE" \
      --format='get(networkInterfaces[0].accessConfigs[0].natIP)')
echo
echo "=============================================="
echo "  Сервер запущен: $IP:7777"
echo "  Впиши этот IP в launcher/gradle.properties (winter.serverHost)"
echo "=============================================="
