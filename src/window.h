/* window.h — WinMain, the window, the device, the input devices, and their end (names: leads) */
#pragma once
#include <stdint.h>

uint32_t win_main(uint32_t inst, uint32_t prev, uint32_t cmd, uint32_t show);      /* FUN_004662a0 (stdcall) */
uint32_t window_make(uint32_t inst, uint32_t show);      /* FUN_00464a40: -> al: made */
uint32_t window_proc(uint32_t wnd, uint32_t msg, uint32_t w, uint32_t l);          /* FUN_004653c0 (stdcall) */
uint32_t windows_note(void);                             /* FUN_00401130: where every window of the desktop is */
uint32_t windows_back(void);                             /* FUN_00401150: put them back there */
uint32_t window_noted(uint32_t wnd);                     /* FUN_00401000 (EnumWindows) */
uint32_t window_put_back(uint32_t wnd);                  /* FUN_004010c0 (EnumWindows) */
uint32_t device_make(void);                              /* FUN_00464c90: Direct3D, its device, the camera, the light; 0 = failed */
void camera_reset(void);                                 /* FUN_00464c30 */
uint32_t model_slot_init(uint32_t slot, uint32_t f200, uint32_t dev, uint32_t caps);   /* FUN_00404030 (thiscall; recet lead layer_init_one) */
uint32_t model_slots_init(uint32_t d3d, uint32_t dev);   /* FUN_00431280 */
uint32_t input_make(void);                               /* FUN_00464fd0 (recet lead dinput): keyboard, then up to 4 pads */
uint32_t pad_found(uint32_t what);                       /* FUN_00465220 (EnumDevices) */
uint32_t pad_axis_found(uint32_t what);                  /* FUN_004652c0 (EnumObjects; recet lead enum_obj_cb): its range */
uint32_t input_drop(void);                               /* FUN_00465190 */
uint32_t all_drop(void);                                 /* FUN_00465330 */
void setting_save(uint32_t section, uint32_t key, int32_t value, uint32_t file);   /* FUN_004643b0 */
void settings_save(void);                                /* FUN_00464730 */
void restart(void);                                      /* FUN_00465390: the menu's: back to the title */
