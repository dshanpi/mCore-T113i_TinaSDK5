// SPDX-License-Identifier: GPL-2.0-only
/*
 * 768x552 4-Color EPD Framebuffer Driver
 * /dev/fbX with RGB565 dithering. Refresh via sysfs or FBIO_EPD_REFRESH ioctl.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fb.h>
#include <linux/spi/spi.h>
#include <linux/gpio/consumer.h>
#include <linux/delay.h>
#include <linux/dma-mapping.h>
#include <linux/slab.h>
#include <linux/device.h>

#define DRV_NAME        "epd_color_fb"
#define EPD_WIDTH       768
#define EPD_HEIGHT      552
#define PANEL_BUF_SIZE  ((EPD_WIDTH * EPD_HEIGHT) / 4)
#define FB_BPP          16
#define FB_SIZE         (EPD_WIDTH * EPD_HEIGHT * (FB_BPP / 8))

#define COLOR_BLACK   0x0
#define COLOR_WHITE   0x1
#define COLOR_YELLOW  0x2
#define COLOR_RED     0x3

#define FBIO_EPD_REFRESH       _IO('F', 0xF0)
#define FBIO_EPD_REFRESH_FAST  _IO('F', 0xF1)  /* skip re-init */
#define FBIO_EPD_REFRESH_AREA  _IOW('F', 0xF2, struct epd_rect)  /* partial */

struct epd_rect { int x, y, w, h; };

static const u8 cmap1[16] = {1,1,2,3,0,1,0,1,1,1,1,1,1,1,1,1};
static const u8 cmap2[16] = {0,1,1,3,1,2,1,1,1,1,1,1,1,1,1,1};

static const u8 bayer_8x8[8][8] = {
	{ 0, 32,  8, 40,  2, 34, 10, 42},
	{48, 16, 56, 24, 50, 18, 58, 26},
	{12, 44,  4, 36, 14, 46,  6, 38},
	{60, 28, 52, 20, 62, 30, 54, 22},
	{ 3, 35, 11, 43,  1, 33,  9, 41},
	{51, 19, 59, 27, 49, 17, 57, 25},
	{15, 47,  7, 39, 13, 45,  5, 37},
	{63, 31, 55, 23, 61, 29, 53, 21},
};

struct epd_color_fb {
	struct spi_device   *spi;
	struct gpio_desc    *dc_gpio;
	struct gpio_desc    *busy_gpio;
	struct gpio_desc    *reset_gpio;
	struct fb_info      *info;
	u8                  *fb_vmem;
	dma_addr_t          fb_dma;
	u8                  *panel_buf;
	u32                 pseudo_palette[16];
	int                 initialized;  /* 1=panel already inited */
	struct epd_rect     dirty;        /* dirty region for partial refresh */
};

/* ---- SPI helpers ---- */
static int epd_spi_write_cmd(struct epd_color_fb *epd, u8 cmd)
{
	struct spi_transfer t = { .tx_buf = &cmd, .len = 1 };
	gpiod_set_value_cansleep(epd->dc_gpio, 0);
	return spi_sync_transfer(epd->spi, &t, 1);
}
static int epd_spi_write_data(struct epd_color_fb *epd, const u8 *d, size_t n)
{
	struct spi_transfer t = { .tx_buf = d, .len = n };
	gpiod_set_value_cansleep(epd->dc_gpio, 1);
	return spi_sync_transfer(epd->spi, &t, 1);
}
static int epd_spi_write_byte(struct epd_color_fb *epd, u8 v)
{
	return epd_spi_write_data(epd, &v, 1);
}

/* ---- BUSY / RESET ---- */
static int epd_wait_busy(struct epd_color_fb *epd)
{
	unsigned long timeout = jiffies + msecs_to_jiffies(300000);
	int val;
	do {
		val = gpiod_get_value_cansleep(epd->busy_gpio);
		if (val < 0) return val;
		if (val == 1) return 0;
		msleep(10);
	} while (time_before(jiffies, timeout));
	dev_err(&epd->spi->dev, "busy timeout\n");
	return -ETIMEDOUT;
}

static void epd_reset(struct epd_color_fb *epd)
{
	if (!epd->reset_gpio) { msleep(50); return; }
	gpiod_set_value_cansleep(epd->reset_gpio, 1); msleep(20);
	gpiod_set_value_cansleep(epd->reset_gpio, 0); msleep(100);
	gpiod_set_value_cansleep(epd->reset_gpio, 1); msleep(100);
	epd_wait_busy(epd);
}

