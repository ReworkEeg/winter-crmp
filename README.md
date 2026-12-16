# Winter RP — CRMP-проект

Состав:
- `server/gamemodes/winter.pwn` — игровой мод: регистрация и вход (SQLite), сохранение денег, уровня, скина и позиции, админ-команды, зимняя погода.
- `deploy/` — развёртывание на Google Cloud (бесплатная машина e2-micro).
- `launcher/` — Android-лаунчер: онлайн сервера, ник, кнопка «Играть», новости, ссылки на соцсети.

## 1. Запуск сервера в Google Cloud

1. Открой https://console.cloud.google.com, создай проект и привяжи платёжный аккаунт (нужен даже для бесплатного уровня).
2. Нажми значок терминала **Cloud Shell** справа вверху.
3. В Cloud Shell:
   ```bash
   git clone https://github.com/<твой-ник>/winter-crmp.git
   cd winter-crmp
   gcloud config set project <ID_ПРОЕКТА>
   ```
4. Скачай **Linux-версию сервера CRMP** с официального сайта CRMP, загрузи архив в Cloud Shell (меню «⋮» → Upload) и переложи:
   ```bash
   mv ~/<имя_архива> server/crmp-server.tar.gz   # или .zip
   ```
5. Запусти:
   ```bash
   ./deploy/gcloud-deploy.sh
   ```
   В конце скрипт выведет IP сервера и RCON-пароль.

Обновить мод после правок: `./deploy/gcloud-deploy.sh update`.

**Первый админ:** зайди на сервер, введи `/rcon login <пароль>`, затем `/makeadmin <свой id> 3`.

**Спавн:** карта CRMP отличается от San Andreas. Встань в нужную точку, введи `/pos` и подставь координаты в `SPAWN_X/Y/Z/A` в `winter.pwn`.

## 2. Лаунчер (APK)

1. Открой `launcher/gradle.properties` и впиши свои данные: `winter.serverHost` (IP из шага 1), `winter.clientPackage` (пакет мобильного клиента CRMP), ссылки.
2. Запушь изменения. GitHub Actions соберёт `WinterLauncher.apk`: вкладка **Actions** → последний запуск → Artifacts. Если создать тег `v0.1`, APK появится в Releases.

Локальная сборка: `cd launcher && ./gradlew assembleRelease` (нужен Android SDK).

Новости — JSON по ссылке `winter.newsUrl`, например файл в этом же репозитории:
```json
[{"title": "Открытие сервера!", "text": "Ждём всех 1 января"}]
```

## Ограничения

- Пароли хешируются простым солёным алгоритмом, потому что в CRMP 0.3e нет встроенного SHA-256. Для серьёзного проекта поставь плагин bcrypt.
- APK подписан отладочным ключом. Для Google Play создай свой ключ.
- Сам мобильный клиент игры (модифицированная GTA SA) в проект не входит: файлы игры принадлежат Rockstar.
