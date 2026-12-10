// SPDX-License-Identifier: GPL-2.0
/* AUO M238HVN03.3: dual-link RGB888 LVDS, no command initialization. */
#include "panels.h"

static void m238_panel_info(struct panel_extend_para *info)
{
	/* Reuse the BSP identity gamma and RGB color-map tables. */
	default_panel.func.cfg_panel_info(info);
}

static void m238_power_on(u32 sel)
{
	/* Optional LCD power regulator; the V0.3 carrier ties VDD to 5 V. */
	sunxi_lcd_power_enable(sel, 0);
	sunxi_lcd_pin_cfg(sel, 1);
}

static void m238_power_off(u32 sel)
{
	sunxi_lcd_pin_cfg(sel, 0);
	sunxi_lcd_power_disable(sel, 0);
}

static void m238_backlight_on(u32 sel)
{
	sunxi_lcd_pwm_enable(sel);
	sunxi_lcd_backlight_enable(sel);
}

static void m238_backlight_off(u32 sel)
{
	sunxi_lcd_backlight_disable(sel);
	sunxi_lcd_pwm_disable(sel);
}

static s32 m238_open(u32 sel)
{
	/* T2 <= 50 ms; T3 >= 500 ms (LVDS stable before backlight). */
	LCD_OPEN_FUNC(sel, m238_power_on, 10);
	LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 500);
	LCD_OPEN_FUNC(sel, m238_backlight_on, 0);
	return 0;
}

static s32 m238_close(u32 sel)
{
	/* T4 >= 100 ms; T5 as short as possible; T7 >= 1000 ms. */
	LCD_CLOSE_FUNC(sel, m238_backlight_off, 100);
	LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 0);
	LCD_CLOSE_FUNC(sel, m238_power_off, 1000);
	return 0;
}

struct __lcd_panel m238hvn03_panel = {
	.name = "m238hvn03",
	.func = {
		.cfg_panel_info = m238_panel_info,
		.cfg_open_flow = m238_open,
		.cfg_close_flow = m238_close,
	},
};
