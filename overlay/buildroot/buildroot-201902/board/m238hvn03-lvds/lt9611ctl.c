// SPDX-License-Identifier: GPL-2.0
/* Fixed VIC 16, port A RGB888, 27 MHz crystal. Register sequences based on
 * Linux drivers/gpu/drm/bridge/{lt9611,lontium-lt9611}.c
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 * Copyright (c) 2019, Linaro Ltd.
 * DISP2 handles reset and video. This tool owns TWI2 after fb0 starts.
 */
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <unistd.h>

static int fd, addr, bank = -1;
static int send2(uint8_t r, uint8_t v)
{
	uint8_t b[] = {r, v};
	return write(fd, b, 2) == 2 ? 0 : -1;
}
static void fail(int reg)
{
	fprintf(stderr, "LT9611 0x%02x reg 0x%04x: ", addr, reg);
	perror("I2C");
	exit(1);
}
static void page(int reg)
{
	if (bank == reg >> 8) return;
	if (send2(0xff, reg >> 8)) fail(reg);
	bank = reg >> 8;
}
static void wr(int reg, uint8_t value)
{
	page(reg);
	if (send2(reg, value)) fail(reg);
}
static int rd(int reg)
{
	uint8_t r = reg, value;
	struct i2c_msg m[] = {{addr, 0, 1, &r}, {addr, I2C_M_RD, 1, &value}};
	struct i2c_rdwr_ioctl_data t = {m, 2};
	page(reg);
	if (ioctl(fd, I2C_RDWR, &t) != 2) fail(reg);
	return value;
}
static int word(int reg)
{
	int high = rd(reg);
	return high * 256 + rd(reg+1);
}

static void init(void)
{
	static const struct {uint16_t reg; uint8_t v;} seq[] = {
		{0x8130,0x6a}, {0x8101,0x18}, {0x821b,0x69}, {0x821c,0x78},
		{0x82cb,0x69}, {0x82cc,0x78}, {0x8251,1}, {0x8258,10},
		{0x8259,0x80}, {0x829e,0xf7}, {0x8004,0xf0}, {0x8006,0xf0},
		{0x800a,0x80}, {0x800b,0x40}, {0x800d,0xef}, {0x8011,0xfa},
		/* MIPI PHY, port A, four lanes */
		{0x8106,0x40}, {0x810a,0xfe}, {0x810b,0xbf}, {0x8111,0x40},
		{0x8115,0xfe}, {0x8116,0xbf}, {0x811c,3}, {0x8120,3},
		{0x8300,0}, {0x830a,0}, {0x824f,0x80}, {0x8250,0x10},
		{0x8302,10}, {0x8306,10},
		/* 148.5 MHz TX PLL, postdivider 2 */
		{0x8123,0x40}, {0x8124,0x64}, {0x8125,0x80}, {0x8126,0x55},
		{0x812c,0x37}, {0x812f,1}, {0x8126,0x55}, {0x8127,0x66},
		{0x8128,0x88}, {0x812a,0x20}, {0x812d,0x99},
		{0x82e3,74250>>16}, {0x82e4,(74250>>8)&255}, {0x82e5,74250&255},
		{0x82de,0x20}, {0x82de,0xe0}, {0x8016,0xf1}, {0x8016,0xf3},
		/* 2200 x 1125; 1920 x 1080; sync + back porch */
		{0x830d,4}, {0x830e,0x65}, {0x830f,4}, {0x8310,0x38},
		{0x8311,8}, {0x8312,0x98}, {0x8313,7}, {0x8314,0x80},
		{0x8315,5}, {0x8316,44}, {0x8317,4}, {0x8318,41},
		{0x8319,88}, {0x831a,0}, {0x831b,192},
		/* Pixel clock recovery */
		{0x831d,0x10}, {0x830b,1}, {0x830c,0x10}, {0x8348,0},
		{0x8349,0x81}, {0x8321,0x4a}, {0x8324,0x71}, {0x8325,0x30},
		{0x832a,1}, {0x834a,0x40}, {0x832d,0x38}, {0x8331,8},
		{0x8326,55}, {0x8011,0x5a}, {0x8011,0xfa},
		/* AVI and HDMI DC-coupled output */
		{0x8443,0x36}, {0x8444,0x84}, {0x8447,16},
		{0x82d6,0x8c}, {0x82d7,4}, {0x8130,0x6a}, {0x8131,0x44},
		{0x8132,0x4a}, {0x8133,0x0b}, {0x8134,0}, {0x8135,0},
		{0x8136,0}, {0x8137,0x44}, {0x813f,15}, {0x8140,0xa0},
		{0x8141,0xa0}, {0x8142,0xa0}, {0x8143,0xa0}, {0x8144,10}
	};
	for (unsigned i=0; i<sizeof(seq)/sizeof(seq[0]); ++i)
		wr(seq[i].reg, seq[i].v);
	usleep(500000);
	wr(0x8130,0xea);
	usleep(250000);
}

