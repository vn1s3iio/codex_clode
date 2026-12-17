from PIL import Image, ImageDraw, ImageFont
import math
import os

OUT = os.path.dirname(os.path.abspath(__file__))
FONT = "C:/Windows/Fonts/msyh.ttc"
FONTB = "C:/Windows/Fonts/msyhbd.ttc"


def f(size, bold=False):
    return ImageFont.truetype(FONTB if bold else FONT, size)


BLACK = (25, 25, 25)
GRAY = (110, 110, 110)
LGRAY = (220, 220, 220)
BLUE = (35, 90, 200)
LBLUE = (226, 236, 252)
RED = (200, 40, 40)
GREEN = (20, 135, 70)
ORANGE = (225, 125, 20)
LYELLOW = (255, 246, 224)
WHITE = (255, 255, 255)


def center(d, xy, text, font, fill=BLACK):
    d.text(xy, text, font=font, fill=fill, anchor="mm")


def arrow(d, p1, p2, color, width=5, head=18):
    x1, y1 = p1
    x2, y2 = p2
    ang = math.atan2(y2 - y1, x2 - x1)
    xs = x2 - head * 0.85 * math.cos(ang)
    ys = y2 - head * 0.85 * math.sin(ang)
    d.line([(x1, y1), (xs, ys)], fill=color, width=width)
    a1 = ang + math.radians(150)
    a2 = ang - math.radians(150)
    d.polygon(
        [
            (x2, y2),
            (x2 + head * math.cos(a1), y2 + head * math.sin(a1)),
            (x2 + head * math.cos(a2), y2 + head * math.sin(a2)),
        ],
        fill=color,
    )


def dashed(d, p1, p2, color, width=3, dash=12, gap=8):
    x1, y1 = p1
    x2, y2 = p2
    total = math.hypot(x2 - x1, y2 - y1)
    if total == 0:
        return
    ux = (x2 - x1) / total
    uy = (y2 - y1) / total
    pos = 0.0
    while pos < total:
        end = min(pos + dash, total)
        d.line(
            [(x1 + ux * pos, y1 + uy * pos), (x1 + ux * end, y1 + uy * end)],
            fill=color,
            width=width,
        )
        pos += dash + gap


def coil(d, p1, p2, color=BLUE, width=4, turns=5, amp=16):
    x1, y1 = p1
    x2, y2 = p2
    total = math.hypot(x2 - x1, y2 - y1)
    ux = (x2 - x1) / total
    uy = (y2 - y1) / total
    nx = -uy
    ny = ux
    pts = []
    steps = 200
    for i in range(steps + 1):
        s = i / steps
        along = s * total
        off = amp * math.sin(s * turns * 2 * math.pi)
        pts.append((x1 + ux * along + nx * off, y1 + uy * along + ny * off))
    d.line(pts, fill=color, width=width, joint="curve")


def box(d, rect, fill, outline, width=3, radius=18):
    d.rounded_rectangle(rect, radius=radius, fill=fill, outline=outline, width=width)