/* ---- Panel init ---- */
static int epd_panel_init(struct epd_color_fb *epd)
{
	epd_reset(epd);
	epd_spi_write_cmd(epd, 0x00); epd_spi_write_byte(epd, 0x27); epd_spi_write_byte(epd, 0x29);
	epd_spi_write_cmd(epd, 0x01); epd_spi_write_byte(epd, 0x07); epd_spi_write_byte(epd, 0x00);
	epd_spi_write_cmd(epd, 0x03); epd_spi_write_byte(epd, 0x10); epd_spi_write_byte(epd, 0x54); epd_spi_write_byte(epd, 0x44);
	epd_spi_write_cmd(epd, 0x06); epd_spi_write_byte(epd, 0x25); epd_spi_write_byte(epd, 0x25); epd_spi_write_byte(epd, 0x3C); epd_spi_write_byte(epd, 0x17);
	epd_spi_write_cmd(epd, 0x30); epd_spi_write_byte(epd, 0x08); epd_wait_busy(epd);
	epd_spi_write_cmd(epd, 0x41); epd_spi_write_byte(epd, 0x00);
	epd_spi_write_cmd(epd, 0x50); epd_spi_write_byte(epd, 0x37);
	epd_spi_write_cmd(epd, 0x62); epd_spi_write_byte(epd, 0x02); epd_spi_write_byte(epd, 0x02);
	epd_spi_write_cmd(epd, 0x83);
	epd_spi_write_byte(epd, 0x00); epd_spi_write_byte(epd, 0x00);
	epd_spi_write_byte(epd, 0x02); epd_spi_write_byte(epd, 0xFF);
	epd_spi_write_byte(epd, 0x00); epd_spi_write_byte(epd, 0x30);
	epd_spi_write_byte(epd, 0x02); epd_spi_write_byte(epd, 0x57);
	epd_spi_write_byte(epd, 0x01); epd_wait_busy(epd);
	epd_spi_write_cmd(epd, 0xE7); epd_spi_write_byte(epd, 0x1C);
	epd_spi_write_cmd(epd, 0xE3); epd_spi_write_byte(epd, 0x22);
	epd_spi_write_cmd(epd, 0xE9); epd_spi_write_byte(epd, 0x01);
	epd_spi_write_cmd(epd, 0xE1); epd_spi_write_byte(epd, 0x02);
	return 0;
}

/* ---- RGB565 to 4-color dithering ---- */
static u8 rgb565_to_color(u16 c, int x, int y)
{
	int r = ((c >> 11) & 0x1F) << 3;
	int g = ((c >>  5) & 0x3F) << 2;
	int b = (c & 0x1F) << 3;
	int lum = (r * 77 + g * 150 + b * 29) >> 8;
	int thr = bayer_8x8[y & 7][x & 7] * 4;
	if (r > 128 && g < 64  && b < 64)  return COLOR_RED;
	if (r > 128 && g > 128 && b < 64)  return COLOR_YELLOW;
	if (r < 64  && g < 64  && b < 64)  return COLOR_BLACK;
	if (lum > thr + 32) return COLOR_WHITE;
	return COLOR_BLACK;
}

/* ---- Convert framebuffer to 2bpp panel data ---- */
static void epd_fb_to_panel(struct epd_color_fb *epd, const u8 *map, u8 *out)
{
	u16 *fb = (u16 *)epd->fb_vmem;
	int i = 0, x, y;
	for (y = 0; y < EPD_HEIGHT; y++) {
		for (x = 0; x < EPD_WIDTH; x += 4) {
			u8 c0 = rgb565_to_color(fb[y * EPD_WIDTH + x + 0], x + 0, y);
			u8 c1 = rgb565_to_color(fb[y * EPD_WIDTH + x + 1], x + 1, y);
			u8 c2 = rgb565_to_color(fb[y * EPD_WIDTH + x + 2], x + 2, y);
			u8 c3 = rgb565_to_color(fb[y * EPD_WIDTH + x + 3], x + 3, y);
			out[i++] = (map[c0] << 6) | (map[c1] << 4) | (map[c2] << 2) | map[c3];
		}
	}
}

