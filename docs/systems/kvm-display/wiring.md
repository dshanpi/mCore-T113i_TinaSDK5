# 连接 D320、底板喇叭与 A133

适用于 **KVM Display R2，mCore-T113iW + TEST PLUS V1.1 + D320FPC2403**。先核对[核心板](../../hardware/mcore-t113i.md)的存储配置和实际无线模组。部分[核心板图纸第 5 页](../../public/hardware/mcore-t113iw-core-v1.pdf#page=5)仍标注旧无线器件。双板图传要求两端都装有 AIC8800D80 SDIO，不能只看图纸判断。

## 接收板接口

<div data-hardware-explorer="kvm"></div>

底板照片丝印为 `mCore-T113iW DevKit V1.1`。上图可点击各插座查看细节。位号对应 [TEST PLUS V1.1 原理图](../../public/hardware/test-plus-v11.pdf)。

## 断电装屏与扬声器

1. 关闭 SW3，拔掉 DC1、USB 和串口等所有供电。断电后再操作排线锁扣。J9 若装有 HDMI 转接板，先卸下。
2. 对照[底板 J9 第 6 页](../../public/hardware/test-plus-v11.pdf#page=6)和[模组 P1 原理图](../../public/hardware/dsi-tft-d320c2403-v11.pdf#page=1)。用配套 **30 芯、0.5 mm** 排线连接底板 J9 和 `DSI_TFT_D320C2403_V11` 转接板 P1，保持同号对应。转接板 J1 的 40 针屏线连接屏体，成套模组已接好时无需拆动。
3. 使裸铜面朝各插座金属触点，平直插到底再锁紧。两端 1、30 脚都接地，还要核对第 17 脚复位、18 脚背光、19～21 脚 5 V 和 23～25 脚 3.3 V。方向或供电不清楚时先停下，查[屏模组针脚表](../../hardware/d320fpc2403.md)。
4. 每只配套扬声器接一个白色 Speaker 插座，J4、J5 各自 1 脚接正端、2 脚接负端。**两路负端都不能接地或互相短接。** 详见[底板功放第 2 页](../../public/hardware/test-plus-v11.pdf#page=2)。

## 准备下载、串口和电源

| 接口 | 连接方法 |
|---|---|
| USB3，USB OTG+UART0 | 用 USB 数据线连接电脑，供 FEL 下载。普通 Type-C 线不会自动引出 UART0 |
| UART0 | 按[底板第 4 页](../../public/hardware/test-plus-v11.pdf#page=4)，用 SBU 转接器和 3.3 V TTL 模块。A8/SBU1 接 RXD，B8/SBU2 接 TXD，GND 共地，电源脚留空。电脑设为 115200、8N1、无流控 |
| DC1，DC IN | 按[底板第 3 页](../../public/hardware/test-plus-v11.pdf#page=3)核对插头与电源规格，1 脚接 12 V，2、3 脚接地。使用配套 12 V 直流电源，禁止直接向屏幕或 J9 输入 12 V |

## 发送板和无线环境

将电脑 HDMI 输出接到 **A133 DsKVM 的 HDMI IN**。按[发送端项目](https://github.com/dshanpi/DsKVM)的板型说明独立供电。断电时确认两端的 5 GHz 天线正确连接。首次联调让天线相距约一米、无遮挡。请确认当地允许信道 161 和相应的 80 MHz 频段，若驱动禁止使用就停止无线测试。

已有 R2 时，松开 FEL、打开 SW3，做[本机检查](quickstart.md)。需写入时先[下载并校验](downloads.md)，再按[烧录步骤](install.md)进入 FEL。
