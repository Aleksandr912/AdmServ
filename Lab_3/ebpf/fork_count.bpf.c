// fork_count.bpf.c — счётчик форков для ebpf_exporter
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 1);
    __type(key, __u32);
    __type(value, __u64);
} fork_count SEC(".maps");

SEC("tracepoint/sched/sched_process_fork")
int count_fork(void *ctx)
{
    __u32 key = 0;
    __u64 *val = bpf_map_lookup_elem(&fork_count, &key);
    if (val)
        __sync_fetch_and_add(val, 1);
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