/* ---- Full panel refresh (2-pass waveform) ---- */
static int epd_do_refresh(struct epd_color_fb *epd)
{
	int chunk, off;

	epd_panel_init(epd);

	/* Pass 1 */
	epd_spi_write_cmd(epd, 0xE0); epd_spi_write_byte(epd, 0x02);
	epd_spi_write_cmd(epd, 0xE6); epd_spi_write_byte(epd, 2);
	epd_wait_busy(epd);
	epd_fb_to_panel(epd, cmap1, epd->panel_buf);
	epd_spi_write_cmd(epd, 0x10);
	for (off = 0; off < PANEL_BUF_SIZE; off += chunk) {
		chunk = PANEL_BUF_SIZE - off;
		if (chunk > 4096) chunk = 4096;
		epd_spi_write_data(epd, epd->panel_buf + off, chunk);
	}
	epd_spi_write_cmd(epd, 0x17); epd_spi_write_byte(epd, 0xA5);
	epd_wait_busy(epd);

	/* Pass 2 */
	epd_spi_write_cmd(epd, 0xE0); epd_spi_write_byte(epd, 0x02);
	epd_spi_write_cmd(epd, 0xE6); epd_spi_write_byte(epd, 7);
	epd_wait_busy(epd);
	epd_fb_to_panel(epd, cmap2, epd->panel_buf);
	epd_spi_write_cmd(epd, 0x10);
	for (off = 0; off < PANEL_BUF_SIZE; off += chunk) {
		chunk = PANEL_BUF_SIZE - off;
		if (chunk > 4096) chunk = 4096;
		epd_spi_write_data(epd, epd->panel_buf + off, chunk);
	}
	epd_spi_write_cmd(epd, 0x17); epd_spi_write_byte(epd, 0xA5);
	epd_wait_busy(epd);

	/* Don't deep-sleep here - keep panel awake for subsequent fast refreshes */
	return 0;
}

/* ---- Sysfs refresh trigger ---- */
static ssize_t refresh_store(struct device *dev, struct device_attribute *attr,
			     const char *buf, size_t count)
{
	struct fb_info *info = dev_get_drvdata(dev);
	struct epd_color_fb *epd = info->par;
	dev_info(&epd->spi->dev, "refresh triggered\n");
	epd_do_refresh(epd);
	return count;
}
static DEVICE_ATTR_WO(refresh);

/* ---- fb_ops ---- */
static int epd_fb_open(struct fb_info *info, int user) { return 0; }
static int epd_fb_release(struct fb_info *info, int user) { return 0; }
static int epd_fb_blank(int blank, struct fb_info *info) { return 0; }
static int epd_fb_check_var(struct fb_var_screeninfo *var, struct fb_info *info) { return 0; }
static int epd_fb_set_par(struct fb_info *info) { return 0; }

static int epd_fb_mmap(struct fb_info *info, struct vm_area_struct *vma)
{
	struct epd_color_fb *epd = info->par;
	if (!epd->fb_dma) return -ENODEV;
	return dma_mmap_wc(info->device, vma, epd->fb_vmem, epd->fb_dma, vma->vm_end - vma->vm_start);
}

