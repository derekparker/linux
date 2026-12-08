/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_SIMD_REGS_H
#define _LINUX_SIMD_REGS_H

#include <linux/errno.h>
#include <linux/types.h>

/* Largest regset prefix read_user_simd_reg() copies to reach a register. */
#define USER_SIMD_REGSET_MAX	512

#ifdef CONFIG_HAVE_USER_SIMD_REG_ACCESS
/**
 * arch_user_simd_reg_offset - Locate a user SIMD register in a regset
 * @regno: architecture-defined SIMD register number
 * @len: architecture-defined number of bytes to read
 * @note_type: set to the ELF note type (NT_*) of the regset holding it
 *
 * Aliases such as XMM, YMM and ZMM share a register number. Each
 * architecture defines the register numbers and supported lengths, and
 * whether the current task's register layout is supported.
 *
 * Return: byte offset of the register's low-order bytes in the regset,
 * -EINVAL for an invalid register or length, or -EOPNOTSUPP when the
 * current task's layout is not supported.
 */
int arch_user_simd_reg_offset(u32 regno, u32 len, unsigned int *note_type);

int read_user_simd_reg(u32 regno, void *dst, u32 len);
#else
static inline int read_user_simd_reg(u32 regno, void *dst, u32 len)
{
	return -EOPNOTSUPP;
}
#endif

#endif /* _LINUX_SIMD_REGS_H */
