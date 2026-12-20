# ЛР №2. Polling (`ps`) против eBPF (`bpftrace`)

## Что за работа
Нужно на практике показать, что polling через `ps` пропускает короткоживущие процессы, а eBPF (`bpftrace`) видит каждый форк в ядре. Решение сравнивает [`count_ps.sh`](count_ps.sh) (опрос раз в 0.1 с) и однострочник bpftrace на `tracepoint:sched:sched_process_fork`.

## Как выполняется
- [`count_ps.sh`](count_ps.sh) в цикле снимает `ps -eo pid=,comm=`, отбрасывает ядерные потоки (`awk '$2 !~ /^\[/ {print $1}'`) и печатает `duration=... snapshots=... unique_pids=... total_observations=...`.
- Однострочник bpftrace считает форки в карте `@fork_count`: `tracepoint:sched:sched_process_fork { @fork_count = count(); }`; окно ограничивает `interval:s:N { exit(); }`.
- [`compare.sh`](compare.sh) запускает bpftrace в фоне, ждёт `Attaching`, параллельно запускает `count_ps.sh` и (в `--load`) генератор [`spawn_processes.sh`](spawn_processes.sh) с пачками `/bin/true`, затем считает пропуски `(bpf - unique_pids) / bpf * 100`.
- Результаты: `results/idle.ps`, `results/idle.bpf`, `results/load.ps`, `results/load.bpf`.

## Установка
Требуются `bash`, `ps`, `bpftrace` и root для eBPF.

```bash
sudo apt install bpftrace    # или пакет из репозитория дистрибутива
sudo bpftrace -l 'tracepoint:sched:sched_process_fork'
```

## Запуск и проверка

```bash
sudo bash lab2/compare.sh --idle 8
sudo bash lab2/compare.sh --load 8
bash lab2/count_ps.sh 8
```

### Режимы `compare.sh`

- `--idle` — замер без искусственной нагрузки. `ps` видит долгоживущие PID,
  `bpftrace` считает только новые форки. В простое форков почти нет, поэтому
  `bpftrace` может показать меньше, чем `unique_pids` — это нормально и
  обрабатывается отдельной веткой `verdict` в `compare.sh`.
- `--load` — замер с генератором [`spawn_processes.sh`](spawn_processes.sh).
  Генератор в цикле запускает пачки `/bin/true &` и сразу `wait`, так что
  каждый потомок успевает родиться и умереть внутри окна замера. Именно в
  этом режиме видна разница: `bpftrace` фиксирует почти все `spawned`, а `ps`
  — лишь малую часть.

## Пример вывода

### `--idle`

```
===== итог (idle, 8 с) =====
polling (ps) : duration=8 snapshots=79 unique_pids=142 total_observations=...
bpftrace     : @fork_count = 37
сравнение    : пропусков нет: bpftrace=37 <= unique_pids=142 (в простое ps видит долгоживущие PID, bpftrace — только новые форки)
```

### `--load`

```
===== итог (load, 8 с) =====
polling (ps) : duration=8 snapshots=80 unique_pids=156 total_observations=...
генератор    : duration=8 batch=60 waves=133 spawned=7980
bpftrace     : @fork_count = 8123
сравнение    : polling пропустил 7967 событий (98.1% от счётчика bpftrace)
```

Цифры зависят от системы; важно соотношение: в `--load` `bpftrace`
показывает на порядок больше, чем `ps`.

## Замечания

1. **`sched_process_fork` считает и потоки.** Точка трассировки в планировщике
   срабатывает на каждый `fork`/`clone`/`vfork`, включая создание потоков
   внутри процесса. `count_ps.sh` потоки не отсекает (отсекаются только
   kernel threads — имена в квадратных скобках), поэтому сравнение остаётся
   корректным: оба инструмента «видят» и процессы, и потоки, но `ps` — только
   в моменты снимка, а `bpftrace` — в момент события.
2. **`bpftrace` требует root** — без `sudo` не запустится.
3. **`interval:s:N { exit(); }`** завершает bpftrace штатно, карта печатается
   при выходе. Внешний `timeout` в `compare.sh` — только страховка с запасом.

## Вывод

`ps` — это polling-инструмент: он делает снимок таблицы процессов в момент
вызова. Процесс, который родился и умер между двумя вызовами `ps`, физически
не попадает в снимок и остаётся невидимым. Чем короче жизнь процесса и чем
реже опрос, тем больше потерь. В режиме `--load` генератор создаёт почти
8000 процессов за 8 секунд, а `ps` с шагом 0.1 с успевает заметить лишь
малую их часть — отсюда расхождение в десятки раз.

`bpftrace` прикрепляется к tracepoint `sched_process_fork` в ядре и получает
событие в момент его совершения — независимо от того, сколько процесс живёт.
Поэтому он фиксирует все форки, включая миллисекундные, и даёт реальную
картину происходящего в ядре с наносекундной точностью.

Разница в 70–98% — ожидаемый результат для системы с активным запуском
короткоживущих процессов (скрипты, утилиты, подпроцессы демонов). Именно
поэтому для мониторинга короткоживущих событий нужны event-driven инструменты
вроде eBPF, а не polling через `ps`/`top`.
