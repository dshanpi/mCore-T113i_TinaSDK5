LICHEE_KERN_DEFCONF:=config-5.4
#LICHEE_KERN_DEFCONF_RECOVERY:=sun8iw20p1smp_t113_recovery_defconfig
LICHEE_BUILDING_SYSTEM:=buildroot
LICHEE_BR_VER:=201902
LICHEE_BR_DEFCONF:=sun8iw20p1_m238hvn03_nand_defconfig
LICHEE_COMPILER_TAR=arm/gcc-linaro-5.3.1-2016.05-x86_64_arm-linux-gnueabi.tar.xz
LICHEE_BRANDY_DEFCONF:=sun8iw20p1_auto_t113_i_defconfig
LICHEE_REDUNDANT_ENV_SIZE:=0x20000
LICHEE_RTOS_PROJECT_NAME:=t113_i_c906_dshanpi_mcorew
# W25N04KVZEIR 4-Gbit SPI NAND.  The rootfs partition contains 380 LEBs;
# cap mkfs.ubifs at 375 LEBs to retain metadata and bad-block headroom.
LICHEE_UBIFS_MAX_LEB_CNT:=375
