// SPDX-License-Identifier: GPL-2.0-only
#include <linux/export.h>
#include <linux/slab.h>
#include <linux/regset.h>
#include <linux/sched.h>
#include <linux/simd_regs.h>

static int __regset_get(struct task_struct *target,
			const struct user_regset *regset,
			unsigned int size,
			void **data)
{
	void *p = *data, *to_free = NULL;
	int res;

	if (!regset->regset_get)
		return -EOPNOTSUPP;
	if (size > regset->n * regset->size)
		size = regset->n * regset->size;
	if (!p) {
		to_free = p = kvzalloc(size, GFP_KERNEL);
		if (!p)
			return -ENOMEM;
	}
	res = regset->regset_get(target, regset,
			   (struct membuf){.p = p, .left = size});
	if (res < 0) {
		kvfree(to_free);
		return res;
	}
	*data = p;
	return size - res;
}

int regset_get(struct task_struct *target,
	       const struct user_regset *regset,
	       unsigned int size,
	       void *data)
{
	return __regset_get(target, regset, size, &data);
}
EXPORT_SYMBOL(regset_get);

int regset_get_alloc(struct task_struct *target,
		     const struct user_regset *regset,
		     unsigned int size,
		     void **data)
{
	*data = NULL;
	return __regset_get(target, regset, size, data);
}
EXPORT_SYMBOL(regset_get_alloc);

/**
 * copy_regset_to_user - fetch a thread's user_regset data into user memory
 * @target:	thread to be examined
 * @view:	&struct user_regset_view describing user thread machine state
 * @setno:	index in @view->regsets
 * @offset:	offset into the regset data, in bytes
 * @size:	amount of data to copy, in bytes
 * @data:	user-mode pointer to copy into
 */
int copy_regset_to_user(struct task_struct *target,
			const struct user_regset_view *view,
			unsigned int setno,
			unsigned int offset, unsigned int size,
			void __user *data)
{
	const struct user_regset *regset = &view->regsets[setno];
	void *buf;
	int ret;

	ret = regset_get_alloc(target, regset, size, &buf);
	if (ret > 0)
		ret = copy_to_user(data, buf, ret) ? -EFAULT : 0;
	kvfree(buf);
	return ret;
}

#ifdef CONFIG_HAVE_USER_SIMD_REG_ACCESS
/**
 * read_user_simd_reg - Read one of the current task's user SIMD registers
 * @regno: architecture-defined SIMD register number
 * @dst: destination buffer, at least @len bytes
 * @len: architecture-defined number of bytes to read
 *
 * Copy the low-order @len bytes of the register from the regset that
 * ptrace and core dumps use. Leave @dst untouched on error.
 *
 * The caller must be handling a user breakpoint or return probe for the
 * current task, with interrupts enabled. The caller may hold
 * rcu_read_lock() and have migration disabled; this function does not
 * sleep.
 *
 * Return: @len on success, -EINVAL for an invalid register or length,
 * -EOPNOTSUPP when the current task's registers can't be read this way,
 * or another negative error from the regset.
 */
int read_user_simd_reg(u32 regno, void *dst, u32 len)
{
	const struct user_regset_view *view = task_user_regset_view(current);
	u8 buf[USER_SIMD_REGSET_MAX];
	unsigned int note_type, i;
	int off, ret;

	off = arch_user_simd_reg_offset(regno, len, &note_type);
	if (off < 0)
		return off;
	if (WARN_ON_ONCE(off + len > sizeof(buf)))
		return -EINVAL;

	for (i = 0; i < view->n; i++) {
		if (view->regsets[i].core_note_type == note_type)
			break;
	}
	if (i == view->n)
		return -EOPNOTSUPP;

	ret = regset_get(current, &view->regsets[i], off + len, buf);
	if (ret < 0)
		return ret;
	if ((u32)ret < off + len)
		return -EOPNOTSUPP;

	memcpy(dst, buf + off, len);
	return len;
}
#endif /* CONFIG_HAVE_USER_SIMD_REG_ACCESS */
