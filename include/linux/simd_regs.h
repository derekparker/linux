/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_SIMD_REGS_H
#define _LINUX_SIMD_REGS_H

#include <linux/errno.h>
#include <linux/types.h>

/**
 * arch_read_user_simd_reg - Read one of the current task's user SIMD registers
 * @regno: architecture-defined SIMD register number
 * @dst: destination buffer, at least @len bytes
 * @len: architecture-defined number of bytes to read
 *
 * The architecture defines register numbering, which lengths are supported,
 * and which CPUs support the operation. @len selects the width: the bytes
 * written are the low-order @len bytes of the register's in-memory
 * representation, so the widths of an aliased register file (for example
 * XMM/YMM/ZMM) share a @regno. Implementations must validate all arguments
 * before writing to @dst. On success they must write exactly @len bytes and
 * return @len. On failure they must not modify @dst, so callers cannot
 * observe partial or stale register state.
 *
 * The caller must be in task context with interrupts enabled; preemption may
 * already be disabled. The architecture must reject kernel and user-worker
 * threads, and must safely reject the operation whenever the live SIMD state
 * or its saved image does not belong to the current task's user context:
 * while the kernel or a guest owns the registers, and while the
 * architecture's own register state management is in progress.
 *
 * Return: number of bytes written on success, -EINVAL for an invalid
 * register or length, -EAGAIN when this call's context cannot yield the
 * register, or -EOPNOTSUPP when the architecture has no implementation.
 */
#ifdef CONFIG_HAVE_USER_SIMD_REG_ACCESS
int arch_read_user_simd_reg(u32 regno, void *dst, u32 len);
#else
static inline int arch_read_user_simd_reg(u32 regno, void *dst, u32 len)
{
	return -EOPNOTSUPP;
}
#endif

#endif /* _LINUX_SIMD_REGS_H */
