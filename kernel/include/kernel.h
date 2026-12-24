#include <snes.h>
#include <kernel/types.h>
#include <kernel/calls.h>
#include <kernel/assets.h>

void session_switch(u8 session_id);
u8 session_current(void);

void signal_emit(u16 signal_id, u16 value);
u16 signal_get(u16 signal_id);
void signal_clear(u16 signal_id);

extern u8 _bmx_running;
#define kernel_shutdown() do { _bmx_running = 0; } while (0)

#define enter     BMX_MOMENT_ENTER
#define exit      BMX_MOMENT_EXIT
#define tick      BMX_MOMENT_TICK
#define prevblank BMX_MOMENT_PREVBLANK
#define vblank    BMX_MOMENT_VBLANK

#define _BMX_CAT_IMPL(a, b) a##b
#define _BMX_CAT(a, b) _BMX_CAT_IMPL(a, b)

static const BmxFunc _bmx_fn_start;
static const BmxFunc _bmx_fn_close;
static const BmxFunc _bmx_fn_enter;
static const BmxFunc _bmx_fn_exit;
static const BmxFunc _bmx_fn_tick;
static const BmxFunc _bmx_fn_prevblank;
static const BmxFunc _bmx_fn_vblank;

static const BmxSignalHook *_bmx_ptr_triggers;
static const BmxScanlineHook *_bmx_ptr_scanlines;

#define bmx_start(FUNC) \
    void FUNC(void); \
    static const BmxFunc _bmx_fn_start = FUNC; \
    void FUNC(void)

#define bmx_close(FUNC) \
    void FUNC(void); \
    static const BmxFunc _bmx_fn_close = FUNC; \
    void FUNC(void)

#define bmx_enter(FUNC) \
    void FUNC(void); \
    static const BmxFunc _bmx_fn_enter = FUNC; \
    void FUNC(void)

#define bmx_exit(FUNC) \
    void FUNC(void); \
    static const BmxFunc _bmx_fn_exit = FUNC; \
    void FUNC(void)

#define bmx_tick(FUNC) \
    void FUNC(void); \
    static const BmxFunc _bmx_fn_tick = FUNC; \
    void FUNC(void)

#define bmx_prevblank(FUNC) \
    void FUNC(void); \
    static const BmxFunc _bmx_fn_prevblank = FUNC; \
    void FUNC(void)

#define bmx_vblank(FUNC) \
    void FUNC(void); \
    static const BmxFunc _bmx_fn_vblank = FUNC; \
    void FUNC(void)

#define bmx_trigger(SIG, VAL, MOMENT, FUNC) \
    void FUNC(void); \
    static const BmxSignalHook _bmx_trig_item_##FUNC = { \
        (SIG), (VAL), (MOMENT), 0, FUNC, {0, 0, 0, 0, 0, 0} \
    }; \
    void FUNC(void)

#define bmx_trigger_scanline(SIG, VAL, LINE, FUNC) \
    void FUNC(void); \
    static const BmxSignalHook _bmx_trig_item_##FUNC = { \
        (SIG), (VAL), BMX_MOMENT_SCANLINE, (LINE), FUNC, {0, 0, 0, 0, 0, 0} \
    }; \
    void FUNC(void)

#define bmx_scanline(LINE, FUNC) \
    void FUNC(void); \
    static const BmxScanlineHook _bmx_scn_item_##FUNC = { \
        (LINE), {0, 0, 0}, FUNC \
    }; \
    void FUNC(void)

#define bmx_trig(FUNC) _bmx_trig_item_##FUNC
#define bmx_scn(FUNC)  _bmx_scn_item_##FUNC

#define bmx_register_triggers(...) \
    static const BmxSignalHook _bmx_app_triggers_arr[] = { \
        __VA_ARGS__, { 0, 0, 0, 0, NULL, {0, 0, 0, 0, 0, 0} } \
    }; \
    static const BmxSignalHook *_bmx_ptr_triggers = _bmx_app_triggers_arr

#define bmx_register_scanlines(...) \
    static const BmxScanlineHook _bmx_app_scanlines_arr[] = { \
        __VA_ARGS__, { 0, {0, 0, 0}, NULL } \
    }; \
    static const BmxScanlineHook *_bmx_ptr_scanlines = _bmx_app_scanlines_arr

#define bmx_app_extern(NAME) extern const BmxAppDesc _BMX_CAT(_bmx_app_desc_, NAME)
#define bmx_app_ref(NAME)    &_BMX_CAT(_bmx_app_desc_, NAME)

#define bmx_signals_enum(...) enum { __VA_ARGS__, BMX_SIGNAL_COUNT }
#define bmx_signals_init(...) \
    static const u16 _bmx_rom_signal_init[BMX_SIGNAL_COUNT] = { __VA_ARGS__ }; \
    static u16 _bmx_wram_signal_bus[BMX_SIGNAL_COUNT]

#define bmx_session(NAME, ...) \
    static const BmxAppDesc * const _bmx_sess_arr_##NAME[] = { __VA_ARGS__, NULL }
#define bmx_session_ref(NAME) _bmx_sess_arr_##NAME

#define bmx_entry_session(NAME) static const u8 _bmx_sys_entry = (NAME)

#ifndef BMX_MAX_SCANLINES
    #define BMX_MAX_SCANLINES 16
#endif

#define bmx_register_sessions(...) \
    static const BmxAppDesc * const * const _bmx_sys_sessions[] = { __VA_ARGS__ }; \
    static BmxActiveScanline _bmx_wram_scn_queue[BMX_MAX_SCANLINES > 0 ? BMX_MAX_SCANLINES : 1]; \
    static u8 _bmx_wram_scn_order[BMX_MAX_SCANLINES > 0 ? BMX_MAX_SCANLINES : 1]
