"""chen_bot V1.5.0ES wiring diagram.

Green = confirmed, yellow = pending, red = risk. Signal names are MCU pins.
ES specifics: the MCU is powered from the ST-Link logic supply (no XT30 cable),
PA4/PA6 are not connected (camera connector only), so there is no relay readback.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parents[2] / "diag_photo"
W, H = 2600, 2100

GREEN = (24, 120, 60)
YELLOW = (198, 140, 20)
RED = (200, 32, 32)
POWER = (176, 42, 42)
SIGNAL = (30, 78, 150)
TEXT = (25, 25, 25)


def font(size, bold=False):
    return ImageFont.truetype(rf"C:\Windows\Fonts\{'msyhbd.ttc' if bold else 'msyh.ttc'}", size)


F_T = font(34, True)
F_B = font(19, True)
F_L = font(16)
F_S = font(15)
F_TB = font(16)


def box(d, x, y, w, h, title, lines, edge):
    d.rounded_rectangle([x, y, x + w, y + h], radius=10, outline=edge, width=3, fill="white")
    d.text((x + 12, y + 8), title, font=F_B, fill=TEXT)
    for i, line in enumerate(lines):
        d.text((x + 12, y + 34 + i * 21), line, font=F_L, fill=TEXT)


def arrow(d, x0, y0, x1, y1, color):
    d.line([(x0, y0), (x1, y1)], fill=color, width=3)
    d.ellipse([x1 - 5, y1 - 5, x1 + 5, y1 + 5], fill=color)


def label(d, x, y, text, color):
    d.text((x, y), text, font=F_S, fill=color)


def main():
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)

    d.text((40, 20), "chen_bot V1.5.0ES 接线图（台架工程版 · 独立逻辑供电 · XT30 未接）",
           font=F_T, fill=TEXT)
    d.text((44, 64), "版本 V1.5.0ES ｜ 2026-12-13 ｜ 依据 V3.2 ｜ 红=电源　蓝=信号　绿=已确认　黄=待确认",
           font=F_S, fill=(90, 90, 90))
    lx = 44
    for text, color in (("绿框：已确认", GREEN), ("黄框：待确认", YELLOW), ("红框：风险/未接", RED)):
        d.rounded_rectangle([lx, 96, lx + 26, 122], radius=5, outline=color, width=3)
        d.text((lx + 34, 99), text, font=F_S, fill=color)
        lx += 200

    box(d, 40, 150, 400, 120, "ST-Link V2（已确认合法入口）",
        ["目标板逻辑供电 + SWD 调试", "P1.2=GND P1.3=SWCLK P1.4=SWDIO",
         "P1.1=目标 3.3V 仅参考，不得输入 5V"], GREEN)
    box(d, 40, 300, 400, 110, "MC02 板载逻辑稳压",
        ["STM32、LCD、IMU、BLE 逻辑", "VIN/XT30 不接（缺线）"], GREEN)
    arrow(d, 240, 270, 240, 300, POWER)
    label(d, 252, 276, "逻辑供电", POWER)

    box(d, 40, 440, 400, 120, "XT30 / VIN 支路",
        ["缺 XT30 连接线 → 不接", "PC4 只反映板载 VIN 轨",
         "不代表外部 4S 电池"], RED)

    box(d, 40, 600, 400, 110, "4S 3300mAh 30C（16.8V 满电）",
        ["XT60 输出 → 15A 慢断主保险"], GREEN)
    box(d, 40, 740, 400, 132, "P41-201A 四路分线盒",
        ["U1 → K2 → UBEC 7.4V", "U2 → LM2596S 13V → 急停 NC1",
         "U3 → DFR0831 5V → K1 → TB6612 VM", "U4 → XT30：不接"], GREEN)
    arrow(d, 240, 710, 240, 740, POWER)

    box(d, 500, 170, 660, 620, "主控 DM-MC-Board02（STM32H723VGT6）",
        ["SYSCLK 480MHz，定时器 240MHz，HAL 时基 TIM6",
         "SWD：PA13 / PA14（只用 SWD，PB4 释放给编码器）",
         "PC 串口：USART1 PA9=TX / PA10=RX 115200 8N1",
         "BLE：UART7 PE8=TX / PE7=RX；LINK=PD14 STA=PD15",
         "电机：PA0/PA2 = TIM5_CH1/CH3；PE13/PE14/PC12/PC11；STBY=PC10",
         "编码器：PB4/PB5 = TIM3；PB6/PB7 = TIM4（FT 引脚）",
         "舵机：PE9 = TIM1_CH1 50Hz 500-2500us",
         "K1=PE1  K2=PE0  急停=PE2  再使能=PE3",
         "ADC：PC4 板载 VIN / PA5 五向键（仅两路）",
         "PA4/PA6：摄像头座专用，不接（V3.2 取消回读）",
         "IMU：SPI2 PB13/PC1/PC2_C，CS PC0/PC3",
         "LCD：SPI1 PB3/PD7/PE15/PD10/PB10/PB11"], GREEN)
    label(d, 470, 150, "ST-Link 逻辑供电（替代 VIN）", POWER)
    d.line([(440, 355), (500, 355)], fill=POWER, width=3)

    box(d, 1250, 170, 560, 130, "PC + USB-UART 桥",
        ["3.3V TTL；桥 VCC 不接", "TX/RX 交叉，GND 共地",
         "PC 上位机 V1.5.0ES（Python + pyserial）"], GREEN)
    d.line([(1160, 235), (1250, 235)], fill=SIGNAL, width=3)

    box(d, 1250, 330, 560, 130, "LCD 240x280（SPI1 / U13）",
        ["CS=PE15 DC=PD10 SCK=PB3 MOSI=PD7", "BLK=PB10 RST=PB11 KEY=PA5",
         "ST7789V2，9 芯排线直插"], GREEN)
    d.line([(1160, 395), (1250, 395)], fill=SIGNAL, width=3)

    box(d, 1250, 490, 560, 130, "ATK-BLE02（UART7）",
        ["PE8(TX)→模块RX  PE7(RX)←模块TX", "LINK→PD14 低=已连接；STA→PD15 仅诊断",
         "官方 GATT 9ECADC24-…-A3B50100406E"], GREEN)
    d.line([(1160, 555), (1250, 555)], fill=SIGNAL, width=3)

    box(d, 1250, 650, 560, 140, "LD-220MG 舵机",
        ["信号←PE9  电源←UBEC 7.4V（经 K2）", "地→ TB-2512 位7",
         "中位 1500us，机械限位待标定"], GREEN)
    d.line([(1160, 720), (1250, 720)], fill=SIGNAL, width=3)

    box(d, 500, 840, 660, 190, "TB6612FNG 双通道",
        ["VM ← 5V（经 K1）；VCC ← 3.3V（严禁 5V）",
         "PWMA=PA0  AIN1=PE13  AIN2=PE14",
         "PWMB=PA2  BIN1=PC12  BIN2=PC11  STBY=PC10",
         "1.2A 连续 / 3.2A 峰值；堵转由软件限时 2s"], GREEN)

    box(d, 40, 900, 400, 140, "左/右 TT 电机 + 编码器",
        ["1:90 减速，13 线，4680 计数/圈", "编码器 5V 上拉 → FT 引脚",
         "建议串 100-330Ω"], GREEN)

    box(d, 500, 1060, 660, 150, "ULN2003A + K1/K2",
        ["IN1←PE1（K1：5V→TB6612 VM）", "IN2←PE0（K2：16.8V→UBEC）",
         "COM←13V（急停之前），地→位5", "无辅助触点：软件只能给命令，不能读触点"], YELLOW)

    box(d, 40, 1080, 400, 150, "急停 LA38（2NC）+ 再使能",
        ["NC1 串 13V 线圈回路（硬件切断）", "NC2 → PE2（闭合=健康）",
         "再使能 NO → PE3（人工授权）"], GREEN)

    box(d, 1250, 840, 620, 120, "风险 1：无动力电压监测",
        ["PC4 是板载 VIN 轨，不是电池", "软件不做欠压/过压保护，靠 15A 保险"], RED)
    box(d, 1250, 980, 620, 120, "风险 2：无继电器回读",
        ["PA4/PA6 仅在摄像头座（V3.2 C01）", "STATUS 40/42 报 0xFFFF 未装配"], RED)
    box(d, 1250, 1120, 620, 110, "待确认",
        ["ST-Link 型号/供电能力/共地", "舵机机械限位、编码器方向",
         "BLE 模块版次与 STA 极性"], YELLOW)

    top = 1260
    d.rounded_rectangle([40, top, W - 40, H - 24], radius=10, outline=(70, 70, 70), width=2,
                        fill=(252, 252, 252))
    d.text((60, top + 8), "V1.5.0ES 关键连接表", font=F_B, fill=TEXT)
    rows = [
        (GREEN, "逻辑供电", "ST-Link 经已确认入口 → MC02；XT30 不接；不得向 P1.1 或 VIN 输入 5V"),
        (GREEN, "上位机", "PA9(TX)→桥 RX　PA10(RX)←桥 TX　GND—GND；115200 8N1"),
        (GREEN, "蓝牙", "PE8(TX)→模块 RX　PE7(RX)←模块 TX　LINK→PD14　STA→PD15"),
        (GREEN, "电机", "PWMA←PA0　AIN1←PE13　AIN2←PE14　PWMB←PA2　BIN1←PC12　BIN2←PC11　STBY←PC10"),
        (GREEN, "编码器", "E1A/E1B→PB4/PB5(TIM3)　E2A/E2B→PB6/PB7(TIM4)"),
        (GREEN, "安全", "K2(PE0)→100ms→K1(PE1)→STBY；急停 NC2→PE2；再使能→PE3"),
        (GREEN, "舵机", "PE9（TIM1_CH1）信号；电源 UBEC 7.4V 经 K2"),
        (GREEN, "IMU", "SPI2：PB13/PC1/PC2_C，CS PC0/PC3（板载，免接线）"),
        (YELLOW, "采样", "PC4 板载 VIN（诊断）；PA4/PA6 不接（摄像头座）"),
        (RED, "未接", "XT30/U4 支路缺线；动力电池不经 MC02 VIN"),
    ]
    y = top + 40
    for color, tag, text in rows:
        d.rounded_rectangle([60, y + 1, 76, y + 17], radius=4, outline=color, width=2)
        d.text((88, y), tag, font=F_TB, fill=(120, 60, 30))
        d.text((176, y), text, font=F_TB, fill=TEXT)
        y += 29

    d.rounded_rectangle([W - 340, 150, W - 40, 212], radius=10, outline=GREEN, width=3)
    d.text((W - 328, 162), "V1.5.0ES  台架工程版", font=F_B, fill=GREEN)

    OUT.mkdir(parents=True, exist_ok=True)
    png = OUT / "wiring_v1.5.0es.png"
    pdf = OUT / "wiring_v1.5.0es.pdf"
    img.save(png)
    img.save(pdf, "PDF", resolution=150.0)
    print(png)
    print(pdf)


if __name__ == "__main__":
    main()
