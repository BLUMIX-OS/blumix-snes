#ifndef CALL_C
#define CALL_C

#include <snes.h>
#include <kernel/types.h>

#define BMX_CALL_CAPACITY 16
#define BMX_CALL_MASK (BMX_CALL_CAPACITY - 1)

BmxFunc bmx_call_queue[BMX_CALL_CAPACITY];
u8 bmx_call_head = 0;
u8 bmx_call_tail = 0;
u8 bmx_call_count = 0;

static void _bmx_calls_clear(void)
{
	bmx_call_head = 0;
	bmx_call_tail = 0;
	bmx_call_count = 0;
}

static void _bmx_calls_flush(void)
{
	u8 pending = bmx_call_count;
	BmxFunc fn;

	while (pending--)
	{
		fn = bmx_call_queue[bmx_call_head];
		bmx_call_head = (bmx_call_head + 1) & BMX_CALL_MASK;
		--bmx_call_count;
		fn();
	}
}

#endif
