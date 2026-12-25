#ifndef _KERNEL_CALLS_H
#define _KERNEL_CALLS_H

#include <snes.h>
#include <kernel/types.h>

#define _BMX_CALL_CAPACITY 16
#define _BMX_CALL_MASK (_BMX_CALL_CAPACITY - 1)

extern BmxFunc bmx_call_queue[];
extern u8 bmx_call_head;
extern u8 bmx_call_tail;
extern u8 bmx_call_count;

#define call(FUNC) \
	do \
	{ \
		if (bmx_call_count < _BMX_CALL_CAPACITY) \
		{ \
			bmx_call_queue[bmx_call_tail] = (FUNC); \
			bmx_call_tail = (bmx_call_tail + 1) & _BMX_CALL_MASK; \
			++bmx_call_count; \
		} \
	} while (0)

#endif
