#ifdef APP
    const BmxAppDesc _BMX_CAT(_bmx_app_desc_, APP) = {
        {
            _bmx_fn_enter,
            _bmx_fn_exit,
            _bmx_fn_tick,
            _bmx_fn_prevblank,
            _bmx_fn_vblank
        },
        _bmx_ptr_triggers,
        _bmx_ptr_scanlines
    };

    #undef APP
#else
    const BmxSystemManifest _bmx_manifest = {
        _bmx_sys_sessions,
        _bmx_sys_entry,
        _bmx_wram_signal_bus,
        _bmx_rom_signal_init,
        BMX_SIGNAL_COUNT,
        (BMX_MAX_SCANLINES > 0) ? _bmx_wram_scn_queue : NULL,
        (BMX_MAX_SCANLINES > 0) ? _bmx_wram_scn_order : NULL,
        (u8)BMX_MAX_SCANLINES,
        _bmx_fn_start,
        _bmx_fn_close
    };
#endif
