# SVPWM · 从开关状态到作用时间

整理日期 2026-12-17 · 更新 2026-12-18 · [返回总览](../00-overview/README.md)

## 1　算三相电压

母线电压 Udc = 24 V。ABC 三位分别控制三个桥臂，1 接正极，0 接负极。

![100 时 A 接正极，B、C 接负极](images/bridge.png)

对称星形绕组的中性点 N 悬空，理想情况下取三端电位的平均值。以 **100** 为例：

- N 点电位 = (24 + 0 + 0) / 3 = **8 V**
- A 相电压 = 24 − 8 = **16 V**
- B、C 相电压 = 0 − 8 = **−8 V**

下表单位为 V。N 相对母线负极，三相电压相对 N。

| 矢量 | ABC | 中性点 N | A 相 | B 相 | C 相 |
|---|:---:|---:|---:|---:|---:|
| V₀ | 000 | 0 | 0 | 0 | 0 |
| V₁ | 100 | 8 | 16 | -8 | -8 |
| V₂ | 110 | 16 | 8 | 8 | -16 |
| V₃ | 010 | 8 | -8 | 16 | -8 |
| V₄ | 011 | 16 | -16 | 8 | 8 |
| V₅ | 001 | 8 | -8 | -8 | 16 |
| V₆ | 101 | 16 | 8 | -16 | 8 |
| V₇ | 111 | 24 | 0 | 0 | 0 |

## 2　合成电压矢量

![两支斜箭头各向右贡献 4 V](images/projection.png)

100 状态下，B、C 两个负号让箭头反向。上下分量抵消，向右各贡献 8 × cos 60° = 4 V。

- 直接相加得 16 + 4 + 4 = 24 V。
- 合成箭头沿 A 轴，投影应等于 A 相的 16 V，所以乘 **16 / 24 = 2/3**。这就是等幅值 Clarke 变换。

![外接圆经过六个顶点，内切圆与六条边相切](images/circles.png)

| 半径 | 计算 | 含义 |
|---|---|---|
| 外接圆 | 2 × Udc / 3 = 16 V | 六个有效矢量的长度 |
| 内切圆 | Udc / √3 ≈ 13.86 V | 线性区最大相电压基波峰值 |

![30° 方向的极限为 16 × cos 30°](images/hex.png)

## 3　先算 T₂，再算 T₁

目标 **10 V ∠20°**，周期 Ts = 100 μs。选夹住目标的 V₁ 和 V₂。每个分量对平均电压的贡献等于该分量乘以作用时间占比。

![第一扇区的水平与竖直投影](images/axes.png)

24 V 母线下，V₁ = (16, 0) V，V₂ = (8, 8√3) V。目标的横、纵分量分别为 10 cos 20° 和 10 sin 20°。

**① 看高度。只有 V₂ 能把箭头往上抬。**

```math
U_\beta T_s = \frac{U_{dc}}{\sqrt{3}}T_2
```

```math
\boxed{T_2=\frac{\sqrt{3}\,T_s}{U_{dc}}U_\beta}
```

```math
T_2=\frac{100\times10\sin20^\circ}{8\sqrt{3}}\approx24.68\,\mu s
```

**② 看宽度。扣掉 V₂ 向右的贡献，剩下的由 V₁ 补足。**

```math
U_\alpha T_s = \frac{2U_{dc}}{3}T_1+\frac{U_{dc}}{3}T_2
```

```math
T_1=\frac{3U_\alpha T_s}{2U_{dc}}-\frac{T_2}{2}
```

代入上面的 T₂，提取和 T₂ 相同的系数。

```math
\boxed{T_1=\frac{\sqrt{3}\,T_s}{U_{dc}}
\left(\frac{\sqrt{3}}{2}U_\alpha-\frac{1}{2}U_\beta\right)}
```

```math
T_1=\frac{100\times10\cos20^\circ-8T_2}{16}\approx46.39\,\mu s
```

