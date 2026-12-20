## Дагелис АЮ. ИКС23-1Б
## Администрирование серверов — лабораторные работы
## Состав репозитория

| Лаба | Тема | Папка | Ключевые инструменты |
|---|---|---|---|
| Lab 1 | Backup каталога на FTP | [`Lab_1/`](Lab_1/) | `bash`, `tar`, `curl`, `cron`, `systemd` |
| Lab 2 | Polling (`ps`) против eBPF (`bpftrace`) | [`Lab_2/`](Lab_2/) | `bash`, `ps`, `bpftrace` |
| Lab 3 | eBPF-счётчики в Prometheus + Grafana | [`Lab_3/`](Lab_3/) | `ebpf_exporter`, `Docker`, `Prometheus`, `Grafana` |

## Структура

```
.
├── README.md
├── Lab_1/
│   ├── README.md
│   ├── backup.sh
│   ├── backup.env.example
│   ├── backup.service
│   ├── backup.timer
│   ├── backup.cron
│   ├── vsftpd.conf.example
│   ├── .gitignore
│   └── docs/
│       └── setup.md
├── Lab_2/
│   ├── README.md
│   ├── count_ps.sh
│   ├── spawn_processes.sh
│   ├── compare.sh
│   └── results/
│       ├── idle.ps
│       ├── idle.bpf
│       ├── load.ps
│       └── load.bpf
└── Lab_3/
    ├── README.md
    ├── ebpf/
    │   └── fork_count.bpf.c
    ├── exporter/
    │   ├── fork_count.yaml
    │   └── ebpf_exporter.service
    ├── docker/
    │   ├── docker-compose.yml
    │   └── prometheus.yml
    └── grafana/
        └── dashboard.json
```

## Lab 1 — Backup каталога на FTP

Shell-скрипт `backup.sh`, который архивирует указанный каталог и отправляет
архив на первый доступный FTP-сервер в заданной подсети.

- Поддержка сети в двух форматах: `IP/префикс` и `IP маска`.
- Валидация аргументов и сети на `awk`, без внешних зависимостей.
- Логин/пароль FTP передаются через временный `curl -K` конфиг.
- Коды возврата `0/2/3/4`, сохранение архива при неудаче.
- Запуск из `cron` и `systemd` (service + timer).

Подробности: [`Lab_1/README.md`](Lab_1/README.md), установка: [`Lab_1/docs/setup.md`](Lab_1/docs/setup.md).

## Lab 2 — Polling (`ps`) против eBPF (`bpftrace`)

Демонстрация того, что классический `ps` не видит короткоживущие процессы,
а `bpftrace` фиксирует каждый форк в ядре.

- `count_ps.sh` — polling `ps` с шагом 0.1 с, отсечение kernel threads,
  подсчёт уникальных PID.
- `spawn_processes.sh` — генератор короткоживущих процессов (`/bin/true`).
- `compare.sh` — одновременный замер `ps` и `bpftrace` в режимах `--idle`
  и `--load`, сохранение результатов в `results/`.
- Tracepoint `sched:sched_process_fork`, окно через `interval:s:N { exit(); }`.

Подробности: [`Lab_2/README.md`](Lab_2/README.md).

## Lab 3 — eBPF-счётчики в Prometheus + Grafana

Экспорт счётчика eBPF (форки из Lab 2) через штатный `ebpf_exporter` от
Cloudflare, сбор метрик Prometheus и визуализация в Grafana.

- `ebpf_exporter` работает на хосте, отдаёт метрики на `:9435`.
- Prometheus и Grafana подняты в Docker, Prometheus ходит на хост через
  `host.docker.internal`.
- Дашборд Grafana с панелями `rate(fork_count_total[1m])` и `fork_count_total`.

Подробности: [`Lab_3/README.md`](Lab_3/README.md).

## Требования

Общие для всех работ:

- Linux (ядро 5.8+ для Lab 2 и Lab 3)
- `bash` 4+
- `git`

Для отдельных работ:

- **Lab 1** — `tar`, `gzip`, `curl`, `awk`, FTP-сервер (`vsftpd` или `pyftpdlib`).
- **Lab 2** — `ps`, `bpftrace`, root для eBPF.
- **Lab 3** — Docker + Docker Compose, `ebpf_exporter`, `CAP_BPF`/`CAP_PERFMON`.

## Быстрый старт

```bash
git clone <url> Labs_ServerAdministration
cd Labs_ServerAdministration

# Lab 1
sudo bash Lab_1/backup.sh /srv/data 192.168.1.0/24

# Lab 2
sudo bash Lab_2/compare.sh --load 8

# Lab 3
sudo ebpf_exporter --config.dir=Lab_3/exporter --config.names=fork_count
cd Lab_3/docker && docker compose up -d
```

## Лицензия

MIT
