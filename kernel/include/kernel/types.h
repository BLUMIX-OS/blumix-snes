#ifndef KERNEL_TYPES_H
#define KERNEL_TYPES_H

#include <snes.h>

#define SESSION_NONE  0xFF
#define ANY_VALUE     0xFFFF

typedef void (*BmxFunc)(void);

typedef enum {
    BMX_PHASE_ENTER = 0,
    BMX_PHASE_EXIT,
    BMX_PHASE_TICK,
    BMX_PHASE_PREVBLANK,
    BMX_PHASE_VBLANK,
    BMX_PHASE_COUNT
} BmxPhase;

typedef enum {
    BMX_MOMENT_ENTER = 0,
    BMX_MOMENT_EXIT,
    BMX_MOMENT_TICK,
    BMX_MOMENT_PREVBLANK,
    BMX_MOMENT_VBLANK,
    BMX_MOMENT_SCANLINE,
    BMX_MOMENT_COUNT
} BmxMoment;

typedef struct {
    u16 signal_id;
    u16 expected_value;
    u8 moment;
    u8 line;
    BmxFunc func;
    u8 _pad[6];
} BmxSignalHook;

typedef struct {
    u8 line;
    u8 _pad[3];
    BmxFunc func;
} BmxScanlineHook;

typedef struct {
    BmxFunc hooks[BMX_PHASE_COUNT];
    const BmxSignalHook *signals;
    const BmxScanlineHook *scanlines;
} BmxAppDesc;

typedef struct {
    u8 line;
    u8 _pad0;
    u16 signal_id;
    u16 expected_value;
    BmxFunc func;
    u8 _pad1[6];
} BmxActiveScanline;

typedef struct {
    const BmxAppDesc * const * const *sessions;
    u8 entry_session;
    u16 *signal_bus;
    const u16 *signal_init;
    u16 signal_count;
    BmxActiveScanline *scanline_queue;
    u8 *scanline_order;
    u8 scanline_capacity;
    BmxFunc on_start;
    BmxFunc on_close;
} BmxSystemManifest;

#endif