def make_pwm_average():
    W, H = 1600, 900
    im = Image.new("RGB", (W, H), WHITE)
    d = ImageDraw.Draw(im)
    center(d, (800, 45), "① PWM 平均电压：只会输出 0V / 12V，也能得到 3V、6V、9V", f(38, True))
    center(d, (800, 100), "一个周期内高电平占的比例叫占空比 D，平均电压 = 12V × D", f(26), GRAY)

    rows = [(0.25, "3V", 190), (0.50, "6V", 430), (0.75, "9V", 670)]
    x0, x1 = 430, 1500
    periods = 5
    period = (x1 - x0) / periods
    height = 110
    for duty, avg, ytop in rows:
        ybot = ytop + height
        for k in range(periods):
            xs = x0 + k * period
            xd = xs + duty * period
            xe = xs + period
            d.line([(xs, ytop), (xd, ytop)], fill=BLUE, width=5)
            d.line([(xd, ytop), (xd, ybot)], fill=BLUE, width=5)
            d.line([(xd, ybot), (xe, ybot)], fill=BLUE, width=5)
            if k < periods - 1:
                d.line([(xe, ybot), (xe, ytop)], fill=BLUE, width=5)
        yavg = ytop + height * (1 - duty)
        dashed(d, (x0 - 10, yavg), (x1 + 10, yavg), RED, width=3, dash=14, gap=8)
        d.text((60, ytop - 16), f"占空比 {int(duty*100)}%", font=f(30, True), fill=BLACK)
        d.text((60, ytop + 34), f"平均 {avg}", font=f(28), fill=RED)
        d.text((x1 + 26, yavg - 18), f"{avg}", font=f(28, True), fill=RED)
        if duty == 0.25:
            d.text((x0 - 70, ytop - 18), "12V", font=f(24), fill=GRAY)
            d.text((x0 - 70, ybot - 18), "0V", font=f(24), fill=GRAY)
    d.text((430, 835), "0", font=f(24), fill=GRAY)
    d.text((1460, 835), "时间", font=f(24), fill=GRAY)
    im.save(os.path.join(OUT, "01_pwm_average.png"))


def make_inverter_star():
    W, H = 1700, 1000
    im = Image.new("RGB", (W, H), WHITE)
    d = ImageDraw.Draw(im)
    center(d, (850, 45), "② 三相桥的一个开关状态：以 100 为例", f(40, True))

    top_y, bot_y = 160, 830
    rail_x0, rail_x1 = 90, 760
    d.line([(rail_x0, top_y), (rail_x1, top_y)], fill=BLACK, width=5)
    d.line([(rail_x0, bot_y), (rail_x1, bot_y)], fill=BLACK, width=5)
    d.text((70, top_y - 50), "+Udc = 12V", font=f(26, True), fill=RED)
    d.text((70, bot_y + 16), "0V", font=f(26, True), fill=BLACK)

    xs = [260, 480, 700]
    names = ["A", "B", "C"]
    states = [  # (top on, bottom on)
        (True, False),
        (False, True),
        (False, True),
    ]
    mid_y = 495
    for x, name, (top_on, bot_on) in zip(xs, names, states):
        # rails -> switches -> midpoint
        d.line([(x, top_y), (x, 250)], fill=BLACK, width=4)
        d.line([(x, 370), (x, 620)], fill=BLACK, width=4)
        d.line([(x, 740), (x, bot_y)], fill=BLACK, width=4)
        # top switch
        fill = RED if top_on else (245, 245, 245)
        txtc = WHITE if top_on else GRAY
        box(d, (x - 55, 250, x + 55, 370), fill, BLACK)
        center(d, (x, 288), f"S{name.lower()} 上管", f(21, True), txtc)
        center(d, (x, 332), "导通" if top_on else "关断", f(24, True), txtc)
        # bottom switch
        fill = RED if bot_on else (245, 245, 245)
        txtc = WHITE if bot_on else GRAY
        box(d, (x - 55, 620, x + 55, 740), fill, BLACK)
        center(d, (x, 658), f"S{name.lower()} 下管", f(21, True), txtc)
        center(d, (x, 702), "导通" if bot_on else "关断", f(24, True), txtc)
        # midpoint node
        d.ellipse((x - 10, mid_y - 10, x + 10, mid_y + 10), fill=BLUE, outline=BLUE)
        d.text((x - 30, mid_y - 38), name, font=f(30, True), fill=BLUE)
        if top_on:
            arrow(d, (x + 58, 330), (x + 58, 430), RED, width=4, head=14)
        else:
            arrow(d, (x + 58, 670), (x + 58, 570), BLUE, width=4, head=14)
    center(d, (430, 905), "开关状态 (Sa,Sb,Sc) = (1,0,0)：A 相上管导通，B、C 相下管导通", f(24), BLACK)

    # right: star connection
    box(d, (900, 120, 1630, 900), (250, 252, 255), LGRAY, width=2, radius=24)
    center(d, (1265, 160), "电机三相绕组（星形连接）", f(28, True), BLACK)
    N = (1265, 430)
    A = (1040, 300)
    B = (1265, 260)
    C = (1490, 300)
    for P, lab, volt, color in [
        (A, "A", "+8V", RED),
        (B, "B", "-4V", BLUE),
        (C, "C", "-4V", BLUE),
    ]:
        coil(d, P, N, color=BLUE, width=4, turns=5, amp=12)
        d.ellipse((P[0] - 9, P[1] - 9, P[0] + 9, P[1] + 9), fill=color)
        if lab == "B":
            d.text((P[0] + 20, P[1] - 42), f"{lab} 相 {volt}", font=f(25, True), fill=color)
        else:
            d.text((P[0] - 65, P[1] - 45), f"{lab} 相 {volt}", font=f(25, True), fill=color)
    d.ellipse((N[0] - 12, N[1] - 12, N[0] + 12, N[1] + 12), fill=BLACK)
    d.text((N[0] + 20, N[1] - 12), "中性点 N：4V", font=f(25, True), fill=BLACK)

    lines = [
        "为什么不是 12V、0V、0V？",
        "电机绕组星形连接，中性点电位会自己浮动：",
        "Vn = (12 + 0 + 0) / 3 = 4V",
        "Van = 12 - 4 = +8V",
        "Vbn = 0 - 4 = -4V",
        "Vcn = 0 - 4 = -4V",
        "",
        "一般式：Van = Udc × (2Sa - Sb - Sc) / 3",
    ]
    y = 525
    for i, t in enumerate(lines):
        if t == "":
            y += 12
            continue
        d.text((940, y), t, font=f(24, i == 0), fill=BLACK if i == 0 else (45, 45, 45))
        y += 40
    center(d, (1265, 855), "→ 100 状态产生一个 8V、方向 0° 的电压矢量", f(24, True), RED)
    im.save(os.path.join(OUT, "02_inverter_star.png"))


