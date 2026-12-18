# SVPWM() · 从电压矢量到三路 PWM

2026-12-18 · [返回原理](README.md) · [学习总览](../00-overview/README.md) · [class7 源码](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motorlib.c#L298)

```mermaid
flowchart TD
    A["给定 Ud、Uq 和电角度 θ"] --> B["电压定标 → Udref、Uqref"]
    B --> C["按 θ 反 Park 变换<br/>得到 Ualpha、Ubeta"]
    C --> D["计算投影 Va、Vb、Vc<br/>根据正负判断扇区"]
    D --> E["选出相邻两个有效矢量<br/>计算作用时间 t1、t2"]
    E --> F["过调制时等比例缩短 t1、t2<br/>剩余时间平分给两个零矢量"]
    F --> G["累计得到三个切换时刻<br/>taon、tbon、tcon"]
    G --> H["按扇区分配 epwm1、epwm2、epwm3<br/>输出使能后写入 CCR1、CCR2、CCR3"]
    H --> I["TIM1 产生三对互补 PWM<br/>控制各桥臂上下管的通断时间"]
    I --> J["三相绕组的周期平均电压<br/>合成目标电压矢量"]
    J -->|"Ud、Uq 不变，θ 固定"| K["电压矢量方向固定<br/>PWM 仍在开关"]
    J -->|"Ud、Uq 不变，θ 匀速递增"| L["三相平均电压按正弦规律变化<br/>合成旋转电压矢量"]
    L --> M["三相电流产生旋转磁场<br/>电磁转矩驱动转子"]
    classDef math fill:#eaf2ff,stroke:#4673b7,color:#142d54
    classDef power fill:#fff4dc,stroke:#ba8121,color:#603e05
    classDef motor fill:#e2f7ef,stroke:#16856c,color:#084938
    class A,B,C,D,E,F,G math
    class H,I power
    class J,K,L,M motor
```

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

代入母线电压 12 V 和 N = 8400，截去小数部分。

```c
Udref = (int32_t)(0.5f * 8400 * 1.73205f / 12);  // 606
Uqref = 0;
```

## 2　反 Park 变换 → Ualfa、Ubeta

把 d 轴上的矢量分解到水平 α 轴和竖直 β 轴。Uqref 为零，只剩余弦项和正弦项。`>> 12` 抵消正余弦放大的 4096 倍。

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

30° 在 V₁（0°）和 V₂（60°）正中间。对照第一扇区公式，T₁ 的投影是 Vb，T₂ 的投影是 Va。

```c
case 3:
    epwm->t1 = epwm->Vb;  // V₁ 用 302
    epwm->t2 = epwm->Va;  // V₂ 用 302
    break;
```

**过调制检查**　302 + 302 = 604，小于 8400，跳过等比例缩短。剩下 8400 − 604 = **7796**，分给两个零矢量。

## 6　累计作用时间 → 三个切换时刻

定时器向上计数时，先用一半零矢量时间，再依次加上 t1 和 t2。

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

[本工程的 PWM2 配置](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Src/tim.c) 下，理想主通道占空比为 1 − CCR / 8400。桥臂平均电压等于占空比乘 12 V。按原理第 1 节，三相平均值为 6 V，减去它就得到绕组电压。

| 相 | CCR | 桥臂平均电压 | 绕组平均电压 |
|---|---:|---:|---:|
| A | 3898 | 6.431 V | +0.431 V |
| B | 4200 | 6.000 V | 0 V |
| C | 4502 | 5.569 V | −0.431 V |

目标 0.5 V ∠30° 的三相投影为 **(+0.433，0，−0.433) V**。与上表相差约 2 mV，来自定点取整。保持这个角度时，定时器反复输出同一组七段波形，平均电压矢量固定在 30° 附近。
