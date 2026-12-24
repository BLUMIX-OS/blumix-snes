#ifndef _KERNEL_CALLS_H
#define _KERNEL_CALLS_H

#include <snes.h>
#include <kernel/types.h>

#define _BMX_CALL_CAPACITY 16
#define _BMX_CALL_MASK     (_BMX_CALL_CAPACITY - 1)

extern BmxFunc _bmx_call_queue[];
extern u8 _bmx_call_head;
extern u8 _bmx_call_tail;
extern u8 _bmx_call_count;

#define call(FUNC) \
    do { \
        if (_bmx_call_count < _BMX_CALL_CAPACITY) { \
            _bmx_call_queue[_bmx_call_tail] = (FUNC); \
            _bmx_call_tail = (_bmx_call_tail + 1) & _BMX_CALL_MASK; \
            ++_bmx_call_count; \
        } \
    } while (0)

#endif
