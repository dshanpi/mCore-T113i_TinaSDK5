/*
 * Allwinner SoCs display driver.
 *
 * VI101GP351 800x1280 four-lane MIPI-DSI panel.
 * The initialization data is taken from the final factory reference.
 *
 * SPDX-License-Identifier: GPL-2.0
 */

#include "tft800x1280.h"

static void LCD_power_on(u32 sel);
static void LCD_power_off(u32 sel);
static void LCD_bl_open(u32 sel);
static void LCD_bl_close(u32 sel);
static void LCD_panel_init(u32 sel);
static void LCD_panel_exit(u32 sel);

#define delayms sunxi_lcd_delay_ms

static void vi101_dcs_write(u32 sel, u8 cmd, u8 *params, u32 count)
{
	sunxi_lcd_dsi_dcs_write(sel, cmd, params, count);
}

/*
 * This BSP only supplies fixed DCS helpers through six parameters.  Keep the
 * factory call layout and bridge every required length to the generic writer.
 */
#define dsi_dcs_wr_npara(sel, cmd, count, ...) do { \
	u8 params[count] = { __VA_ARGS__ }; \
	vi101_dcs_write(sel, cmd, params, count); \
} while (0)
#define dsi_dcs_wr_0para(sel, cmd) \
	vi101_dcs_write(sel, cmd, NULL, 0)
#define dsi_dcs_wr_1para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 1, __VA_ARGS__)
#define dsi_dcs_wr_2para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 2, __VA_ARGS__)
#define dsi_dcs_wr_3para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 3, __VA_ARGS__)
#define dsi_dcs_wr_4para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 4, __VA_ARGS__)
#define dsi_dcs_wr_5para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 5, __VA_ARGS__)
#define dsi_dcs_wr_6para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 6, __VA_ARGS__)
#define dsi_dcs_wr_7para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 7, __VA_ARGS__)
#define dsi_dcs_wr_8para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 8, __VA_ARGS__)
#define dsi_dcs_wr_10para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 10, __VA_ARGS__)
#define dsi_dcs_wr_11para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 11, __VA_ARGS__)
#define dsi_dcs_wr_12para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 12, __VA_ARGS__)
#define dsi_dcs_wr_16para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 16, __VA_ARGS__)
#define dsi_dcs_wr_22para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 22, __VA_ARGS__)
#define dsi_dcs_wr_38para(sel, cmd, ...) \
	dsi_dcs_wr_npara(sel, cmd, 38, __VA_ARGS__)