def make_hexagon():
    W, H = 1500, 1200
    im = Image.new("RGB", (W, H), WHITE)
    d = ImageDraw.Draw(im)
    center(d, (750, 45), "③ 八个开关状态 = 六边形 + 中心零矢量", f(40, True))
    center(d, (750, 100), "六个有效矢量幅值都是 2/3·Udc ≈ 8V，方向相隔 60°；000 和 111 是零矢量", f(24), GRAY)

    cx, cy, R = 750, 570, 330
    verts = []
    for k in range(6):
        ang = math.radians(60 * k)
        verts.append((cx + R * math.cos(ang), cy - R * math.sin(ang)))
    labels = ["V1 (100)", "V2 (110)", "V3 (010)", "V4 (011)", "V5 (001)", "V6 (101)"]

    # shade 0-60 sector
    d.polygon([(cx, cy), verts[0], verts[1]], fill=LYELLOW)
    d.polygon(verts, outline=GRAY, width=4)
    # axes
    dashed(d, (cx - R - 40, cy), (cx + R + 40, cy), LGRAY, width=2)
    dashed(d, (cx, cy - R - 40), (cx, cy + R + 40), LGRAY, width=2)

    for k, (vx, vy) in enumerate(verts):
        arrow(d, (cx, cy), (vx, vy), BLUE, width=5, head=18)
        ang = math.radians(60 * k)
        tx = vx + 75 * math.cos(ang)
        ty = vy - 75 * math.sin(ang)
        center(d, (tx, ty), labels[k], f(24, True), BLUE)

    # target vector at 30 deg
    tlen = 190
    ang = math.radians(30)
    tip = (cx + tlen * math.cos(ang), cy - tlen * math.sin(ang))
    # components of tip along V1 (0 deg) and V2 (60 deg)
    a = tlen / (2 * R * math.cos(math.radians(30)))  # coefficient along V1 unit
    # a*R along V1, a*R along V2
    p1 = (cx + a * R, cy)
    p2 = (cx + a * R * 0.5, cy - a * R * math.sqrt(3) / 2)
    # small parallelogram showing the composition
    d.polygon([(cx, cy), p1, tip, p2], fill=(255, 232, 190))
    dashed(d, (cx, cy), p1, ORANGE, width=4)
    dashed(d, (cx, cy), p2, ORANGE, width=4)
    dashed(d, p1, tip, ORANGE, width=4)
    dashed(d, p2, tip, ORANGE, width=4)
    arrow(d, (cx, cy), tip, RED, width=6, head=20)
    center(d, (tip[0] + 35, tip[1] - 52), "Uref", f(28, True), RED)
    d.ellipse((cx - 8, cy - 8, cx + 8, cy + 8), fill=BLACK)
    # legend in the empty top-left area
    d.ellipse((100, 175, 124, 199), fill=BLACK)
    d.text((140, 174), "中心黑点：零矢量 000 / 111", font=f(22), fill=BLACK)
    d.line([(100, 222), (124, 222)], fill=RED, width=5)
    d.text((140, 207), "红色箭头：目标参考矢量 Uref", font=f(22), fill=BLACK)
    d.line([(100, 258), (124, 258)], fill=ORANGE, width=4)
    d.text((140, 243), "橙色虚线：矢量分解的两条边", font=f(22), fill=BLACK)
    d.text((140, 279), "a = T1/Ts，b = T2/Ts；其余时间用零矢量", font=f(22), fill=BLACK)

    box(d, (90, 945, 1410, 1160), LBLUE, (170, 190, 230), width=2, radius=24)
    d.text((125, 975), "伏秒平衡（0°~60° 扇区，代码里叫 sector 3）：", font=f(27, True), fill=BLACK)
    d.text((125, 1022), "Uref · Ts = V1 · T1 + V2 · T2 + 0 · T0        T0 = Ts - T1 - T2", font=f(25), fill=BLACK)
    d.text((125, 1070), "T1 = (√3·Ts / Udc) · (√3/2·Uα - 1/2·Uβ)        T2 = (√3·Ts / Udc) · Uβ", font=f(25), fill=BLACK)
    d.text((125, 1117), "其他扇区只是把 Uα、Uβ 旋转 60° 后套用同样公式；代码里用 Va、Vb、Vc 的正负号判断扇区。", font=f(22), fill=GRAY)
    im.save(os.path.join(OUT, "03_hexagon.png"))