**③ 零矢量补足周期。** T₀ = Ts − T₁ − T₂ ≈ **28.93 μs**。

![三段累计作用时间](images/time.png)

## 4　从公式读懂 class7 的 switch

**第一步，把公共系数算一次。** 第 3 节用 Ts 算时间。代码换成 N = `pwm_count` 算计数值，x、y 对应反 Park 后的 `Ualfa`、`Ubeta`。

```math
x=\frac{\sqrt{3}\,N}{U_{dc}}U_\alpha
\qquad
y=\frac{\sqrt{3}\,N}{U_{dc}}U_\beta
```

**第二步，看第一扇区。** 把 x、y 代入第 3 节的结果，就能认出 `case 3`。

```math
\begin{aligned}
t_1&=\frac{\sqrt{3}}{2}x-\frac{1}{2}y=\mathrm{Vb}\\[5pt]
t_2&=y=\mathrm{Va}
\end{aligned}
```

**第三步，展开其他扇区。** 设 φ 为目标方向，θ 为从本扇区起始边量起的角度。起始边和终止边的作用时间分别为

```math
\begin{aligned}
K&=\frac{\sqrt{3}\,U T_s}{U_{dc}}\\
T_1&=K\sin(60^\circ-\theta)\\
T_2&=K\sin\theta
\end{aligned}
```

例如第三扇区从 120° 开始，展开 T₂ 就得到 `Vc` 的两个系数。

```math
\begin{aligned}
\sin(\varphi-120^\circ)
&=\sin\varphi\cos120^\circ-\cos\varphi\sin120^\circ\\
&=-\frac12\sin\varphi-\frac{\sqrt3}{2}\cos\varphi
\end{aligned}
```

六个扇区只需算三次投影，再按表取正负。

```math
\boxed{\begin{aligned}
\mathrm{Va}&=\phantom{-}y\\[5pt]
\mathrm{Vb}&=\phantom{-}\frac{\sqrt3}{2}x-\frac12 y\\[5pt]
\mathrm{Vc}&=-\frac{\sqrt3}{2}x-\frac12 y
\end{aligned}}
```

代码用 `(x * 0x0ddb) >> 12` 近似计算 √3 x / 2，用 `y >> 1` 计算 y / 2。

| 扇区 | case | t1（矢量） | t2（矢量） | A、B、C 比较值顺序 |
|---|---:|---|---|---|
| Ⅰ 0°～60° | 3 | Vb（V₁） | Va（V₂） | a, b, c |
| Ⅱ 60°～120° | 1 | −Vb（V₃） | −Vc（V₂） | b, a, c |
| Ⅲ 120°～180° | 5 | Va（V₃） | Vc（V₄） | c, a, b |
| Ⅳ 180°～240° | 4 | −Va（V₅） | −Vb（V₄） | c, b, a |
| Ⅴ 240°～300° | 6 | Vc（V₅） | Vb（V₆） | b, c, a |
| Ⅵ 300°～360° | 2 | −Vc（V₁） | −Va（V₆） | a, c, b |

Ⅱ、Ⅳ、Ⅵ 按开关顺序先用终止边，所以代码的 `t1` 对应 T₂，`t2` 对应 T₁。

若 t₁ + t₂ > N，先将两者同乘 N / (t₁ + t₂)。表中的 a、b、c 分别是 `taon`、`tbon`、`tcon`。

```math
a=\frac{N-t_1-t_2}{2},\quad b=a+t_1,\quad c=b+t_2
```

**跨过 60° 时，A、B 怎么交换先后？** 从 59° 靠近 60°，V₁ 的时间缩到零，a 和 b 重合。越过 60° 后，V₃ 的时间从零增加，B 相开始先于 A 相切换。

```text
         59°        60°        61°
case      3          |          1
A相       a    →    a=b    →    b
B相       b    →    a=b    →    a
C相       c    →     c     →    c
```

边界处只有 V₂ 和零矢量参与合成。实际代码按定点取整后的正负选 case。
