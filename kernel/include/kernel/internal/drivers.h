#ifndef DRIVERS_H
#define DRIVERS_H

#include <snes.h>

typedef enum {
    DRIVER_OK = 0,
    DRIVER_ERROR = -1,
    DRIVER_NOT_FOUND = -2,
    DRIVER_BUSY = -3
} driver_status_t;

typedef driver_status_t (*driver_func_t)(void);
typedef driver_status_t (*driver_func_arg_t)(void* arg);

typedef struct {
    const char* name;
    driver_func_arg_t fn;
} driver_func_entry_t;

typedef struct {
    const char* name;
    driver_func_t on_init;
    driver_func_t on_tick;
    driver_func_t on_vblank;
    driver_func_t on_close;
    const driver_func_entry_t* methods;
    u8 method_count;
} driver_t;

void driver_register(const driver_t* driver);
void driver_init_all(void);
void driver_tick_all(void);
void driver_vblank_all(void);
void driver_close_all(void);

void driver_call(const char* driver_name, const char* method_name, void* arg);

#endif