static void tft8001280_init(__u32 sel, __u32 mode, __u32 lane,
			    __u32 format)
{
	dsi_dcs_wr_2para(sel, 0xE0, 0xAB, 0xBA);
	dsi_dcs_wr_2para(sel, 0xE1, 0xBA, 0xAB);
	dsi_dcs_wr_4para(sel, 0xB1, 0x10, 0x01, 0x47, 0xFF);
	dsi_dcs_wr_6para(sel, 0xB2, 0x0C, 0x14, 0x04, 0x50, 0x50, 0x14);
	dsi_dcs_wr_3para(sel, 0xB3, 0x56, 0x53, 0x00);
	dsi_dcs_wr_3para(sel, 0xB4, 0x33, 0x30, 0x04);
	dsi_dcs_wr_7para(sel, 0xB6, 0xB0, 0x00, 0x00, 0x10, 0x00, 0x10,
			   0x00);
	dsi_dcs_wr_5para(sel, 0xB8, 0x05, 0x12, 0x29, 0x49, 0x48);
	dsi_dcs_wr_38para(sel, 0xB9,
		0x7C, 0x65, 0x55, 0x49, 0x46, 0x36, 0x3B, 0x24,
		0x3D, 0x3C, 0x3D, 0x5C, 0x4C, 0x55, 0x47, 0x46,
		0x39, 0x26, 0x06, 0x7C, 0x65, 0x55, 0x49, 0x46,
		0x36, 0x3B, 0x24, 0x3D, 0x3C, 0x3D, 0x5C, 0x4C,
		0x55, 0x47, 0x46, 0x39, 0x26, 0x06);
	dsi_dcs_wr_16para(sel, 0xC0,
		0xFF, 0x87, 0x12, 0x34, 0x44, 0x44, 0x44, 0x44,
		0x98, 0x04, 0x98, 0x04, 0x0F, 0x00, 0x00, 0xC1);
	dsi_dcs_wr_10para(sel, 0xC1, 0x54, 0x94, 0x02, 0x85, 0x9F,
			    0x00, 0x7F, 0x00, 0x54, 0x00);
	dsi_dcs_wr_12para(sel, 0xC2, 0x17, 0x09, 0x08, 0x89, 0x08,
			    0x11, 0x22, 0x20, 0x44, 0xFF, 0x18, 0x00);
	dsi_dcs_wr_22para(sel, 0xC3,
		0x86, 0x46, 0x05, 0x05, 0x1C, 0x1C, 0x1D, 0x1D,
		0x02, 0x1F, 0x1F, 0x1E, 0x1E, 0x0F, 0x0F, 0x0D,
		0x0D, 0x13, 0x13, 0x11, 0x11, 0x00);
	dsi_dcs_wr_22para(sel, 0xC4,
		0x07, 0x07, 0x04, 0x04, 0x1C, 0x1C, 0x1D, 0x1D,
		0x02, 0x1F, 0x1F, 0x1E, 0x1E, 0x0E, 0x0E, 0x0C,
		0x0C, 0x12, 0x12, 0x10, 0x10, 0x00);
	dsi_dcs_wr_2para(sel, 0xC6, 0x2A, 0x2A);
	dsi_dcs_wr_6para(sel, 0xC8, 0x21, 0x00, 0x31, 0x42, 0x34, 0x16);
	dsi_dcs_wr_2para(sel, 0xCA, 0xCB, 0x43);
	dsi_dcs_wr_8para(sel, 0xCD, 0x0E, 0x4B, 0x4B, 0x20, 0x19, 0x6B,
			   0x06, 0xB3);
	dsi_dcs_wr_4para(sel, 0xD2, 0xE3, 0x2B, 0x38, 0x08);
	dsi_dcs_wr_11para(sel, 0xD4, 0x00, 0x01, 0x00, 0x0E, 0x04,
			    0x44, 0x08, 0x10, 0x00, 0x00, 0x00);
	dsi_dcs_wr_8para(sel, 0xE6, 0x80, 0x01, 0xFF, 0xFF, 0xFF, 0xFF,
			   0xFF, 0xFF);
	dsi_dcs_wr_5para(sel, 0xF0, 0x12, 0x03, 0x20, 0x00, 0xFF);
	dsi_dcs_wr_1para(sel, 0xF3, 0x00);

	dsi_dcs_wr_0para(sel, 0x11);
	delayms(150);
	dsi_dcs_wr_0para(sel, 0x29);
	delayms(20);
}

