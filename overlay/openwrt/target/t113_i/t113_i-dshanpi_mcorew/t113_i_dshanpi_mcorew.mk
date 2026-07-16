$(call inherit-product-if-exists, target/allwinner/t113_i-common/t113_i-common.mk)

PRODUCT_PACKAGES += \
    aic8800-firmware \
    kmod-net-aic8800 \
    btmanager-v4.0 \
    wifimanager-v2.0 \
    wifimanager-v2.0-lib

PRODUCT_COPY_FILES +=

PRODUCT_AAPT_CONFIG := large xlarge hdpi xhdpi
PRODUCT_AAPT_PERF_CONFIG := xhdpi
PRODUCT_CHARACTERISTICS := musicbox

PRODUCT_BRAND := allwinner
PRODUCT_NAME := t113_i_dshanpi_mcorew
PRODUCT_DEVICE := t113_i-dshanpi_mcorew
PRODUCT_MODEL := Allwinner t113 dshanpi_mcorew board
