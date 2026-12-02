// SPDX-License-Identifier: GPL-2.0
#include "vmlinux.h"
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>
#include <errno.h>

char _license[] SEC("license") = "GPL";

extern int bpf_get_user_simd_reg(void *dst, __u32 dst__sz, __u32 regno) __ksym;
extern void bpf_kfunc_trigger_ctx_check(void) __ksym;
extern void bpf_kfunc_trigger_kernel_fpu(void) __ksym;

/* Contexts probed, indexing the counters below; mirrored in the prog_test. */
enum {
	CTX_FPU_CORE,
	CTX_KERNEL_FPU,
	CTX_HARDIRQ,
	CTX_SOFTIRQ,
	CTX_MAX,
};

int my_pid = 0;
__u64 hits[CTX_MAX] = {};
__u64 rejected[CTX_MAX] = {};
int unexpected_rc[CTX_MAX] = {};

/*
 * Every refusal reachable from a selftest is context-dependent, so all of
 * them must be -EAGAIN. -EOPNOTSUPP would mean the architecture has no
 * implementation, which is not the case here, and success would mean the
 * read escaped a context it should have been refused in; record either as
 * unexpected.
 */
static __always_inline void probe(int c)
{
	__u64 buf[2];
	int rc;

	rc = bpf_get_user_simd_reg(buf, sizeof(buf), 0);
	__sync_fetch_and_add(&hits[c], 1);
	if (rc == -EAGAIN)
		__sync_fetch_and_add(&rejected[c], 1);
	else
		unexpected_rc[c] = rc;
}

/*
 * Attached to x86 FPU core functions that only run inside a fpregs_lock()
 * section or with interrupts disabled.
 */
SEC("kprobe.multi")
int handle_fpu_core(struct pt_regs *ctx)
{
	if ((bpf_get_current_pid_tgid() >> 32) == my_pid)
		probe(CTX_FPU_CORE);
	return 0;
}

/* Inside kernel_fpu_begin()/kernel_fpu_end() in this task's context */
SEC("kprobe.multi/bpf_testmod_test_kernel_fpu_fn")
int handle_kernel_fpu(struct pt_regs *ctx)
{
	if ((bpf_get_current_pid_tgid() >> 32) == my_pid)
		probe(CTX_KERNEL_FPU);
	return 0;
}

/* irq_work: hardirq context */
SEC("kprobe.multi/bpf_testmod_test_hardirq_fn")
int handle_hardirq(struct pt_regs *ctx)
{
	probe(CTX_HARDIRQ);
	return 0;
}

/* tasklet: softirq context */
SEC("kprobe.multi/bpf_testmod_test_softirq_fn")
int handle_softirq(struct pt_regs *ctx)
{
	probe(CTX_SOFTIRQ);
	return 0;
}

/* Run via bpf_prog_test_run() from the test process */
SEC("syscall")
int trigger_kernel_contexts(void *ctx)
{
	bpf_kfunc_trigger_kernel_fpu();
	bpf_kfunc_trigger_ctx_check();
	return 0;
}
