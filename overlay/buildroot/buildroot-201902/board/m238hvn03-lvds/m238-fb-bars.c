/* Render color bars on both pages of the M238HVN03.3 framebuffer. */
#define _FILE_OFFSET_BITS 64
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

enum { WIDTH = 1920, HEIGHT = 1080 };

static int byte_channel(const struct fb_bitfield *f)
{
    return f->length == 8 && f->offset <= 24 && !(f->offset % 8) && !f->msb_right;
}

static int write_row(int fd, off_t offset, const void *data, size_t length)
{
    const unsigned char *p = data;
    if (lseek(fd, offset, SEEK_SET) < 0)
        return -1;
    while (length > 0) {
        ssize_t n = write(fd, p, length);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (!n)
                errno = EIO;
            return -1;
        }
        p += n;
        length -= (size_t)n;
    }
    return 0;
}

static int draw_bars(int fd, int rgb_test)
{
    static const unsigned char eight[] = {7, 6, 3, 2, 5, 4, 1, 0};
    static const unsigned char primaries[] = {4, 2, 1};
    const unsigned char *rgb = rgb_test ? primaries : eight;
    unsigned int count = rgb_test ? sizeof(primaries) : sizeof(eight);
    uint32_t row[WIDTH], colors[8];
    struct fb_var_screeninfo v;
    struct fb_fix_screeninfo f;
    unsigned int x, y;

    if (ioctl(fd, FBIOGET_VSCREENINFO, &v) < 0 || ioctl(fd, FBIOGET_FSCREENINFO, &f) < 0) {
        perror("m238-fb-bars: framebuffer information");
        return 1;
    }
    if (v.xres != WIDTH || v.yres != HEIGHT || v.bits_per_pixel != 32 ||
        f.type != FB_TYPE_PACKED_PIXELS || f.visual != FB_VISUAL_TRUECOLOR ||
        v.nonstd || v.grayscale || !byte_channel(&v.red) || !byte_channel(&v.green) ||
        !byte_channel(&v.blue) || v.red.offset == v.green.offset ||
        v.green.offset == v.blue.offset || v.red.offset == v.blue.offset ||
        (v.transp.length && (!byte_channel(&v.transp) || v.transp.offset == v.red.offset ||
                             v.transp.offset == v.green.offset || v.transp.offset == v.blue.offset))) {
        fprintf(stderr, "m238-fb-bars: unsupported framebuffer %ux%u, %u bpp\n",
                v.xres, v.yres, v.bits_per_pixel);
        return 1;
    }
    if ((uint64_t)v.xoffset + WIDTH > v.xres_virtual ||
        (uint64_t)v.yoffset + HEIGHT > v.yres_virtual ||
        (uint64_t)v.xres_virtual * 4 > f.line_length ||
        (uint64_t)f.line_length * v.yres_virtual > f.smem_len) {
        fprintf(stderr, "m238-fb-bars: inconsistent framebuffer geometry\n");
        return 1;
    }

    for (x = 0; x < count; ++x) {
        colors[x] = (rgb[x] & 4 ? 255U << v.red.offset : 0) |
                    (rgb[x] & 2 ? 255U << v.green.offset : 0) |
                    (rgb[x] & 1 ? 255U << v.blue.offset : 0) |
                    (v.transp.length ? 255U << v.transp.offset : 0);
    }
    for (x = 0; x < WIDTH; ++x)
        row[x] = colors[x / (WIDTH / count)];

    for (y = 0; y < v.yres_virtual; ++y) {
        off_t offset = (off_t)y * f.line_length + (off_t)v.xoffset * 4;
        if (write_row(fd, offset, row, sizeof(row)) < 0) {
            perror("m238-fb-bars: write framebuffer");
            return 1;
        }
    }
    printf("m238-fb-bars: /dev/fb0 %ux%u, stride %u, virtual height %u\n",
           v.xres, v.yres, f.line_length, v.yres_virtual);
    return 0;
}

int main(int argc, char **argv)
{
    int rgb_test = argc == 2 && strcmp(argv[1], "--rgb") == 0;
    if (argc != 1 && !rgb_test) {
        fprintf(stderr, "Usage: m238-fb-bars [--rgb]\n");
        return 2;
    }
    int fd = open("/dev/fb0", O_RDWR);
    int status;
    if (fd < 0) {
        perror("m238-fb-bars: /dev/fb0");
        return 1;
    }
    status = draw_bars(fd, rgb_test);
    close(fd);
    return status;
}
