# Lab 1 — Архивация каталога и выгрузка на FTP

## Что делает

Shell-скрипт `backup.sh` архивирует указанный каталог и отправляет архив
на первый доступный FTP-сервер в заданной подсети. Запускается из cron
и из systemd.

## Требования

- Bash 4+
- `tar`, `gzip`, `curl`, `awk`
- FTP-сервер с доступом на запись (пример конфига — `vsftpd.conf.example`)
- Пользователь `backup` для запуска из systemd/cron (см. `docs/setup.md`)

## Использование

```bash
./backup.sh <каталог> <сеть>
./backup.sh <каталог> <сеть> <маска>
```

Сеть задаётся в одном из двух форматов:

```bash
./backup.sh /srv/data 192.168.1.0/24
./backup.sh /srv/data 192.168.1.0 255.255.255.0
```

Аргументы:

| Аргумент  | Описание                                              |
|-----------|-------------------------------------------------------|
| `каталог` | Абсолютный путь к каталогу для архивирования          |
| `сеть`    | `IP/префикс` или `IP` (в паре с маской)               |
| `маска`   | Маска сети в виде 4 октетов (опционально)             |

## Переменные окружения

| Переменная         | По умолчанию | Назначение                         |
|--------------------|--------------|------------------------------------|
| `FTP_USER`         | `backup`     | Логин FTP                          |
| `FTP_PASS`         | —            | Пароль FTP (обязателен)            |
| `FTP_PORT`         | `21`         | Порт FTP                           |
| `FTP_REMOTE_DIR`   | `incoming`   | Каталог назначения на FTP          |
| `SCAN_TIMEOUT`     | `2`          | Таймаут проверки/подключения, сек  |
| `ARCHIVE_KEEP_DIR` | `/var/tmp`   | Куда класть архив, если FTP не найден |

## Коды возврата

| Код | Значение                                              |
|-----|-------------------------------------------------------|
| `0` | Архив создан и принят FTP-сервером                    |
| `2` | Ошибка аргументов / валидации / конфигурации          |
| `3` | FTP не найден или ни один сервер не принял архив      |
| `4` | Ошибка архивации                                      |

## Как это работает

1. Проверяет аргументы: каталог — абсолютный путь, существует, является каталогом.
2. Валидирует сеть на `awk`: октеты 0–255, без ведущих нулей, маска непрерывна,
   префикс в диапазоне `/16..32`, в подсети есть адреса для перебора.
3. Архивирует содержимое каталога без полного пути:
   `( cd "$src_dir" && tar -cf - . ) | gzip -9`, имя `backup_<basename>_<epoch>.tar.gz`.
4. Перебирает адреса по порядку, проверяет доступность FTP через bash `/dev/tcp`
   под `timeout`, затем выгружает архив через `curl --ftp-create-dirs`.
   Логин/пароль передаются через временный `curl -K` конфиг с `umask 077`,
   чтобы не светить их в аргументах процесса.
5. Останавливается на первом принявшем сервере. Если никто не принял —
   сохраняет архив в `/var/tmp` и возвращает код `3`.

## Установка

```bash
sudo useradd --system --no-create-home --shell /usr/sbin/nologin backup || true
sudo install -d -o backup -g backup /var/log/backup
sudo install -d /opt/lab1
sudo install -m 755 backup.sh /opt/lab1/backup.sh
sudo install -m 600 -o backup -g backup backup.env.example /etc/backup.env   # вписать пароль
sudo install -m 644 backup.cron /etc/cron.d/backup
sudo install -m 644 backup.service backup.timer /etc/systemd/system/
sudo systemctl daemon-reload && sudo systemctl enable --now backup.timer
```

## Запуск и проверка

```bash
FTP_USER=backup FTP_PASS=secret bash backup.sh /srv/data 192.168.1.0/24
bash backup.sh ./data 192.168.1.0/24; echo "rc=$?"   # валидация аргументов -> 2
sudo systemctl start backup.service && journalctl -u backup.service -n 20
systemctl list-timers backup.timer
```

## Тестирование FTP-сервера

```bash
pip install pyftpdlib
python3 -m pyftpdlib -p 21 -w -d /tmp/ftp_root
```

Или через `vsftpd` с конфигом из `vsftpd.conf.example`.

## Лицензия

MIT