/* Partial/area refresh: only update a sub-rectangle */
static int epd_do_refresh_area(struct epd_color_fb *epd, int rx, int ry, int rw, int rh)
{
	int chunk, off, y;
	u16 *fb = (u16 *)epd->fb_vmem;

	/* Ensure panel is initialized */
	if (!epd->initialized) {
		epd_panel_init(epd);
		epd->initialized = 1;
	}

	/* Pass 1 */
	epd_spi_write_cmd(epd, 0xE0); epd_spi_write_byte(epd, 0x02);
	epd_spi_write_cmd(epd, 0xE6); epd_spi_write_byte(epd, 2);
	epd_wait_busy(epd);

	/* Only send the specified area */
	epd_spi_write_cmd(epd, 0x10);
	for (y = ry; y < ry + rh; y++) {
		int start_byte = (y * EPD_WIDTH + rx) / 4;
		int area_bytes = rw / 4;
		/* Build area panel data on the fly */
		for (off = 0; off < area_bytes; off += chunk) {
			chunk = area_bytes - off;
			if (chunk > 256) chunk = 256;
			/* Build row segment directly into panel_buf */
			{
				int i, bx = rx + off * 4;
				int idx = 0;
				for (i = 0; i < chunk && (bx + i * 4) < EPD_WIDTH; i++) {
					u8 c0 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 0], bx + i * 4 + 0, y);
					u8 c1 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 1], bx + i * 4 + 1, y);
					u8 c2 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 2], bx + i * 4 + 2, y);
					u8 c3 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 3], bx + i * 4 + 3, y);
					epd->panel_buf[idx++] = (cmap1[c0] << 6) | (cmap1[c1] << 4) | (cmap1[c2] << 2) | cmap1[c3];
				}
				epd_spi_write_data(epd, epd->panel_buf, idx);
			}
		}
	}
	epd_spi_write_cmd(epd, 0x17); epd_spi_write_byte(epd, 0xA5);
	epd_wait_busy(epd);

	/* Pass 2 */
	epd_spi_write_cmd(epd, 0xE0); epd_spi_write_byte(epd, 0x02);
	epd_spi_write_cmd(epd, 0xE6); epd_spi_write_byte(epd, 7);
	epd_wait_busy(epd);

	epd_spi_write_cmd(epd, 0x10);
	for (y = ry; y < ry + rh; y++) {
		int start_byte = (y * EPD_WIDTH + rx) / 4;
		int area_bytes = rw / 4;
		for (off = 0; off < area_bytes; off += chunk) {
			chunk = area_bytes - off;
			if (chunk > 256) chunk = 256;
			{
				int i, bx = rx + off * 4;
				int idx = 0;
				for (i = 0; i < chunk && (bx + i * 4) < EPD_WIDTH; i++) {
					u8 c0 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 0], bx + i * 4 + 0, y);
					u8 c1 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 1], bx + i * 4 + 1, y);
					u8 c2 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 2], bx + i * 4 + 2, y);
					u8 c3 = rgb565_to_color(fb[y * EPD_WIDTH + bx + i * 4 + 3], bx + i * 4 + 3, y);
					epd->panel_buf[idx++] = (cmap2[c0] << 6) | (cmap2[c1] << 4) | (cmap2[c2] << 2) | cmap2[c3];
				}
				epd_spi_write_data(epd, epd->panel_buf, idx);
			}
		}
	}
	epd_spi_write_cmd(epd, 0x17); epd_spi_write_byte(epd, 0xA5);
	epd_wait_busy(epd);

	return 0;
}

