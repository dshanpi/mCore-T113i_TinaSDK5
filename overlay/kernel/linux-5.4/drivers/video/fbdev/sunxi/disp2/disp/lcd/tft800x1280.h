/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __TFT800X1280_PANEL_H__
#define __TFT800X1280_PANEL_H__

#include "panels.h"

extern struct __lcd_panel tft800x1280_panel;
extern s32 bsp_disp_get_panel_info(u32 screen_id,
				   struct disp_panel_para *info);

#endif