static void LCD_cfg_panel_info(struct panel_extend_para *info)
{
	u32 i = 0, j = 0;
	u32 items;
	u8 lcd_gamma_tbl[][2] = {
		{0, 0},     {15, 15},   {30, 30},   {45, 45},   {60, 60},
		{75, 75},   {90, 90},   {105, 105}, {120, 120}, {135, 135},
		{150, 150}, {165, 165}, {180, 180}, {195, 195}, {210, 210},
		{225, 225}, {240, 240}, {255, 255},
	};
	u32 lcd_cmap_tbl[2][3][4] = {
		{
			{LCD_CMAP_G0, LCD_CMAP_B1, LCD_CMAP_G2, LCD_CMAP_B3},
			{LCD_CMAP_B0, LCD_CMAP_R1, LCD_CMAP_B2, LCD_CMAP_R3},
			{LCD_CMAP_R0, LCD_CMAP_G1, LCD_CMAP_R2, LCD_CMAP_G3},
		},
		{
			{LCD_CMAP_B3, LCD_CMAP_G2, LCD_CMAP_B1, LCD_CMAP_G0},
			{LCD_CMAP_R3, LCD_CMAP_B2, LCD_CMAP_R1, LCD_CMAP_B0},
			{LCD_CMAP_G3, LCD_CMAP_R2, LCD_CMAP_G1, LCD_CMAP_R0},
		},
	};

	items = sizeof(lcd_gamma_tbl) / 2;
	for (i = 0; i < items - 1; i++) {
		u32 num = lcd_gamma_tbl[i + 1][0] - lcd_gamma_tbl[i][0];

		for (j = 0; j < num; j++) {
			u32 value;

			value = lcd_gamma_tbl[i][1] +
				((lcd_gamma_tbl[i + 1][1] -
				  lcd_gamma_tbl[i][1]) * j) / num;
			info->lcd_gamma_tbl[lcd_gamma_tbl[i][0] + j] =
				(value << 16) + (value << 8) + value;
		}
	}
	info->lcd_gamma_tbl[255] =
		(lcd_gamma_tbl[items - 1][1] << 16) +
		(lcd_gamma_tbl[items - 1][1] << 8) +
		lcd_gamma_tbl[items - 1][1];

	memcpy(info->lcd_cmap_tbl, lcd_cmap_tbl, sizeof(lcd_cmap_tbl));
}

static s32 LCD_open_flow(u32 sel)
{
	LCD_OPEN_FUNC(sel, LCD_power_on, 100);
	LCD_OPEN_FUNC(sel, LCD_panel_init, 500);
	LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 50);
	LCD_OPEN_FUNC(sel, LCD_bl_open, 0);
	return 0;
}

static s32 LCD_close_flow(u32 sel)
{
	LCD_CLOSE_FUNC(sel, LCD_bl_close, 0);
	LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 0);
	LCD_CLOSE_FUNC(sel, LCD_panel_exit, 10);
	LCD_CLOSE_FUNC(sel, LCD_power_off, 100);
	return 0;
}

static void LCD_power_on(u32 sel)
{
	sunxi_lcd_power_enable(sel, 0);
	sunxi_lcd_pin_cfg(sel, 1);
}

static void LCD_power_off(u32 sel)
{
	sunxi_lcd_pin_cfg(sel, 0);
	sunxi_lcd_power_disable(sel, 0);
	sunxi_lcd_dsi_clk_disable(sel);
}

static void LCD_bl_open(u32 sel)
{
	sunxi_lcd_backlight_enable(sel);
	sunxi_lcd_pwm_enable(sel);
}

static void LCD_bl_close(u32 sel)
{
	sunxi_lcd_backlight_disable(sel);
}

static void LCD_panel_init(u32 sel)
{
	struct disp_panel_para *panel_info =
		kmalloc(sizeof(struct disp_panel_para), GFP_KERNEL | __GFP_ZERO);

	bsp_disp_get_panel_info(sel, panel_info);
	sunxi_lcd_dsi_clk_enable(sel);
	tft8001280_init(sel, panel_info->lcd_dsi_if, panel_info->lcd_dsi_lane,
			panel_info->lcd_dsi_format);

	kfree(panel_info);
}

static void LCD_panel_exit(u32 sel)
{
	sunxi_lcd_dsi_dcs_write_0para(sel, DSI_DCS_SET_DISPLAY_OFF);
	delayms(50);
	sunxi_lcd_dsi_dcs_write_0para(sel, DSI_DCS_ENTER_SLEEP_MODE);
	delayms(20);
}

static s32 LCD_user_defined_func(u32 sel, u32 para1, u32 para2, u32 para3)
{
	return 0;
}

struct __lcd_panel tft800x1280_panel = {
	.name = "tft800x1280",
	.func = {
		.cfg_panel_info = LCD_cfg_panel_info,
		.cfg_open_flow = LCD_open_flow,
		.cfg_close_flow = LCD_close_flow,
		.lcd_user_defined_func = LCD_user_defined_func,
	},
};
