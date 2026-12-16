/* drivers/video/sunxi/disp2/disp/lcd/d320fpc2403.h
 *
 * Copyright (c) 2025 Weidongshan <weidongshan@qq.com>
 *
 * d320fpc2403 panel driver
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
*/
#ifndef _D320FPC2403_H
#define _D320FPC2403_H

#include "panels.h"

extern struct __lcd_panel d320fpc2403_panel;

extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif /*End of file*/
