# SVPWM() · 从电压矢量到三路 PWM

2026-12-18 · [返回原理](README.md) · [学习总览](../00-overview/README.md) · [class7 源码](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motorlib.c#L298)

**目标：在 12 V 母线上合成 0.5 V ∠30° 的平均电压矢量。**

```c
SVPWM(&current_s, &theta_s, PWM_PERIOD, &epwm_s);
```

| 传入参数 | 本次调用 |
|---|---|
| `current_s` | Ud = 0.5 V，Uq = 0，矢量沿 d 轴 |
| `theta_s` | d 轴电角度 30°，Sin_Teta = 2047，Cos_Teta = 3547 |
| `pwm_count` | TIM1 计数上限 N = 8400 |
| `epwm_s` | 保存中间结果和三相比较值 |

下文用 class7 在电脑上的试算值。正弦、余弦放大 4096 倍后取整数。sin 30° 理论上得到 2048，本次浮点计算后截断为 2047。

## 1　电压定标 → Udref、Uqref

[原理第 3 节](README.md) 用周期算作用时间。代码把周期换成计数上限 N，提前乘上两条公式共有的系数。

```math
\frac{\sqrt{3}T_s}{U_{dc}}
\quad\longrightarrow\quad
\frac{\sqrt{3}N}{U_{dc}}
```

两个轴使用同一系数，方向保持不变。
```math
U_{d,ref}=\frac{\sqrt{3}N}{U_{dc}}U_d
\qquad
U_{q,ref}=\frac{\sqrt{3}N}{U_{dc}}U_q
```

代入母线电压 12 V 和 N = 8400，截去小数部分。

```c
Udref = (int32_t)(0.5f * 8400 * 1.73205f / 12);  // 606
Uqref = 0;
```

## 2　反 Park 变换 → Ualfa、Ubeta

θ 是从 α 轴逆时针转到 d 轴的电角度。反 Park 变换把旋转坐标系下的电压分解到固定的 α、β 轴。
```math
\begin{aligned}
U_\alpha &= U_d\cos\theta-U_q\sin\theta\\
U_\beta  &= U_d\sin\theta+U_q\cos\theta
\end{aligned}
```

本例 Uq = 0，代入 0.5 V 和 30°，得到以伏特为单位的目标分量。
```math
\begin{aligned}
U_\alpha &= \frac{1}{2}\cos30^\circ=\frac{\sqrt{3}}{4}\,\mathrm{V}\\
U_\beta &= \frac{1}{2}\sin30^\circ=\frac{1}{4}\,\mathrm{V}
\end{aligned}
```

代码把同一组公式用于已定标的 Udref、Uqref，得到计数尺度下的 Ualfa、Ubeta。`>> 12` 抵消正余弦放大的 4096 倍。

```c
Ualfa = (606 * 3547) >> 12;  // 524
Ubeta = (606 * 2047) >> 12;  // 302
```

## 3　计算投影 → Va、Vb、Vc

把第 1 步的公共系数提出来，[原理第 4 节](README.md) 六扇区公式的投影部分就能归为以下三项及其相反数。这里 x = Ualfa，y = Ubeta。

```math
\begin{aligned}
V_a &= y \\
V_b &= \frac{\sqrt{3}}{2}x-\frac{y}{2} \\
V_c &= -\frac{\sqrt{3}}{2}x-\frac{y}{2}
\end{aligned}
```

代码用 0x0ddb（3547）除以 4096 近似 √3/2。代入后，水平投影为 453，竖直分量的一半为 151。

```c
Va = 302;          //  302
Vb = -151 + 453;   //  302
Vc = -151 - 453;   // -604
```

## 4　按投影正负判断扇区 → sector

Va、Vb 为正，Vc 为负，所以 A = 1、B = 1、C = 0。

```c
sector = A + (B << 1) + (C << 2);  // 1 + 2 + 0 = 3
```

**第一扇区对应 case 3。** 这里的 A、B、C 记录投影符号，桥臂的开关状态由后面的切换顺序决定。

## 5　第一次 switch → 两个矢量各用多久

30° 在 V₁（0°）和 V₂（60°）正中间。把原理篇的作用时间换成计数值，两段应当等长。
```math
\begin{aligned}
t_1 &= \frac{T_1}{T_s}N=\frac{\sqrt{3}}{2}x-\frac{y}{2}=V_b\\
t_2 &= \frac{T_2}{T_s}N=y=V_a
\end{aligned}
```

```c
case 3:
    epwm->t1 = epwm->Vb;  // V₁ 用 302
    epwm->t2 = epwm->Va;  // V₂ 用 302
    break;
```

**过调制检查**　302 + 302 = 604，小于 8400，跳过等比例缩短。剩下 8400 − 604 = **7796**，分给两个零矢量。

## 6　累计作用时间 → 三个切换时刻

定时器向上计数时，先用一半零矢量时间，再依次加上 t1 和 t2。
```math
\begin{aligned}
t_{aon}&=\frac{N-t_1-t_2}{2}\\
t_{bon}&=t_{aon}+t_1\\
t_{con}&=t_{bon}+t_2
\end{aligned}
```

```c
taon = (8400 - 302 - 302) >> 1;  // 3898
tbon = 3898 + 302;               // 4200
tcon = 4200 + 302;               // 4502
```

**相邻切换时刻的差，就是有效矢量的作用长度。**

```text
计数值  0         3898     4200     4502         8400
        │          │        │        │            │
状态    ├── 000 ───┼─ 100 ──┼─ 110 ──┼─── 111 ────┤
矢量    │    V₀    │   V₁   │   V₂   │     V₇     │
计数    │   3898   │  302   │  302   │    3898    │
```

## 7　第二次 switch → 把时刻分给三相

从 000 到 100，A 先开。到 110，B 再开。到 111，C 最后开。每次只切换一个桥臂。

```c
case 3:
    epwm->epwm1 = epwm->taon;  // A → 3898
    epwm->epwm2 = epwm->tbon;  // B → 4200
    epwm->epwm3 = epwm->tcon;  // C → 4502
    break;
```

函数到这里结束。输出使能后，[Motor.c](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motor.c#L76) 将三个结果写入 TIM1。中心对齐计数从 8400 折返，自动走完七段。

```text
000 → 100 → 110 → 111 → 110 → 100 → 000
```

## 8　用三相电压核对目标

[本工程的 PWM2 配置](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Src/tim.c) 下，以 A 相为例，先算主通道占空比，再减去中性点电压。
```math
\begin{aligned}
D_A &= 1-\frac{\mathrm{CCR}_1}{N}\\
U_N &= U_{dc}\frac{D_A+D_B+D_C}{3}\\
U_A &= U_{dc}D_A-U_N
\end{aligned}
```

本例中性点平均电压为 6 V。B、C 相同理。

| 相 | CCR | 桥臂平均电压 | 绕组平均电压 |
|---|---:|---:|---:|
| A | 3898 | 6.431 V | +0.431 V |
| B | 4200 | 6.000 V | 0 V |
| C | 4502 | 5.569 V | −0.431 V |

目标 0.5 V ∠30° 的三相投影为 **(+0.433，0，−0.433) V**。与上表相差约 2 mV，来自定点取整。保持这个角度时，定时器反复输出同一组七段波形，平均电压矢量固定在 30° 附近。

[实机调试 · 从比较值到转子跟随](../03-class7-debug/README.md)