def make_pwm_waveforms():
    W, H = 1700, 1250
    im = Image.new("RGB", (W, H), WHITE)
    d = ImageDraw.Draw(im)
    center(d, (850, 45), "④ 中心对齐 PWM：比较值越小，高电平越宽（PWM mode 2）", f(38, True))
    center(d, (850, 95), "TIM1：ARR=8400，10 kHz；CNT 从 0 数到 8400 再回到 0", f(24), GRAY)
    center(d, (850, 132), "PWM mode 2：CNT ≥ CCR 时输出高 → 比较值越小，高电平越宽", f(24), GRAY)

    x0, x1 = 260, 1450
    xc = (x0 + x1) // 2
    ybot, ytop = 590, 190
    d.line([(x0, ybot), (x1, ybot)], fill=GRAY, width=2)
    d.line([(x0, ytop), (x0, ybot)], fill=GRAY, width=2)
    d.text((x0 - 60, ybot - 18), "0", font=f(24), fill=GRAY)
    d.text((x0 - 90, ytop - 16), "8400", font=f(24), fill=GRAY)
    d.text((x0 - 85, 330), "CNT", font=f(26, True), fill=BLUE)
    # triangle carrier
    d.line([(x0, ybot), (xc, ytop), (x1, ybot)], fill=BLUE, width=5)
    d.text((x0 - 8, ybot + 18), "0", font=f(22), fill=GRAY)
    d.text((xc - 20, ybot + 18), "Ts/2", font=f(22), fill=GRAY)
    d.text((x1 - 14, ybot + 18), "Ts", font=f(22), fill=GRAY)
    d.text((x1 - 130, ybot + 50), "一个 PWM 周期 Ts = 100us", font=f(22), fill=GRAY)

    def y_of(val):
        return ybot - (ybot - ytop) * val / 8400.0

    ccr = [(3000, "CCR1 = taon", BLUE), (4200, "CCR2 = tbon", GREEN), (5400, "CCR3 = tcon", ORANGE)]
    for val, lab, col in ccr:
        y = y_of(val)
        d.line([(x0, y), (x1, y)], fill=col, width=3)
        d.text((x1 + 16, y - 18), f"{lab} = {val}", font=f(22, True), fill=col)
    # output waveforms
    rows = [
        (3000, "A 相：CCR1=3000", 65.0, 700),
        (4200, "B 相：CCR2=4200", 50.0, 800),
        (5400, "C 相：CCR3=5400", 35.7, 900),
    ]
    half = xc - x0
    for val, lab, duty, ymid in rows:
        xs = x0 + half * val / 8400.0
        xe = x1 - half * val / 8400.0
        yhi, ylo = ymid - 25, ymid + 25
        d.text((30, ymid - 40), lab, font=f(22, True), fill=BLACK)
        d.text((30, ymid + 2), f"占空比 = (8400-{val})/8400 = {duty}%", font=f(19), fill=GRAY)
        d.line([(x0, ylo), (xs, ylo)], fill=BLACK, width=4)
        d.line([(xs, ylo), (xs, yhi)], fill=BLACK, width=4)
        d.line([(xs, yhi), (xe, yhi)], fill=BLACK, width=4)
        d.line([(xe, yhi), (xe, ylo)], fill=BLACK, width=4)
        d.line([(xe, ylo), (x1, ylo)], fill=BLACK, width=4)
        # shade high region lightly
        d.rectangle((xs, yhi, xe, ylo), fill=(245, 249, 255))
        # redraw lines on top
        d.line([(xs, yhi), (xe, yhi)], fill=BLACK, width=4)
        d.line([(x0, ylo), (xs, ylo)], fill=BLACK, width=4)
        d.line([(xe, ylo), (x1, ylo)], fill=BLACK, width=4)
        d.line([(xs, ylo), (xs, yhi)], fill=BLACK, width=4)
        d.line([(xe, yhi), (xe, ylo)], fill=BLACK, width=4)

    # seven-segment bar
    d.text((260, 1005), "七段式顺序（0°~60° 扇区）：", font=f(26, True), fill=BLACK)
    states = ["000", "100", "110", "111", "110", "100", "000"]
    widths = [0.05, 0.15, 0.25, 0.10, 0.25, 0.15, 0.05]
    times = ["T0/4", "T1/2", "T2/2", "T0/2", "T2/2", "T1/2", "T0/4"]
    cols = [
        (238, 242, 252),
        (255, 236, 190),
        (255, 214, 150),
        (225, 235, 255),
        (255, 214, 150),
        (255, 236, 190),
        (238, 242, 252),
    ]
    bx0, bx1 = 260, 1450
    by = 1055
    bh = 80
    x = bx0
    total = bx1 - bx0
    for s, w, t, c in zip(states, widths, times, cols):
        xe = x + total * w
        d.rectangle((x, by, xe, by + bh), fill=c, outline=BLACK, width=2)
        center(d, ((x + xe) / 2, by + 27), s, f(20 if w >= 0.15 else 17, True), BLACK)
        center(d, ((x + xe) / 2, by + bh + 26), t, f(18), GRAY)
        x = xe
    d.text((260, 1190), "零矢量 000/111 被拆开，PWM 波形左右对称；这就是 SVPWM 的“七段式”。", font=f(23), fill=GRAY)
    im.save(os.path.join(OUT, "04_pwm_waveforms.png"))


if __name__ == "__main__":
    make_pwm_average()
    make_inverter_star()
    make_hexagon()
    make_pwm_waveforms()
    print("done")