static int epd_fb_ioctl(struct fb_info *info, unsigned int cmd, unsigned long arg)
{
	struct epd_color_fb *epd = info->par;
	struct epd_rect rect;

	switch (cmd) {
	case FBIO_EPD_REFRESH:
		/* Full refresh: re-init panel */
		epd->initialized = 0;
		return epd_do_refresh(epd);
	case FBIO_EPD_REFRESH_FAST:
		/* Fast refresh: software init (no HW reset), then send data */
		if (!epd->initialized) {
			epd_panel_init(epd);
			epd->initialized = 1;
		} else {
			/* Wake panel with SW init only (skip HW reset) */
			epd_spi_write_cmd(epd, 0x00); epd_spi_write_byte(epd, 0x27); epd_spi_write_byte(epd, 0x29);
			epd_spi_write_cmd(epd, 0x01); epd_spi_write_byte(epd, 0x07); epd_spi_write_byte(epd, 0x00);
			epd_spi_write_cmd(epd, 0x03); epd_spi_write_byte(epd, 0x10); epd_spi_write_byte(epd, 0x54); epd_spi_write_byte(epd, 0x44);
			epd_spi_write_cmd(epd, 0x06); epd_spi_write_byte(epd, 0x25); epd_spi_write_byte(epd, 0x25); epd_spi_write_byte(epd, 0x3C); epd_spi_write_byte(epd, 0x17);
			epd_spi_write_cmd(epd, 0x30); epd_spi_write_byte(epd, 0x08); epd_wait_busy(epd);
			epd_spi_write_cmd(epd, 0x41); epd_spi_write_byte(epd, 0x00);
			epd_spi_write_cmd(epd, 0x50); epd_spi_write_byte(epd, 0x37);
			epd_spi_write_cmd(epd, 0x62); epd_spi_write_byte(epd, 0x02); epd_spi_write_byte(epd, 0x02);
			epd_spi_write_cmd(epd, 0x83);
			epd_spi_write_byte(epd, 0x00); epd_spi_write_byte(epd, 0x00);
			epd_spi_write_byte(epd, 0x02); epd_spi_write_byte(epd, 0xFF);
			epd_spi_write_byte(epd, 0x00); epd_spi_write_byte(epd, 0x30);
			epd_spi_write_byte(epd, 0x02); epd_spi_write_byte(epd, 0x57);
			epd_spi_write_byte(epd, 0x01); epd_wait_busy(epd);
			epd_spi_write_cmd(epd, 0xE7); epd_spi_write_byte(epd, 0x1C);
			epd_spi_write_cmd(epd, 0xE3); epd_spi_write_byte(epd, 0x22);
			epd_spi_write_cmd(epd, 0xE9); epd_spi_write_byte(epd, 0x01);
			epd_spi_write_cmd(epd, 0xE1); epd_spi_write_byte(epd, 0x02);
		}
		epd_spi_write_cmd(epd, 0xE0); epd_spi_write_byte(epd, 0x02);
		epd_spi_write_cmd(epd, 0xE6); epd_spi_write_byte(epd, 2);
		epd_wait_busy(epd);
		epd_fb_to_panel(epd, cmap1, epd->panel_buf);
		epd_spi_write_cmd(epd, 0x10);
		/* Chunked send */
		{
			int off, chunk;
			for (off = 0; off < PANEL_BUF_SIZE; off += chunk) {
				chunk = PANEL_BUF_SIZE - off;
				if (chunk > 4096) chunk = 4096;
				epd_spi_write_data(epd, epd->panel_buf + off, chunk);
			}
		}
		epd_spi_write_cmd(epd, 0x17); epd_spi_write_byte(epd, 0xA5);
		epd_wait_busy(epd);
		/* Pass 2 */
		epd_spi_write_cmd(epd, 0xE0); epd_spi_write_byte(epd, 0x02);
		epd_spi_write_cmd(epd, 0xE6); epd_spi_write_byte(epd, 7);
		epd_wait_busy(epd);
		epd_fb_to_panel(epd, cmap2, epd->panel_buf);
		epd_spi_write_cmd(epd, 0x10);
		{
			int off, chunk;
			for (off = 0; off < PANEL_BUF_SIZE; off += chunk) {
				chunk = PANEL_BUF_SIZE - off;
				if (chunk > 4096) chunk = 4096;
				epd_spi_write_data(epd, epd->panel_buf + off, chunk);
			}
		}
		epd_spi_write_cmd(epd, 0x17); epd_spi_write_byte(epd, 0xA5);
		epd_wait_busy(epd);
		return 0;
	case FBIO_EPD_REFRESH_AREA:
		if (copy_from_user(&rect, (void __user *)arg, sizeof(rect)))
			return -EFAULT;
		if (rect.x < 0) rect.x = 0;
		if (rect.y < 0) rect.y = 0;
		if (rect.x + rect.w > EPD_WIDTH)  rect.w = EPD_WIDTH - rect.x;
		if (rect.y + rect.h > EPD_HEIGHT) rect.h = EPD_HEIGHT - rect.y;
		if (rect.w <= 0 || rect.h <= 0) return -EINVAL;
		/* Align to 4 pixels for 2bpp packing */
		rect.x &= ~3;
		rect.w = (rect.w + 3) & ~3;
		return epd_do_refresh_area(epd, rect.x, rect.y, rect.w, rect.h);
	default:
		return -ENOTTY;
	}
}

static struct fb_ops epd_fb_ops = {
	.owner        = THIS_MODULE,
	.fb_open      = epd_fb_open,
	.fb_release   = epd_fb_release,
	.fb_check_var = epd_fb_check_var,
	.fb_set_par   = epd_fb_set_par,
	.fb_blank     = epd_fb_blank,
	.fb_mmap      = epd_fb_mmap,
	.fb_ioctl     = epd_fb_ioctl,
};

