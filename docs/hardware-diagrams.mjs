// Hotspots use [left, top, width, height] percentages of the full 1600 × 1600
// original photos, including their white margins. Do not crop the displayed image.
// Component positions are read from the photos; electrical descriptions follow
// the documented TEST PLUS V1.1 / current HDMI configuration, not new testing.
export const hardwareDiagrams = {
  core: {
    title: '认识 mCore-T113i 核心板',
    image: 'images/mcore-t113iw-core-board.png',
    alt: 'mCoreW-T113i V1.0 核心板正面，框选主芯片、内存、存储、无线、天线和电源区域',
    defaultId: 'cpu',
    items: [
      {
        id: 'cpu', short: 'T113-i', label: '全志 T113-i 主芯片',
        box: [19.8, 21.1, 30.2, 28.5],
        summary: '核心板左上方的大型芯片，负责运行 Linux 与板上应用。',
        details: [
          { term: '照片丝印', value: 'Allwinner T113-i' },
          { term: '当前系统', value: 'Tina SDK、Linux 5.4、Buildroot' },
          { term: '选镜像时', value: '还需核对底板、存储容量和显示接口，不能只按主芯片名称选择。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/mcore-t113i/#已记录的配置',
        linkLabel: '查看核心板配置',
      },
      {
        id: 'dram', short: 'DRAM', label: 'DRAM 内存',
        box: [51.9, 21.7, 27.3, 17.7],
        summary: '右上方的内存芯片，为系统和应用提供运行内存。',
        details: [
          { term: '当前演示配置', value: '512 MiB DRAM' },
          { term: '配置范围', value: '这里记录 TEST PLUS HDMI 演示板，不据此推定所有产品批次的容量。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/mcore-t113i/#已记录的配置',
        linkLabel: '查看内存与版本说明',
      },
      {
        id: 'nand', short: 'SPI NAND', label: 'SPI NAND 系统存储',
        box: [38.5, 62.9, 13.2, 15.2],
        summary: '下方中部的非易失存储芯片，用于保存启动程序和系统。',
        details: [
          { term: '当前演示配置', value: 'Winbond W25N02KV，256 MiB SPI NAND' },
          { term: '已记录 ID', value: 'EF AA 22' },
          { term: '软件配置', value: 'SPI0；当前 HDMI 系统使用 24 MHz 单线读写。' },
          { term: '镜像匹配', value: '当前 R6 针对 256 MiB NAND，不能当作 128 MiB NAND 镜像使用。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/mcore-t113i/#已记录的配置',
        linkLabel: '查看存储配置',
      },
      {
        id: 'wireless', short: '无线模块', label: 'Wi-Fi / 蓝牙模块',
        box: [53.7, 47.5, 25.1, 23.7],
        summary: '右下方带金属屏蔽罩的无线模块，连接板载 Wi-Fi 与蓝牙功能。',
        details: [
          { term: '照片标识', value: 'AW869C / WIFI6-D80' },
          { term: '当前板级记录', value: 'AIC8800D80；Wi-Fi 使用 SDIO，蓝牙使用 UART1。' },
          { term: '系统状态', value: '功能是否可用及已测范围，以所用镜像的验证记录为准。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#网络接口',
        linkLabel: '查看无线接口与引脚',
      },
      {
        id: 'antenna', short: '天线', label: '无线天线连接器',
        box: [69.3, 74.7, 7.1, 7.0],
        summary: '无线模块下方的微型同轴连接器，用于连接匹配的天线。',
        details: [
          { term: '位置', value: '核心板右下角、无线模块下方' },
          { term: '配件选择', value: '天线及连接线规格按实际无线模块配件确认，不凭外观推定连接器型号。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#网络接口',
        linkLabel: '查看网络接口说明',
      },
      {
        id: 'power', short: '电源区', label: '板载电源与去耦区域',
        box: [18.7, 55.8, 19.3, 26.4],
        summary: '主芯片下方左侧的电源器件区域；这是板上电路，不是外接电源插座。',
        details: [
          { term: '供电方式', value: '核心板通过配套底板连接；外部电源应接底板指定输入。' },
          { term: '当前组合', value: 'TEST PLUS V1.1 的 DC1 为标称 12 V 输入，不将 12 V 直接接到核心板器件。' },
          { term: '设计依据', value: '核心板供电网络及额定值应按对应修订原理图核对。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#dc1-供电',
        linkLabel: '查看底板电源接法',
      },
    ],
  },
  devkit: {
    title: '认识 DevKit V1.1 主板接口',
    image: 'images/mcore-t113iw-devkit-v11.png',
    alt: 'mCore-T113iW DevKit V1.1 正面，框选显示、USB、供电、按键、扬声器、存储卡、网络及核心板位置',
    defaultId: 'dsi',
    items: [
      {
        id: 'dsi', short: 'MIPI DSI', label: 'J9 · MIPI DSI 显示接口',
        box: [33.7, 15.0, 17.4, 5.4],
        summary: '此插座可接 D320 触摸屏或 LT9611 模块。断电后按对应系统接线。',
        details: [
          { term: '连接器', value: '30 芯、0.5 mm 间距 FPC' },
          { term: 'HDMI R6', value: '底板 J9 → LT9611 模块 J2 / Port A，桥片复位使用第 29 脚。' },
          { term: 'D320 R4', value: '底板 J9 → 模组 P1，第 17 脚复位液晶，第 29 脚复位触摸。' },
          { term: '排线方向', value: '接触面形式仍需按实际配套排线核对，不能由这张正面照片推定。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#j9-显示接口',
        linkLabel: '查看 J9 完整针脚表',
      },
      {
        id: 'spi-lcd', short: 'SPI LCD', label: 'SPI LCD 扩展插座',
        box: [58.3, 15.0, 12.5, 5.3],
        summary: '上边缘右侧标有 SPI LCD 的显示扩展插座。',
        details: [
          { term: '照片可确认', value: '插座位置与 SPI LCD 丝印' },
          { term: '当前 HDMI 系统', value: '使用旁边的 J9 MIPI DSI，不经此插座输出 HDMI。' },
          { term: '适配状态', value: '本页未给出此插座的完整脚序、屏幕兼容表或实测结论，接屏前需核对原理图。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#底板提供的连接',
        linkLabel: '查看底板接口说明',
      },
      {
        id: 'usb-host', short: 'USB Host', label: 'USB1 · USB Host',
        box: [5.9, 21.6, 9.8, 13.0],
        summary: '左上方的 Type-A 插座，用于连接 USB 外设。',
        details: [
          { term: '常用外设', value: 'USB 键盘、鼠标' },
          { term: '当前系统', value: '键鼠用于本地 Qt 界面；实体鼠标到 CarPlay 手机画布的映射尚未完成。' },
          { term: '烧录口', value: 'FEL 下载使用下方 USB3 Type-C，不使用此 Host 插座。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#调试下载与扩展接口',
        linkLabel: '查看 USB 与调试接口',
      },
      {
        id: 'usb-otg-uart', short: 'OTG / UART0', label: 'USB3 · 下载与 UART0',
        box: [5.9, 36.2, 7.9, 8.8],
        summary: '左侧中部 Type-C，丝印 USB OTG+UART0；同一个插座承载两种不同信号。',
        details: [
          { term: 'USB 数据', value: 'USB0 Device，连接电脑用于 FEL 烧录。' },
          { term: 'UART0', value: 'SBU1/A8 为板 TX，SBU2/B8 为板 RX；需要匹配的 SBU 转接方式。' },
          { term: '串口参数', value: '115200、8N1、无流控，3.3 V 逻辑电平。' },
          { term: '注意', value: '普通 USB 数据线不会自动产生 UART0 串口；R6 维护 ADB 有已知断连问题。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#调试下载与扩展接口',
        linkLabel: '查看 UART0 接法',
      },
      {
        id: 'power-input', short: 'DC IN', label: 'DC1 · 主电源输入',
        box: [27.5, 70.3, 10.1, 13.0],
        summary: '下边缘偏左的 DC IN 插座，为底板提供主电源。',
        details: [
          { term: '标称输入', value: '12 V 直流；插座型号 DC-044A-A200。' },
          { term: '原理图脚号', value: '1 脚 VIN_12V 正极，2、3 脚 GND。' },
          { term: '电源选择', value: '匹配实际插头与极性；插头尺寸、额定电流及宽压范围不能仅从照片确定。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#dc1-供电',
        linkLabel: '查看 DC1 供电说明',
      },
      {
        id: 'power-switch', short: 'SWITCH', label: 'SW3 · 主电源开关',
        box: [39.0, 70.0, 13.2, 15.2],
        summary: '下边缘中间标有 SWITCH 的拨动开关。',
        details: [
          { term: '电路位置', value: '位于 DC1 的 VIN_12V 与板上 VDD_12V 之间。' },
          { term: '开关方向', value: '本图不标定拨向哪侧为开机，按实物状态确认。' },
          { term: '冷启动检查', value: '串口与 USB 可能反向供电，关闭 SW3 不一定等于板上所有电源均已降为零。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#dc1-供电',
        linkLabel: '查看电源说明',
      },
      {
        id: 'reset', short: 'RESET', label: 'AP_RST1 · 复位按键',
        box: [32.9, 64.2, 6.2, 4.6],
        summary: '下部左侧按键，照片丝印为 RESET。',
        details: [
          { term: '用途', value: '复位板卡。' },
          { term: '进入 FEL', value: '按住右侧 FEL，短按并松开 RESET，再松开 FEL。' },
        ],
        href: '/mCore-T113i_TinaSDK5/systems/hdmi-carplay/install/#2-备份并进入-fel',
        linkLabel: '查看进入下载模式步骤',
      },
      {
        id: 'fel', short: 'FEL', label: 'FEL1 · 下载模式按键',
        box: [43.1, 64.4, 6.7, 4.6],
        summary: 'RESET 右侧标有 FEL 的按键，用于配合复位进入下载模式。',
        details: [
          { term: '操作顺序', value: '按住 FEL → 短按并松开 RESET → 松开 FEL。' },
          { term: '电脑连接', value: 'USB 数据线接 USB3 Type-C，电脑应识别到 FEL 下载设备。' },
          { term: '下一步', value: '确认目标板后再写入匹配镜像；串口 COM 在线不代表 FEL 已在线。' },
        ],
        href: '/mCore-T113i_TinaSDK5/systems/hdmi-carplay/install/#2-备份并进入-fel',
        linkLabel: '查看 FEL 烧录教程',
      },
      {
        id: 'speaker-top', short: 'Speaker 上', label: '上方 Speaker · 扬声器插座',
        box: [21.5, 15.0, 7.6, 4.6],
        summary: '上边缘左侧的白色 Speaker 插座，是 J4/J5 两路扬声器接口之一。',
        details: [
          { term: '功放', value: '两路 AW8010，来自核心板模拟音频输出。' },
          { term: '脚序', value: '每路 1 脚为扬声器正端，2 脚为负端；负端不是 GND。' },
          { term: '接线', value: '两路负端不能并接到地；具体单路位号按 PCB 丝印确认。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#j4j5-扬声器',
        linkLabel: '查看 J4/J5 扬声器接法',
      },
      {
        id: 'speaker-left', short: 'Speaker 左', label: '左侧 Speaker · 扬声器插座',
        box: [5.9, 46.5, 4.6, 6.0],
        summary: 'Type-C 下方的白色 Speaker 插座，是 J4/J5 两路扬声器接口之一。',
        details: [
          { term: '当前音频输出', value: 'HDMI 系统通过底板功放输出声音，HDMI 线不承载本版音频。' },
          { term: '脚序', value: '每路 1 脚为扬声器正端，2 脚为负端；负端不是 GND。' },
          { term: '喇叭选择', value: '阻抗与功率按配套设计确认，照片不提供额定值。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#j4j5-扬声器',
        linkLabel: '查看 J4/J5 扬声器接法',
      },
      {
        id: 'tf-card', short: 'TF Card', label: 'TF 卡槽',
        box: [6.5, 55.3, 15.1, 14.9],
        summary: '左下方标有 TF Card 的卡槽，连接 SDC0 存储接口。',
        details: [
          { term: '控制器', value: 'SDC0，PF0～PF5；PF6 为检卡信号。' },
          { term: '当前 R6', value: 'TF 启动和读写尚未验收；本版烧录教程使用 USB FEL 写入 SPI NAND。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#调试下载与扩展接口',
        linkLabel: '查看存储卡接口状态',
      },
      {
        id: 'ethernet', short: 'Ethernet', label: 'RJ45 · 有线网络',
        box: [73.2, 61.7, 16.1, 20.0],
        summary: '右下方标有 Ethernet 的 RJ45 插座。',
        details: [
          { term: 'PHY', value: 'RTL8211F，连接 GMAC0 的 RGMII 接口。' },
          { term: '控制信号', value: 'PE0～PE15 为网络与管理接口，PE16 为 PHY 复位。' },
          { term: '验证记录', value: '曾观察到 1 Gbps 链路，稳定性尚未验收，不能据此宣称全部网络测试通过。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#网络接口',
        linkLabel: '查看以太网接口',
      },
      {
        id: 'core-board', short: '核心板', label: 'mCore-T113i 核心板',
        box: [30.7, 30.8, 28.5, 28.5],
        summary: '主板中央已焊接的核心板，集成主芯片、内存、系统存储和无线模块。',
        details: [
          { term: '照片丝印', value: 'mCoreW-T113i V1.0' },
          { term: '当前演示配置', value: '512 MiB DRAM、W25N02KV 256 MiB SPI NAND。' },
          { term: '系统选择', value: '需要同时匹配核心板存储、底板修订和显示模块。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/mcore-t113i/',
        linkLabel: '查看核心板实物与规格',
      },
      {
        id: 'audio-header', short: '音频扩展', label: '音频与模拟信号扩展排针',
        box: [88.2, 21.4, 5.5, 28.5],
        summary: '右上侧的双排排针，旁边印有 MIC、LINE、TVIN 等信号名称。',
        details: [
          { term: '照片可确认', value: '音频与模拟信号名称及排针位置，完整脚序请按原理图核对。' },
          { term: '使用区别', value: '外接扬声器使用 J4/J5 的功放输出，不把此排针当作同一输出接口。' },
          { term: '当前 R6', value: '麦克风与 Siri 音频尚未验收。' },
        ],
        href: '/mCore-T113i_TinaSDK5/hardware/test-plus-v11/#底板提供的连接',
        linkLabel: '查看底板接口及资料',
      },
    ],
  },
};

// Reuse the verified coordinates on the same V1.1 photograph.
const d320Pins = {
  dsi: {
    summary: '找上边缘的 MIPI DSI 丝印。断电后从这里接到 D320 模组的 30 芯 P1。',
    details: [
      { term: '方向', value: '同号对应。1、30 脚都是地，还要核对 17、18 等非地脚。以插座金属触点为准。' },
      { term: '液晶', value: '17 脚 PD19 复位，18 脚 PB11 / PWM2 控制背光。' },
      { term: '触摸', value: '26、27 脚接 TWI2，28 脚中断，29 脚复位。' },
    ],
    href: '/mCore-T113i_TinaSDK5/hardware/d320fpc2403/',
    linkLabel: '对照 D320 模组原理图',
  },
  'usb-otg-uart': {
    details: hardwareDiagrams.devkit.items.find(item => item.id === 'usb-otg-uart').details.slice(0, 3),
  },
  reset: { href: '/mCore-T113i_TinaSDK5/systems/d320-carplay/install/' },
  fel: { href: '/mCore-T113i_TinaSDK5/systems/d320-carplay/install/' },
};
const d320Ids = ['dsi', 'power-input', 'power-switch', 'usb-otg-uart', 'reset', 'fel', 'speaker-top', 'speaker-left'];
hardwareDiagrams.d320 = {
  ...hardwareDiagrams.devkit,
  title: 'D320 接线定位 · 主板正面',
  alt: 'TEST PLUS V1.1，标出 J9、DC IN、SWITCH、USB3、复位、FEL 和两路扬声器',
  items: d320Ids.map(id => {
    const item = hardwareDiagrams.devkit.items.find(pin => pin.id === id);
    if (id === 'speaker-left') return { ...item, details: item.details.slice(1) };
    return { ...item, ...d320Pins[id] };
  }),
};

// Same connectors as D320 CarPlay, but FEL and RESET open this system's image instructions.
hardwareDiagrams.kvm = {
  ...hardwareDiagrams.d320,
  title: 'KVM Display · 接收板接口',
  items: hardwareDiagrams.d320.items.map(item =>
    ['reset', 'fel'].includes(item.id)
      ? { ...item, href: '/mCore-T113i_TinaSDK5/systems/kvm-display/install/' }
      : item),
};
