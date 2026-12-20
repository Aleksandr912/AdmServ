# Lab 3 — eBPF-счётчики в Prometheus + Grafana

## Что делает

Берёт счётчик eBPF (форки из ЛР №2), экспортирует его через штатный
`ebpf_exporter` от Cloudflare, собирает Prometheus и показывает в Grafana.
Экспортер работает на хосте, Prometheus и Grafana — в Docker.

## Архитектура

```
Хост: ebpf_exporter (:9435) ── scrape ──> Docker: Prometheus (:9090)
                                              │
                                              └──> Grafana (:3000)
```

## Требования

- Linux с eBPF (ядро 5.8+)
- `CAP_BPF`, `CAP_PERFMON` (или root)
- Docker + Docker Compose
- `ebpf_exporter` (сборка из исходников Cloudflare)

## Запуск

### 1. Собрать ebpf_exporter

```bash
git clone https://github.com/cloudflare/ebpf_exporter.git
cd ebpf_exporter
make build
sudo cp ebpf_exporter /usr/local/bin/
```

### 2. Запустить экспортер на хосте

```bash
sudo ebpf_exporter \
  --config.dir=Lab_3/exporter \
  --config.names=fork_count \
  --web.listen-address=:9435
```

Проверка: `curl -s http://localhost:9435/metrics | grep fork_count`

### 3. Поднять Prometheus + Grafana

```bash
cd Lab_3/docker
docker compose up -d
```

### 4. Импортировать дашборд

Grafana (`http://localhost:3000`, admin/admin) → Dashboards → Import →
`Lab_3/grafana/dashboard.json` → выбрать Prometheus datasource.

## Метрики

| Метрика | Тип | Описание |
|---|---|---|
| `fork_count_total` | counter | Суммарное число `sched_process_fork` |

## Проверка

```bash
# экспортер отдаёт метрику
curl -s http://localhost:9435/metrics | grep fork_count_total

# Prometheus видит target
curl -s http://localhost:9090/api/v1/targets | grep ebpf_exporter

# запрос в Prometheus
curl -s 'http://localhost:9090/api/v1/query?query=fork_count_total'
```

## Почему штатный ebpf_exporter

`node_exporter` не поддерживает eBPF по политике безопасности — ему нужны
повышенные привилегии, а он спроектирован работать без них .
`ebpf_exporter` от Cloudflare — штатный инструмент именно для eBPF-метрик:
читает map из ядра и отдаёт Prometheus-совместимые counter/histogram .