/* ---- SPI probe ---- */
static int epd_color_fb_probe(struct spi_device *spi)
{
	struct device *dev = &spi->dev;
	struct fb_info *info;
	struct epd_color_fb *epd;
	int ret;

	dev_info(dev, "epd_color_fb probe start\n");

	epd = devm_kzalloc(dev, sizeof(*epd), GFP_KERNEL);
	if (!epd) return -ENOMEM;
	epd->spi = spi;
	spi_set_drvdata(spi, epd);

	epd->dc_gpio = devm_gpiod_get(dev, "dc", GPIOD_OUT_HIGH);
	if (IS_ERR(epd->dc_gpio)) { dev_err(dev, "dc-gpios err\n"); return PTR_ERR(epd->dc_gpio); }

	epd->busy_gpio = devm_gpiod_get(dev, "busy", GPIOD_IN);
	if (IS_ERR(epd->busy_gpio)) { dev_err(dev, "busy-gpios err\n"); return PTR_ERR(epd->busy_gpio); }

	epd->reset_gpio = devm_gpiod_get_optional(dev, "reset", GPIOD_OUT_HIGH);

	spi->mode = SPI_MODE_0; spi->bits_per_word = 8;
	if (!spi->max_speed_hz) spi->max_speed_hz = 10000000;
	ret = spi_setup(spi);
	if (ret) { dev_err(dev, "spi_setup err %d\n", ret); return ret; }

	ret = dma_set_coherent_mask(dev, DMA_BIT_MASK(32));
	if (ret == 0) {
		epd->fb_vmem = dmam_alloc_coherent(dev, FB_SIZE, &epd->fb_dma, GFP_KERNEL);
	} else {
		epd->fb_vmem = devm_kzalloc(dev, FB_SIZE, GFP_KERNEL);
		epd->fb_dma = 0;
	}
	if (!epd->fb_vmem) return -ENOMEM;
	memset(epd->fb_vmem, 0xFF, FB_SIZE);

	epd->panel_buf = devm_kzalloc(dev, PANEL_BUF_SIZE, GFP_KERNEL);
	if (!epd->panel_buf) return -ENOMEM;

	info = framebuffer_alloc(0, dev);
	if (!info) return -ENOMEM;
	epd->info = info;
	info->par = epd;
	info->fbops = &epd_fb_ops;
	info->screen_base = (char __iomem *)epd->fb_vmem;
	info->screen_size = FB_SIZE;
	info->fix.smem_start = epd->fb_dma;
	info->fix.smem_len = FB_SIZE;
	info->fix.type = FB_TYPE_PACKED_PIXELS;
	info->fix.visual = FB_VISUAL_TRUECOLOR;
	info->fix.line_length = EPD_WIDTH * (FB_BPP / 8);
	info->fix.accel = FB_ACCEL_NONE;
	strscpy(info->fix.id, "epd_color", sizeof(info->fix.id));
	info->var.xres = EPD_WIDTH;
	info->var.yres = EPD_HEIGHT;
	info->var.xres_virtual = EPD_WIDTH;
	info->var.yres_virtual = EPD_HEIGHT;
	info->var.bits_per_pixel = FB_BPP;
	info->var.red.offset = 11; info->var.red.length = 5;
	info->var.green.offset = 5;  info->var.green.length = 6;
	info->var.blue.offset = 0;  info->var.blue.length = 5;
	info->pseudo_palette = epd->pseudo_palette;
	info->flags = FBINFO_DEFAULT | FBINFO_VIRTFB;

	ret = register_framebuffer(info);
	if (ret) { framebuffer_release(info); return ret; }

	device_create_file(info->dev, &dev_attr_refresh);

	ret = epd_panel_init(epd);
	if (ret) {
		device_remove_file(info->dev, &dev_attr_refresh);
		unregister_framebuffer(info);
		framebuffer_release(info);
		return ret;
	}
	epd->initialized = 1;
	epd->dirty.x = 0; epd->dirty.y = 0;
	epd->dirty.w = EPD_WIDTH; epd->dirty.h = EPD_HEIGHT;

	dev_info(dev, "epd_color_fb: /dev/fb%d 768x552 4-color ready\n", info->node);
	return 0;
}

static int epd_color_fb_remove(struct spi_device *spi)
{
	struct epd_color_fb *epd = spi_get_drvdata(spi);
	device_remove_file(epd->info->dev, &dev_attr_refresh);
	unregister_framebuffer(epd->info);
	framebuffer_release(epd->info);
	return 0;
}

static const struct of_device_id epd_color_fb_of_match[] = {
	{ .compatible = "epd,color-768x552" }, { }
};
MODULE_DEVICE_TABLE(of, epd_color_fb_of_match);

static struct spi_driver epd_color_fb_spi_driver = {
	.driver = { .name = DRV_NAME, .of_match_table = epd_color_fb_of_match },
	.probe  = epd_color_fb_probe,
	.remove = epd_color_fb_remove,
};
module_spi_driver(epd_color_fb_spi_driver);

MODULE_DESCRIPTION("768x552 4-Color EPD Framebuffer Driver");
MODULE_LICENSE("GPL");
