// SPDX-License-Identifier: GPL-2.0
/* T113i TEST PLUS V1.1 J9 -> HDMI_LT9611_V10 J2, four lanes on A.
 * No DCS panel and no backlight. PE17 (TOUCH_RST) is physical RST_N.
 * Bridge I2C programming is done after the adapter and video are up.
 */
#include "panels.h"

static void bridge_info(struct panel_extend_para *info)
{
	default_panel.func.cfg_panel_info(info);
}

static void bridge_reset(u32 sel)
{
	sunxi_lcd_pin_cfg(sel, 1);
	sunxi_lcd_gpio_set_value(sel, 0, 1);
	sunxi_lcd_delay_ms(20);
	sunxi_lcd_gpio_set_value(sel, 0, 0);
	sunxi_lcd_delay_ms(20);
	sunxi_lcd_gpio_set_value(sel, 0, 1);
}

static void bridge_clock(u32 sel)
{
	sunxi_lcd_dsi_clk_enable(sel);
}

static void bridge_off(u32 sel)
{
	sunxi_lcd_gpio_set_value(sel, 0, 0);
	sunxi_lcd_dsi_clk_disable(sel);
	sunxi_lcd_pin_cfg(sel, 0);
}

static s32 bridge_open(u32 sel)
{
	LCD_OPEN_FUNC(sel, bridge_reset, 100);
	LCD_OPEN_FUNC(sel, bridge_clock, 5);
	LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 50);
	return 0;
}

static s32 bridge_close(u32 sel)
{
	LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 5);
	LCD_CLOSE_FUNC(sel, bridge_off, 0);
	return 0;
}

struct __lcd_panel testplus_lt9611_panel = {
	.name = "testplus_lt9611",
	.func = {
		.cfg_panel_info = bridge_info,
		.cfg_open_flow = bridge_open,
		.cfg_close_flow = bridge_close,
	},
};
