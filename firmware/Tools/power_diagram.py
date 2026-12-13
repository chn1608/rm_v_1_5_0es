"""chen_bot V1.5.0ES power distribution diagram.

V3.2 §3.1 tree with the ES deviation: U4 (XT30/VIN) is not connected, the MCU
runs from the ST-Link logic supply, and the traction pack feeds only U1-U3.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parents[2] / "diag_photo"
W, H = 2200, 1500

GREEN = (24, 120, 60)
YELLOW = (198, 140, 20)
RED = (200, 32, 32)
POWER = (176, 42, 42)
GROUND = (40, 40, 40)
TEXT = (25, 25, 25)


def font(size, bold=False):
    return ImageFont.truetype(rf"C:\Windows\Fonts\{'msyhbd.ttc' if bold else 'msyh.ttc'}", size)


F_T = font(32, True)
F_B = font(18, True)
F_L = font(15)
F_S = font(14)


def box(d, x, y, w, h, title, lines, edge):
    d.rounded_rectangle([x, y, x + w, y + h], radius=9, outline=edge, width=3, fill="white")
    d.text((x + 10, y + 7), title, font=F_B, fill=TEXT)
    for i, line in enumerate(lines):
        d.text((x + 10, y + 32 + i * 20), line, font=F_L, fill=TEXT)


def wire(d, pts, color, width=4):
    d.line(pts, fill=color, width=width, joint="curve")


def main():
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)

    d.text((40, 22), "chen_bot V1.5.0ES 配电图（4S → 15A 主保险 → P41-201A；U4/XT30 不接）",
           font=F_T, fill=TEXT)
    d.text((44, 66), "版本 V1.5.0ES ｜ 2026-12-13 ｜ 依据 V3.2 §3.1 ｜ 红=正极　黑=负极（TB-2512 单点接地）",
           font=F_S, fill=(90, 90, 90))

    # 电池与主保险
    box(d, 60, 140, 420, 110, "格氏 ACE 4S 3300mAh 30C",
        ["14.8V 标称 / 16.8V 满电", "XT60 输出，30C ≈ 99A"], GREEN)
    box(d, 60, 290, 420, 96, "15A 慢断主保险", ["串于电池正极与分线盒 DC-IN 之间"], GREEN)
    wire(d, [(270, 250), (270, 290)], POWER)

    # 分线盒
    box(d, 560, 140, 400, 250, "P41-201A 四路分线盒",
        ["1 进 4 出，≤72V / ≤40A", "单线 MAX 20A，自带 FUSE1–4",
         "FUSE1 → U1（舵机）", "FUSE2 → U2（13V 线圈）",
         "FUSE3 → U3（5V 逻辑/电机）", "FUSE4 → U4（XT30，不接）"], GREEN)
    wire(d, [(480, 330), (520, 330), (520, 260), (560, 260)], POWER)

    # 三个在用支路
    box(d, 1060, 110, 480, 90, "U1 → K2(30/87) → UBEC-8A",
        ["16.8V 经 K2 触点进 UBEC，输出 7.4V/8A"], GREEN)
    box(d, 1060, 230, 480, 90, "U2 → LM2596S → 13.0V",
        ["只给 K1/K2 线圈；输出能力随电池电压下降"], GREEN)
    box(d, 1060, 350, 480, 90, "U3 → DFR0831 → 5V/4A",
        ["逻辑 + 编码器；另经 K1(30/87) 供 TB6612 VM"], GREEN)
    for y in (155, 275, 395):
        wire(d, [(960, 265), (1010, 265), (1010, y), (1060, y)], POWER)

    # U4 未接
    box(d, 1060, 470, 480, 90, "U4 → XT30 / MC02 VIN",
        ["ES：缺 XT30 连接线 → 不接（V3.2 偏差）"], RED)

    # 负载
    box(d, 1620, 110, 520, 90, "LD-220MG 舵机（7.4V）",
        ["堵转 2.4–3A 校核；UBEC 8A 余量 ≥2.7 倍"], GREEN)
    box(d, 1620, 230, 520, 90, "急停 NC1 → K1/K2 线圈（13V）",
        ["线圈约 140mA/只；急停只切线圈"], GREEN)
    box(d, 1620, 350, 520, 90, "K1 后 5V → TB6612 VM",
        ["VM 严禁接 4S；VCC 由板载 3.3V"], GREEN)
    box(d, 1620, 470, 520, 90, "MC02 主控（逻辑）",
        ["ES 由 ST-Link 逻辑供电，不经 U4"], RED)
    for y in (155, 275, 395):
        wire(d, [(1540, y), (1620, y)], POWER)
    wire(d, [(1540, 515), (1620, 515)], (150, 150, 150), 3)
    d.text((1200, 575), "ST-Link V2 已确认合法入口 → MC02 逻辑供电（XT30 不接）", font=F_S, fill=(120, 120, 120))

    # 接地母排
    box(d, 300, 700, 700, 300, "TB-2512 共地母排（位 1–11 短接）",
        ["位1 ← 电池负极（14AWG，单点）", "位2 LM2596S OUT−　位3 DFR0831 OUT−",
         "位4 UBEC OUT−　位5 ULN2003A GND", "位6 TB6612 GND　位7 舵机黑",
         "位8 编码器 GND ×2　位9 USB-UART GND", "位10 急停 NC2 回路 / 再使能回路",
         "位11 BLE GND"], GROUND)
    wire(d, [(210, 386), (210, 850), (300, 850)], GROUND)
    wire(d, [(760, 390), (760, 700)], GROUND, 3)
    d.text((772, 520), "各支路 OUT− → 位2/3/4", font=F_S, fill=GROUND)
    d.text((772, 548), "ST-Link GND → 位9（与 USB-UART 共地）", font=F_S, fill=GROUND)

    # 硬约束
    d.rounded_rectangle([1100, 700, W - 60, 1000], radius=10, outline=RED, width=3, fill="white")
    d.text((1116, 710), "硬约束（违反即器件损坏或失去安全功能）", font=F_B, fill=RED)
    notes = [
        "C2  TB6612 VM 绝对最大 15V，必须 5V 供，严禁接 4S。",
        "C3  TB6612 VCC 必须 3.3V。",
        "C4  MC02 VIN 必须 12–24V：ES 不接 VIN，改用 ST-Link 逻辑供电。",
        "C5  LD-220MG 6–7.4V，UBEC 严禁拨 8.4V。",
        "C6  急停只切约 140mA 线圈回路，严禁切 16.8V 主回路。",
        "C7  所有 GND 汇入 TB-2512 后单点接电池负极。",
        "C8  USB-UART 桥 VCC 不接。",
        "C9  ShortSaver 仅调试期串入，确认无短路后移除。",
        "C10 编码器 5V → FT 引脚（PB4–PB7），建议串 100–330Ω。",
    ]
    y = 744
    for note in notes:
        d.text((1116, y), note, font=F_L, fill=TEXT)
        y += 27

    d.rounded_rectangle([1100, 1030, W - 60, 1190], radius=10, outline=YELLOW, width=3, fill="white")
    d.text((1116, 1040), "ES 差异与待确认", font=F_B, fill=YELLOW)
    for i, note in enumerate([
        "U4/XT30 不接 → PC4 只测板载 VIN 轨，不能代表外部 4S 电池；软件不做欠压/过压保护。",
        "替代保护：15A 主保险 + FUSE1–4 + DFR0831/UBEC/LM2596S 自身限流；软件另有堵转限时。",
        "FUSE1–4 实物安培数待拆读（V3.2 B-03）；ULN COM 取电点建议在急停之前。",
    ]):
        d.text((1116, 1074 + i * 27), note, font=F_L, fill=TEXT)

    d.text((60, 1240), "分切顺序：上电 ① 舵机 1500us → ② 人工再使能 → ③ K2 → ④ 100ms → ⑤ K1 → ⑥ STBY；"
                       "断电 ① K1 → ② 100ms → ③ K2。", font=F_L, fill=TEXT)
    d.text((60, 1272), "急停按下：NC1 断 13V → K1/K2 释放（电机与舵机失电）；主控由 ST-Link 供电，继续记录并上报。",
           font=F_L, fill=TEXT)

    OUT.mkdir(parents=True, exist_ok=True)
    png = OUT / "power_distribution_v1.5.0es.png"
    pdf = OUT / "power_distribution_v1.5.0es.pdf"
    img.save(png)
    img.save(pdf, "PDF", resolution=150.0)
    print(png)
    print(pdf)


if __name__ == "__main__":
    main()
