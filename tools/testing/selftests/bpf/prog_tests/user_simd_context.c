// SPDX-License-Identifier: GPL-2.0
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
#include <test_progs.h>
#include "user_simd_context.skel.h"

static void noop_handler(int sig)
{
}

/* Mirrors the enum in progs/user_simd_context.c */
enum {
	CTX_FPU_CORE,
	CTX_KERNEL_FPU,
	CTX_HARDIRQ,
	CTX_SOFTIRQ,
};

static void check_context(struct user_simd_context *skel, int c, const char *name)
{
	char msg[64];

	snprintf(msg, sizeof(msg), "%s_hits", name);
	ASSERT_GT(skel->bss->hits[c], 0, msg);
	snprintf(msg, sizeof(msg), "%s_all_rejected", name);
	ASSERT_EQ(skel->bss->rejected[c], skel->bss->hits[c], msg);
	snprintf(msg, sizeof(msg), "%s_unexpected_rc", name);
	ASSERT_EQ(skel->bss->unexpected_rc[c], 0, msg);
}

/*
 * bpf_get_user_simd_reg() must refuse wherever the live registers and the current task's
 * fpstate need not agree, or where there is no user state to read:
 *
 * - inside the x86 FPU core's own fpregs_lock() sections, which only ever
 *   call save_fpregs_to_fpstate() and fpregs_mark_activate() from there or
 *   with interrupts disabled. Two ordinary operations reach them from this
 *   process with interrupts enabled: returning from a signal handler
 *   restores the registers from the signal frame, and fpu_clone() at fork()
 *   saves the parent's registers for the child;
 * - inside kernel_fpu_begin()/kernel_fpu_end(), entered on behalf of this
 *   task by a bpf_testmod kfunc;
 * - in hardirq and softirq context, entered through bpf_testmod's existing
 *   irq_work and tasklet hooks.
 */
void test_user_simd_context(void)
{
	LIBBPF_OPTS(bpf_kprobe_multi_opts, opts);
	LIBBPF_OPTS(bpf_test_run_opts, topts);
	const char *syms[] = { "fpregs_mark_activate", "save_fpregs_to_fpstate" };
	struct sigaction sa = { .sa_handler = noop_handler }, old;
	struct user_simd_context *skel;
	int status, err, i;
	pid_t pid;

#if !defined(__x86_64__)
	/* The probed functions are x86 FPU internals. */
	test__skip();
	return;
#endif

	skel = user_simd_context__open_and_load();
	if (!ASSERT_OK_PTR(skel, "skel_open_and_load"))
		return;

	skel->bss->my_pid = getpid();

	err = user_simd_context__attach(skel);
	if (!ASSERT_OK(err, "skel_attach"))
		goto cleanup;

	opts.syms = syms;
	opts.cnt = ARRAY_SIZE(syms);
	skel->links.handle_fpu_core = bpf_program__attach_kprobe_multi_opts(
			skel->progs.handle_fpu_core, NULL, &opts);
	if (!ASSERT_OK_PTR(skel->links.handle_fpu_core, "attach_fpu_core"))
		goto cleanup;

	if (!ASSERT_OK(sigaction(SIGUSR1, &sa, &old), "sigaction"))
		goto cleanup;
	raise(SIGUSR1);
	sigaction(SIGUSR1, &old, NULL);

	pid = fork();
	if (pid == 0)
		_exit(0);
	if (ASSERT_GE(pid, 0, "fork"))
		waitpid(pid, &status, 0);

	check_context(skel, CTX_FPU_CORE, "fpu_core");

	err = bpf_prog_test_run_opts(
			bpf_program__fd(skel->progs.trigger_kernel_contexts),
			&topts);
	if (!ASSERT_OK(err, "trigger_kernel_contexts"))
		goto cleanup;

	/* The tasklet runs after the irq_work; give it up to a second. */
	for (i = 0; i < 1000 && !skel->bss->hits[CTX_SOFTIRQ]; i++)
		usleep(1000);

	check_context(skel, CTX_KERNEL_FPU, "kernel_fpu");
	check_context(skel, CTX_HARDIRQ, "hardirq");
	check_context(skel, CTX_SOFTIRQ, "softirq");

cleanup:
	user_simd_context__destroy(skel);
}
