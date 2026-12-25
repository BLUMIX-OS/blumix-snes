#ifndef SCHEDULER_C
#define SCHEDULER_C

#include <snes.h>
#include <kernel/types.h>

extern const BmxSystemManifest bmx_manifest;

u8 bmx_running = 1;

#define BMX_SCHEDULER_RUN() \
	do \
	{ \
		bmx_running = 1; \
		_bmx_signals_clear_all(); \
		_bmx_calls_clear(); \
		if (bmx_manifest.on_start != NULL && *bmx_manifest.on_start != NULL) \
		{ \
			(*bmx_manifest.on_start)(); \
		} \
		_bmx_next_session = *bmx_manifest.entry_session; \
		_bmx_session_apply_pending(); \
	frame_loop: \
		if (!bmx_running) \
			goto shutdown_seq; \
		WaitForVBlank(); \
		_bmx_triggers_run_session_moment(BMX_MOMENT_VBLANK); \
		_bmx_scanlines_reset_frame(); \
		if (_bmx_next_session != _bmx_current_session) \
		{ \
			_bmx_session_apply_pending(); \
		} \
		if (bmx_call_count > 0) \
		{ \
			_bmx_calls_flush(); \
		} \
		_bmx_triggers_run_session_moment(BMX_MOMENT_TICK); \
		_bmx_triggers_run_session_moment(BMX_MOMENT_PREVBLANK); \
		goto frame_loop; \
	shutdown_seq: \
		REG_NMITIMEN = 0x81; \
		_bmx_next_session = SESSION_NONE; \
		_bmx_session_apply_pending(); \
		if (bmx_manifest.on_close != NULL && *bmx_manifest.on_close != NULL) \
		{ \
			(*bmx_manifest.on_close)(); \
		} \
	} while (0)

#endif
