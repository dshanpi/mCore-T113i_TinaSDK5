/* SPDX-License-Identifier: GPL-2.0-only
 * Native framebuffer / real evdev diagnostic for the D320FPC2403 test image.
 * No input is injected. This program does not measure hardware refresh rate.
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#define WIDTH 1024
#define HEIGHT 768
#define SLOTS 32
#define BITS_PER_LONG (8U * sizeof(unsigned long))
#define NBITS(n) (((n) + BITS_PER_LONG - 1) / BITS_PER_LONG)
#define BLACK 0x101820U
#define WHITE 0xffffffU
#define GREEN 0x40e070U
#define CYAN 0x40d8ffU
#define GRAY 0x34424fU

struct framebuffer {
    int fd;
    unsigned char *map;
    size_t length;
    struct fb_var_screeninfo v;
    struct fb_fix_screeninfo f;
};
struct contact { int id, x, y, have_x, have_y; };
struct touch {
    int fd, mt, protocol_b, slot_min, slot_count, slot, button;
    int have_button, have_tracking;
    struct input_absinfo ax, ay;
    struct contact contacts[SLOTS], pending_a, first_a;
    int a_found;
    char path[64], name[128];
};
struct ui {
    int down, id, x, y, raw_x, raw_y, pattern, hit[5];
    unsigned long clicks;
    long long last_log;
};
static volatile sig_atomic_t stopping;
static const int targets[5][2] = {{60,260},{963,260},{60,635},{963,635},{512,448}};
static const unsigned char font[128][5] = {
    ['0']={0x3e,0x51,0x49,0x45,0x3e}, ['1']={0,0x42,0x7f,0x40,0},
    ['2']={0x42,0x61,0x51,0x49,0x46}, ['3']={0x21,0x41,0x45,0x4b,0x31},
    ['4']={0x18,0x14,0x12,0x7f,0x10}, ['5']={0x27,0x45,0x45,0x45,0x39},
    ['6']={0x3c,0x4a,0x49,0x49,0x30}, ['7']={1,0x71,9,5,3},
    ['8']={0x36,0x49,0x49,0x49,0x36}, ['9']={6,0x49,0x49,0x29,0x1e},
    ['A']={0x7e,0x11,0x11,0x11,0x7e}, ['B']={0x7f,0x49,0x49,0x49,0x36},
    ['C']={0x3e,0x41,0x41,0x41,0x22}, ['D']={0x7f,0x41,0x41,0x22,0x1c},
    ['E']={0x7f,0x49,0x49,0x49,0x41}, ['F']={0x7f,9,9,9,1},
    ['G']={0x3e,0x41,0x49,0x49,0x7a}, ['H']={0x7f,8,8,8,0x7f},
    ['I']={0,0x41,0x7f,0x41,0}, ['J']={0x20,0x40,0x41,0x3f,1},
    ['K']={0x7f,8,0x14,0x22,0x41}, ['L']={0x7f,0x40,0x40,0x40,0x40},
    ['M']={0x7f,2,0x0c,2,0x7f}, ['N']={0x7f,4,8,0x10,0x7f},
    ['O']={0x3e,0x41,0x41,0x41,0x3e}, ['P']={0x7f,9,9,9,6},
    ['Q']={0x3e,0x41,0x51,0x21,0x5e}, ['R']={0x7f,9,0x19,0x29,0x46},
    ['S']={0x46,0x49,0x49,0x49,0x31}, ['T']={1,1,0x7f,1,1},
    ['U']={0x3f,0x40,0x40,0x40,0x3f}, ['V']={0x1f,0x20,0x40,0x20,0x1f},
    ['W']={0x3f,0x40,0x38,0x40,0x3f}, ['X']={0x63,0x14,8,0x14,0x63},
    ['Y']={7,8,0x70,8,7}, ['Z']={0x61,0x51,0x49,0x45,0x43},
    ['-']={8,8,8,8,8}, ['_']={0x40,0x40,0x40,0x40,0x40},
    [':']={0,0x36,0x36,0,0}, ['.']={0,0x60,0x60,0,0},
    ['/']={0x20,0x10,8,4,2}, ['=']={0x14,0x14,0x14,0x14,0x14},
    ['(']={0,0x1c,0x22,0x41,0}, [')']={0,0x41,0x22,0x1c,0},
    ['+']={8,8,0x3e,8,8}, ['?']={2,1,0x51,9,6},
};

static long long milliseconds(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) return 0;
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
static void stop_signal(int sig) { (void)sig; stopping = 1; }
static int bit(const unsigned long *bits, unsigned int n)
{ return !!(bits[n / BITS_PER_LONG] & (1UL << (n % BITS_PER_LONG))); }
static int channel_valid(struct fb_bitfield c)
{ return c.length == 8 && c.offset <= 24 && !(c.offset % 8) && !c.msb_right; }
static uint32_t native_color(const struct framebuffer *fb, uint32_t rgb)
{
    uint32_t c = ((rgb >> 16) & 255) << fb->v.red.offset;
    c |= ((rgb >> 8) & 255) << fb->v.green.offset;
    c |= (rgb & 255) << fb->v.blue.offset;
    if (fb->v.transp.length) c |= 255U << fb->v.transp.offset;
    return c;
}
static void rectangle(struct framebuffer *fb, int x, int y, int w, int h, uint32_t rgb)
{
    int xx, yy, x1 = x + w, y1 = y + h;
    uint32_t c = native_color(fb, rgb);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > WIDTH) x1 = WIDTH;
    if (y1 > HEIGHT) y1 = HEIGHT;
    for (yy = y; yy < y1; yy++) {
        uint32_t *row = (uint32_t *)(fb->map +
            ((size_t)yy + fb->v.yoffset) * fb->f.line_length + fb->v.xoffset * 4U);
        for (xx = x; xx < x1; xx++) row[xx] = c;
    }
}
static void text(struct framebuffer *fb, int x, int y, int scale, uint32_t rgb, const char *s)
{
    for (; *s && x + 5 * scale <= WIDTH; s++, x += 6 * scale) {
        unsigned int c = (unsigned char)*s;
        int col, row;
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (c >= 128) c = '?';
        for (col = 0; col < 5; col++) for (row = 0; row < 7; row++)
            if (font[c][col] & (1U << row))
                rectangle(fb, x + col * scale, y + row * scale, scale, scale, rgb);
    }
}
static void line(struct framebuffer *fb, int x, int y, int tx, int ty, uint32_t rgb)
{
    int dx = abs(tx - x), sx = x < tx ? 1 : -1;
    int dy = -abs(ty - y), sy = y < ty ? 1 : -1, err = dx + dy;
    for (;;) {
        int e2;
        if (y >= 232 && y < 678) rectangle(fb, x - 2, y - 2, 5, 5, rgb);
        if (x == tx && y == ty) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
    }
}
static void target(struct framebuffer *fb, int i, int hit)
{
    int x = targets[i][0], y = targets[i][1];
    uint32_t c = hit ? GREEN : WHITE;
    rectangle(fb, x - 21, y - 21, 42, 42, c);
    rectangle(fb, x - 18, y - 18, 36, 36, BLACK);
    rectangle(fb, x - 14, y - 1, 29, 3, c);
    rectangle(fb, x - 1, y - 14, 3, 29, c);
}
static void status(struct framebuffer *fb, const struct touch *t, const struct ui *u)
{
    char s[180];
    rectangle(fb, 0, 46, WIDTH, 56, BLACK);
    if (t->fd < 0) {
        text(fb, 20, 50, 2, 0xffcc44, "TOUCH: WAITING FOR INPUT DEVICE - RETRY EVERY 2 SECONDS");
    } else {
        snprintf(s, sizeof(s), "TOUCH: %.42s  %s", t->name,
                 t->mt ? (t->protocol_b ? "MT-B" : "MT-A") : "SINGLE");
        text(fb, 20, 50, 2, GREEN, s);
    }
    snprintf(s, sizeof(s), "X=%d Y=%d RAW=%d,%d  CONTACTS=%lu  %s",
             u->x, u->y, u->raw_x, u->raw_y, u->clicks, u->down ? "DOWN" : "UP");
    text(fb, 20, 78, 2, WHITE, s);
}
static void scene(struct framebuffer *fb, const struct touch *t, const struct ui *u)
{
    static const uint32_t colors[8] = {WHITE,0xffff00,0x00ffff,0x00ff00,0xff00ff,0xff0000,0x0000ff,0};
    int x, y, i;
    char s[120];
    rectangle(fb, 0, 0, WIDTH, HEIGHT, BLACK);
    text(fb, 20, 16, 3, WHITE, "D320FPC2403 1024X768 DISPLAY + TOUCH TEST");
    if (!u->pattern) {
        for (i = 0; i < 8; i++) rectangle(fb, i * 128, 112, 128, 88, colors[i]);
    } else {
        for (y = 112; y < 200; y += 22) for (x = 0; x < WIDTH; x += 32)
            rectangle(fb, x, y, 32, 22, ((x / 32 + (y - 112) / 22) & 1) ? WHITE : 0);
    }
    text(fb, 20, 210, 2, WHITE, "TAP ALL FIVE TARGETS. DRAG TO DRAW. GREEN = TARGET HIT.");
    for (x = 0; x < WIDTH; x += 64) rectangle(fb, x, 230, 1, 450, GRAY);
    for (y = 232; y < 680; y += 64) rectangle(fb, 0, y, WIDTH, 1, GRAY);
    for (i = 0; i < 5; i++) target(fb, i, u->hit[i]);
    rectangle(fb, 24, 696, 360, 48, 0x24495b);
    rectangle(fb, 408, 696, 592, 48, 0x24495b);
    text(fb, 70, 711, 3, WHITE, "CLEAR / RESET");
    text(fb, 455, 711, 3, WHITE, "SWITCH BARS / CHECKER");
    snprintf(s, sizeof(s), "EVDEV RANGE X:%d..%d Y:%d..%d - NO INPUT IS SIMULATED",
             t->ax.minimum, t->ax.maximum, t->ay.minimum, t->ay.maximum);
    text(fb, 20, 752, 1, WHITE, s);
    status(fb, t, u);
}
static int framebuffer_open(struct framebuffer *fb)
{
    uint64_t end;
    memset(fb, 0, sizeof(*fb));
    fb->fd = open("/dev/fb0", O_RDWR | O_CLOEXEC);
    if (fb->fd < 0) { perror("open /dev/fb0"); return -1; }
    if (ioctl(fb->fd, FBIOGET_VSCREENINFO, &fb->v) || ioctl(fb->fd, FBIOGET_FSCREENINFO, &fb->f)) {
        perror("framebuffer information"); goto fail;
    }
    if (fb->v.xres != WIDTH || fb->v.yres != HEIGHT || fb->v.bits_per_pixel != 32 ||
        fb->f.type != FB_TYPE_PACKED_PIXELS || fb->f.visual != FB_VISUAL_TRUECOLOR ||
        fb->v.nonstd || fb->v.grayscale || !channel_valid(fb->v.red) ||
        !channel_valid(fb->v.green) || !channel_valid(fb->v.blue) ||
        fb->v.red.offset == fb->v.green.offset || fb->v.red.offset == fb->v.blue.offset ||
        fb->v.green.offset == fb->v.blue.offset ||
        (fb->v.transp.length && (!channel_valid(fb->v.transp) ||
         fb->v.transp.offset == fb->v.red.offset || fb->v.transp.offset == fb->v.green.offset ||
         fb->v.transp.offset == fb->v.blue.offset))) {
        fprintf(stderr, "Unsupported framebuffer: %ux%u %u bpp; expected 1024x768 RGB32\n",
                fb->v.xres, fb->v.yres, fb->v.bits_per_pixel); goto fail;
    }
    end = ((uint64_t)fb->v.yoffset + HEIGHT) * fb->f.line_length;
    if ((uint64_t)fb->v.xoffset + WIDTH > fb->v.xres_virtual ||
        (uint64_t)fb->v.yoffset + HEIGHT > fb->v.yres_virtual ||
        ((uint64_t)fb->v.xoffset + WIDTH) * 4 > fb->f.line_length ||
        fb->f.line_length % 4 || end > fb->f.smem_len || !fb->f.smem_len) {
        fprintf(stderr, "Invalid framebuffer offsets, stride or allocation\n"); goto fail;
    }
    fb->length = fb->f.smem_len;
    fb->map = mmap(NULL, fb->length, PROT_READ | PROT_WRITE, MAP_SHARED, fb->fd, 0);
    if (fb->map == MAP_FAILED) { perror("mmap /dev/fb0"); fb->map = NULL; goto fail; }
    printf("DISPLAY_READY %ux%u stride=%u offset=%u,%u RGB=%u,%u,%u\n",
           fb->v.xres, fb->v.yres, fb->f.line_length, fb->v.xoffset, fb->v.yoffset,
           fb->v.red.offset, fb->v.green.offset, fb->v.blue.offset);
    return 0;
fail:
    close(fb->fd); fb->fd = -1; return -1;
}
static void contact_clear(struct contact *c)
{ memset(c, 0, sizeof(*c)); c->id = -1; }
static void touch_close(struct touch *t)
{
    int i;
    if (t->fd >= 0) close(t->fd);
    memset(t, 0, sizeof(*t)); t->fd = -1;
    for (i = 0; i < SLOTS; i++) contact_clear(&t->contacts[i]);
    contact_clear(&t->pending_a); contact_clear(&t->first_a);
}
static void read_slots(struct touch *t, unsigned int code)
{
    int32_t values[SLOTS + 1] = {0};
    int i;
    values[0] = (int32_t)code;
    if (ioctl(t->fd, EVIOCGMTSLOTS((t->slot_count + 1) * sizeof(values[0])), values) < 0) {
        fprintf(stderr, "Could not read current MT slots for axis %u: %s\n", code, strerror(errno));
        return;
    }
    for (i = 0; i < t->slot_count; i++) {
        struct contact *c = &t->contacts[i];
        if (code == ABS_MT_POSITION_X) { c->x = values[i + 1]; c->have_x = 1; }
        else if (code == ABS_MT_POSITION_Y) { c->y = values[i + 1]; c->have_y = 1; }
        else if (code == ABS_MT_TRACKING_ID) c->id = values[i + 1];
    }
}
static int touch_open(struct touch *t)
{
    int n;
    for (n = 0; n < 64; n++) {
        unsigned long ab[NBITS(ABS_CNT)] = {0}, kb[NBITS(KEY_CNT)] = {0};
        unsigned long prop[NBITS(INPUT_PROP_CNT)] = {0};
        struct input_absinfo slot = {0};
        int fd, mt, direct, have_btn;
        char path[64], name[128] = {0};
        snprintf(path, sizeof(path), "/dev/input/event%d", n);
        fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        if (ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(ab)), ab) < 0) { close(fd); continue; }
        (void)ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(kb)), kb);
        (void)ioctl(fd, EVIOCGPROP(sizeof(prop)), prop);
        mt = bit(ab, ABS_MT_POSITION_X) && bit(ab, ABS_MT_POSITION_Y);
        have_btn = bit(kb, BTN_TOUCH); direct = bit(prop, INPUT_PROP_DIRECT);
        if ((!mt && !(bit(ab, ABS_X) && bit(ab, ABS_Y) && have_btn)) ||
            (!direct && !have_btn)) { close(fd); continue; }
        if (ioctl(fd, EVIOCGABS(mt ? ABS_MT_POSITION_X : ABS_X), &t->ax) ||
            ioctl(fd, EVIOCGABS(mt ? ABS_MT_POSITION_Y : ABS_Y), &t->ay) ||
            t->ax.maximum <= t->ax.minimum || t->ay.maximum <= t->ay.minimum) {
            close(fd); continue;
        }
        t->protocol_b = mt && bit(ab, ABS_MT_SLOT);
        if (t->protocol_b && (!bit(ab, ABS_MT_TRACKING_ID) ||
            ioctl(fd, EVIOCGABS(ABS_MT_SLOT), &slot) ||
            slot.minimum != 0 || slot.maximum < slot.minimum ||
            (int64_t)slot.maximum - slot.minimum + 1 > SLOTS)) { close(fd); continue; }
        if (ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) < 0)
            snprintf(name, sizeof(name), "UNNAMED TOUCH");
        t->fd = fd; t->mt = mt; t->have_button = have_btn;
        t->have_tracking = bit(ab, ABS_MT_TRACKING_ID);
        t->slot_min = t->protocol_b ? slot.minimum : 0;
        t->slot_count = t->protocol_b ? slot.maximum - slot.minimum + 1 : 1;
        t->slot = t->protocol_b ? slot.value - t->slot_min : 0;
        if (t->slot < 0 || t->slot >= t->slot_count) t->slot = 0;
        snprintf(t->name, sizeof(t->name), "%s", name);
        snprintf(t->path, sizeof(t->path), "%s", path);
        if (!mt) {
            t->contacts[0].x = t->ax.value; t->contacts[0].y = t->ay.value;
            t->contacts[0].have_x = t->contacts[0].have_y = 1;
        } else if (t->protocol_b) {
            /* Slots retain unchanged axes, including across contact lifetimes. */
            read_slots(t, ABS_MT_POSITION_X);
            read_slots(t, ABS_MT_POSITION_Y);
            read_slots(t, ABS_MT_TRACKING_ID);
        }
        printf("TOUCH_READY %s name=%s protocol=%s x=%d..%d y=%d..%d\n", path, name,
               mt ? (t->protocol_b ? "MT-B" : "MT-A") : "single",
               t->ax.minimum, t->ax.maximum, t->ay.minimum, t->ay.maximum);
        return 1;
    }
    return 0;
}
static int coordinate(int value, const struct input_absinfo *a, int size)
{
    int64_t v = value;
    if (v < a->minimum) v = a->minimum;
    if (v > a->maximum) v = a->maximum;
    return (int)((v - a->minimum) * (size - 1) / ((int64_t)a->maximum - a->minimum));
}
static void report(struct framebuffer *fb, struct touch *t, struct ui *u, const struct contact *c)
{
    int down = c && c->id >= 0 && c->have_x && c->have_y;
    int changed = 0, i;
    long long now = milliseconds();
    if (u->down && (!down || u->id != c->id)) {
        printf("TOUCH_UP id=%d x=%d y=%d\n", u->id, u->x, u->y);
        u->down = 0; changed = 1;
    }
    if (down) {
        int x = coordinate(c->x, &t->ax, WIDTH), y = coordinate(c->y, &t->ay, HEIGHT);
        int starting = !u->down;
        if (starting) {
            u->clicks++; u->id = c->id;
            printf("TOUCH_DOWN id=%d raw=%d,%d screen=%d,%d count=%lu\n",
                   c->id, c->x, c->y, x, y, u->clicks);
            u->last_log = now;
            if (y >= 696 && y < 744 && x >= 24 && x < 1000) {
                if (x < 384) { memset(u->hit, 0, sizeof(u->hit)); u->clicks = 0; }
                else if (x >= 408) u->pattern = !u->pattern;
                scene(fb, t, u);
            }
        } else if (now - u->last_log >= 1000) {
            printf("TOUCH_MOVE id=%d raw=%d,%d screen=%d,%d\n", c->id, c->x, c->y, x, y);
            u->last_log = now;
        }
        if (starting || x != u->x || y != u->y) {
            line(fb, starting ? x : u->x, starting ? y : u->y, x, y, CYAN);
            changed = 1;
        }
        for (i = 0; i < 5; i++) if (!u->hit[i] &&
            abs(x - targets[i][0]) <= 30 && abs(y - targets[i][1]) <= 30) {
            u->hit[i] = 1; target(fb, i, 1);
            printf("TARGET_HIT %d screen=%d,%d\n", i + 1, x, y);
        }
        u->down = 1; u->x = x; u->y = y; u->raw_x = c->x; u->raw_y = c->y;
    }
    if (changed) status(fb, t, u);
}
static void finish_a(struct touch *t)
{
    if (!t->have_tracking && t->pending_a.have_x && t->pending_a.have_y) t->pending_a.id = 0;
    if (!t->a_found && t->pending_a.have_x && t->pending_a.have_y && t->pending_a.id >= 0) {
        t->first_a = t->pending_a; t->a_found = 1;
    }
    contact_clear(&t->pending_a);
}
static int event(struct framebuffer *fb, struct touch *t, struct ui *u, const struct input_event *e)
{
    struct contact *c;
    if (e->type == EV_SYN && e->code == SYN_DROPPED) {
        printf("TOUCH_RESYNC SYN_DROPPED: reopen input device\n"); return -1;
    }
    if (e->type == EV_KEY && e->code == BTN_TOUCH) {
        t->button = !!e->value;
        if (!t->mt) t->contacts[0].id = t->button ? 0 : -1;
    }
    if (e->type == EV_ABS) {
        if (t->protocol_b && e->code == ABS_MT_SLOT) {
            int64_t slot = (int64_t)e->value - t->slot_min;
            t->slot = slot >= 0 && slot < t->slot_count ? (int)slot : -1;
            return 0;
        }
        if (t->mt && !t->protocol_b) c = &t->pending_a;
        else {
            if (t->slot < 0 || t->slot >= t->slot_count) return 0;
            c = &t->contacts[t->slot];
        }
        if (e->code == ABS_MT_TRACKING_ID && t->mt) {
            /* Type B omits unchanged axes, even for a newly assigned ID. */
            if (!t->protocol_b && e->value < 0) contact_clear(c);
            else c->id = e->value;
        } else if (e->code == (t->mt ? ABS_MT_POSITION_X : ABS_X)) {
            c->x = e->value; c->have_x = 1;
        } else if (e->code == (t->mt ? ABS_MT_POSITION_Y : ABS_Y)) {
            c->y = e->value; c->have_y = 1;
        }
    }
    if (e->type == EV_SYN && e->code == SYN_MT_REPORT && t->mt && !t->protocol_b) finish_a(t);
    if (e->type == EV_SYN && e->code == SYN_REPORT) {
        if (t->mt && !t->protocol_b) {
            finish_a(t);
            report(fb, t, u, t->a_found && (!t->have_button || t->button) ? &t->first_a : NULL);
            t->a_found = 0; contact_clear(&t->first_a);
        } else {
            int i;
            c = NULL;
            for (i = 0; i < t->slot_count; i++)
                if (t->contacts[i].id >= 0 && t->contacts[i].have_x && t->contacts[i].have_y) {
                    c = &t->contacts[i]; break;
                }
            report(fb, t, u, c);
        }
    }
    return 0;
}
int main(int argc, char **argv)
{
    struct framebuffer fb;
    struct touch t;
    struct ui u;
    struct sigaction sa;
    long long retry_at = 0;
    if (argc == 2 && !strcmp(argv[1], "--help")) {
        puts("d320-fb-test: native 1024x768 RGB32 /dev/fb0 display and touch test\n"
             "Automatically opens an evdev touchscreen. Tap targets and drag.\n"
             "Bottom buttons clear trails/targets or switch bars/checker.\n"
             "Only real input events are consumed. SIGINT/SIGTERM exits.");
        return 0;
    }
    if (argc != 1) { fprintf(stderr, "Usage: %s [--help]\n", argv[0]); return 2; }
    setvbuf(stdout, NULL, _IOLBF, 0);
    memset(&sa, 0, sizeof(sa)); sa.sa_handler = stop_signal; sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL); sigaction(SIGTERM, &sa, NULL);
    memset(&t, 0, sizeof(t)); t.fd = -1; touch_close(&t);
    memset(&u, 0, sizeof(u)); u.id = -1;
    if (framebuffer_open(&fb)) return 1;
    scene(&fb, &t, &u);
    while (!stopping) {
        struct pollfd p;
        int result;
        if (t.fd < 0 && milliseconds() >= retry_at) {
            if (touch_open(&t)) scene(&fb, &t, &u);
            retry_at = milliseconds() + 2000;
        }
        p.fd = t.fd; p.events = POLLIN; p.revents = 0;
        result = poll(t.fd >= 0 ? &p : NULL, t.fd >= 0 ? 1 : 0, 250);
        if (result < 0) {
            if (errno == EINTR) continue;
            perror("poll"); break;
        }
        if (t.fd < 0) continue;
        if (p.revents & (POLLERR | POLLHUP | POLLNVAL)) goto disconnected;
        if (p.revents & POLLIN) {
            struct input_event events[64];
            ssize_t bytes = read(t.fd, events, sizeof(events));
            size_t i;
            if (bytes < 0 && (errno == EAGAIN || errno == EINTR)) continue;
            if (bytes <= 0 || (size_t)bytes % sizeof(events[0])) goto disconnected;
            for (i = 0; i < (size_t)bytes / sizeof(events[0]); i++)
                if (event(&fb, &t, &u, &events[i]) < 0) goto disconnected;
        }
        continue;
disconnected:
        printf("TOUCH_DISCONNECTED %s; retrying\n", t.path);
        report(&fb, &t, &u, NULL);
        touch_close(&t); status(&fb, &t, &u); retry_at = milliseconds() + 2000;
    }
    touch_close(&t);
    munmap(fb.map, fb.length); close(fb.fd);
    puts("D320_TEST_STOPPED");
    return stopping ? 0 : 1;
}
