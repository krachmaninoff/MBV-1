// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "plat.h"
#define APP_NAME "MBV-1"
#ifndef APP_VERSION
#define APP_VERSION "1.0.2"
#endif
#define APP_SPLASH
#define APP_SPLASH_RGB RGB(255,60,130)
#define APP_BLOCK 256u
#define APP_USB_ROUTE
#define APP_CANVAS_PX (240u*240u)
#define APP_HOST_EXPECT
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
#define APP_HOST_CMD
int app_host_cmd(const char *,const char *,const char *,const char *,const char *);
#endif
#define APP_OVERLOAD
void app_overload(void);
// Four directory records + two independent 3-sector generations per slot.
// Keep the panel calibration at object 28 and its original sector pair.
enum { OBJ_SONG, OBJ_B, OBJ_C, OBJ_D, OBJ_DATA, OBJ_PANEL=28, OBJ_START, OBJ_NOBJ };
#define APP_STORE_MAP {0xA0000u,0xA2000u,0xA4000u,0xA6000u, \
    0xA8000u,0xAA000u,0xAC000u,0xAE000u,0xB0000u,0xB2000u, \
    0xB4000u,0xB6000u,0xB8000u,0xBA000u,0xBC000u,0xBE000u, \
    0xC0000u,0xC2000u,0xC4000u,0xC6000u,0xC8000u,0xCA000u, \
    0xCC000u,0xCE000u,0xD0000u,0xD2000u,0xD4000u,0xD6000u,0xDC000u,0xD8000u}
void app_init(void);
void app_splash(void);
void app_render(int32_t *,uint32_t,uint32_t);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_panic(void);
void app_say(const char *,const char *);
int app_expect(const char *,int *);
