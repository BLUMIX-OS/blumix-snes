#ifndef CALL_C
#define CALL_C

#include <snes.h>
#include <kernel/types.h>

#define BMX_CALL_CAPACITY 16
#define BMX_CALL_MASK     (BMX_CALL_CAPACITY - 1)

BmxFunc _bmx_call_queue[BMX_CALL_CAPACITY];
u8 _bmx_call_head  = 0;
u8 _bmx_call_tail  = 0;
u8 _bmx_call_count = 0;

static void _bmx_calls_clear(void) {
    _bmx_call_head  = 0;
    _bmx_call_tail  = 0;
    _bmx_call_count = 0;
}

static void _bmx_calls_flush(void) {
    u8 pending = _bmx_call_count;
    BmxFunc fn;

    while (pending--) {
        fn = _bmx_call_queue[_bmx_call_head];
        _bmx_call_head = (_bmx_call_head + 1) & BMX_CALL_MASK;
        --_bmx_call_count;
        fn();
    }
}

#endif