static int edid(void)
{
	unsigned char b[128], sum = 0;
	wr(0x8503,0xc9); wr(0x8504,0xa0); wr(0x8506,32); wr(0x8514,0x7f);
	for(int i=0;i<128;i+=32) {
		wr(0x8505,i); wr(0x8507,0x36); wr(0x8507,0x31); wr(0x8507,0x37);
		usleep(15000);
		int state = rd(0x8540);
		if ((state & 0x52)!=2) {
			wr(0x8507,0x1f);
			fprintf(stderr,"DDC failed at %d status=%02x\n",i,state);
			return 1;
		}
		for(int j=i;j<i+32;j++) sum += (b[j]=rd(0x8583));
	}
	wr(0x8507,0x1f);
	if (sum || memcmp(b,"\0\xff\xff\xff\xff\xff\xff\0",8)) {
		fprintf(stderr,"EDID header/checksum failed\n");
		return 1;
	}
	printf("EDID base OK: vendor=%02x%02x product=%02x%02x extensions=%u\n",
	       b[8],b[9],b[11],b[10],b[126]);
	if (b[54] || b[55])
		printf("First DTD %dx%d %d kHz\n",b[56]+((b[58]&240)<<4),
		       b[59]+((b[61]&240)<<4),10*(b[54]+256*b[55]));
	return 0;
}
int main(int argc, char **argv)
{
	const char *cmd = argc==2 ? argv[1] : "status";
	if (argc>2 || (strcmp(cmd,"init") && strcmp(cmd,"status") && strcmp(cmd,"edid"))) {
		fprintf(stderr,"usage: lt9611ctl [init|status|edid]\n");
		return 2;
	}
	fd=open("/dev/i2c-2",O_RDWR);
	if (fd<0 || flock(fd,LOCK_EX|LOCK_NB)<0) {perror("/dev/i2c-2");return 1;}
	/* Only the two addresses used by this bridge; never force a bound client. */
	for(addr=0x3b;addr>=0x39;addr-=2) {
		if(ioctl(fd,I2C_SLAVE,addr)<0 || send2(0xff,0x80)) continue;
		bank=0x80;
		wr(0x80ee,1);
		int id=word(0x8000);
		printf("TWI2 addr=0x%02x id=%04x rev=%02x\n",addr,id,rd(0x8002));
		if(id==0x1702) break;
	}
	if (addr<0x39) {fprintf(stderr,"LT9611 not identified on TWI2\n");return 1;}
	if (!strcmp(cmd,"init")) init();
	if (!strcmp(cmd,"edid")) return edid();
	int h=word(0x8382)/3, v=word(0x8282), vt=word(0x826c), hpd=rd(0x825e);
	printf("MIPI-A %dx%d vtotal=%d line_ticks=%d HPD=%d(0x%02x) PLL[8215]=%02x CAL=%02x/%02x PCR=%02x TX=%02x\n",
	       h,v,vt,word(0x8286),!!(hpd&4),hpd,rd(0x8215),rd(0x82e6),rd(0x82e7),rd(0x83b4),rd(0x8130));
	return h!=1920 || v!=1080 || vt!=1125 || !(hpd&4);
}
