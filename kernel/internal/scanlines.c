#ifndef SCANLINES_C
#define SCANLINES_C

#include <snes.h>
#include <kernel/types.h>

#define BMX_REG_VTIMEL (*(volatile u8 *)0x4209)
#define BMX_REG_VTIMEH (*(volatile u8 *)0x420A)

extern const BmxSystemManifest bmx_manifest;

static u8 _bmx_scanline_count = 0;
static u8 _bmx_scanline_idx = 0;

static void _bmx_scanlines_sort_indices(const BmxActiveScanline *queue, u8 *order, u8 n)
{
	u8 i, rem, key_idx, key_line, prev_idx;
	u8 *p_cur, *p_j;

	i = n;
	p_cur = order + n;
	while (i--)
	{
		*(--p_cur) = i;
	}

	if (n <= 1)
		return;

	rem = n - 1;
	p_cur = order + 1;

	do
	{
		key_idx = *p_cur;
		key_line = queue[key_idx].line;
		p_j = p_cur;

		while (p_j != order)
		{
			prev_idx = *(p_j - 1);
			if (queue[prev_idx].line <= key_line)
			{
				break;
			}
			*p_j = prev_idx;
			--p_j;
		}

		*p_j = key_idx;
		++p_cur;
	} while (--rem);
}

static void _bmx_scanlines_rebuild(void)
{
	const BmxAppDesc *const *apps = _bmx_session_active_apps();
	BmxActiveScanline *q_ptr = bmx_manifest.scanline_queue;
	u8 *order = bmx_manifest.scanline_order;
	u8 capacity = bmx_manifest.scanline_capacity;
	u8 count = 0;
	const BmxAppDesc *app;
	const BmxScanlineHook *sh;
	const BmxSignalHook *const *sigh;
	const BmxSignalHook *hook;
	BmxFunc func;

	_bmx_scanline_count = 0;
	_bmx_scanline_idx = 0;

	if (!apps || !q_ptr || !order || capacity == 0)
		return;

	while ((app = *apps) != NULL)
	{
		sh = app->scanlines != NULL ? *app->scanlines : NULL;
		if (sh)
		{
			while ((func = sh->func) != NULL)
			{
				if (count == capacity)
					goto queue_full;
				q_ptr->line = sh->line;
				q_ptr->signal_id = ANY_VALUE;
				q_ptr->expected_value = 0;
				q_ptr->func = func;
				++q_ptr;
				++count;
				++sh;
			}
		}

		sigh = app->signals != NULL ? *app->signals : NULL;
		if (sigh)
		{
			while ((hook = *sigh) != NULL)
			{
				func = hook->func;
				if (hook->moment == BMX_MOMENT_SCANLINE)
				{
					if (count == capacity)
						goto queue_full;
					q_ptr->line = hook->line;
					q_ptr->signal_id = hook->signal_id;
					q_ptr->expected_value = hook->expected_value;
					q_ptr->func = func;
					++q_ptr;
					++count;
				}
				++sigh;
			}
		}
		++apps;
	}

queue_full:
	_bmx_scanline_count = count;

	if (count > 1)
	{
		_bmx_scanlines_sort_indices(bmx_manifest.scanline_queue, order, count);
	}
	else if (count == 1)
	{
		*order = 0;
	}
}

static void _bmx_scanlines_arm_next(void)
{
	u8 idx = _bmx_scanline_idx;

	if (idx < _bmx_scanline_count)
	{
		BMX_REG_VTIMEL = bmx_manifest.scanline_queue[bmx_manifest.scanline_order[idx]].line;
		BMX_REG_VTIMEH = 0;
		REG_NMITIMEN = 0xA1;
	}
	else
	{
		REG_NMITIMEN = 0x81;
	}
}

void bmx_irq_handler(void)
{
	BmxActiveScanline *queue = bmx_manifest.scanline_queue;
	u8 *order_ptr;
	BmxActiveScanline *item;
	u16 *bus = bmx_manifest.signal_bus;
	u16 sig, current_val, expected;
	u8 idx = _bmx_scanline_idx;
	u8 count = _bmx_scanline_count;
	u8 current_line;

	volatile u8 ack = REG_TIMEUP;
	(void)ack;

	if (idx >= count)
		return;

	order_ptr = bmx_manifest.scanline_order + idx;
	item = &queue[*order_ptr];
	current_line = item->line;

	do
	{
		sig = item->signal_id;
		if (sig == ANY_VALUE)
		{
			item->func();
		}
		else
		{
			current_val = bus[sig];
			if (current_val != 0)
			{
				expected = item->expected_value;
				if (current_val == expected || expected == ANY_VALUE)
				{
					item->func();
				}
			}
		}

		++idx;
		if (idx >= count)
			break;

		++order_ptr;
		item = &queue[*order_ptr];
	} while (item->line == current_line);

	_bmx_scanline_idx = idx;

	if (idx < count)
	{
		BMX_REG_VTIMEL = item->line;
		BMX_REG_VTIMEH = 0;
		REG_NMITIMEN = 0xA1;
	}
	else
	{
		REG_NMITIMEN = 0x81;
	}
}

static void _bmx_scanlines_reset_frame(void)
{
	_bmx_scanline_idx = 0;
	_bmx_scanlines_arm_next();
}

#endif
