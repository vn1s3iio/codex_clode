# SVPWM · 从开关状态到作用时间

整理日期 2026-12-17 · 更新 2026-12-18 · [返回总览](../00-overview/README.md) · [SVPWM() 函数图解](function.md)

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

## 4　六扇区作用时间公式

从 α 轴正方向逆时针量角。**T₁ 对应扇区起始边，T₂ 对应终止边。** 例如第二扇区由 V₂（60°）和 V₃（120°）合成。

设目标矢量幅值为 U、方向为 φ，横纵分量分别为 Uα = U cos φ、Uβ = U sin φ。以第二扇区的 T₂ 为例，展开角度得

```math
T_2=\frac{\sqrt{3}T_s}{U_{dc}}U\sin(\varphi-60^\circ)
```

```math
=\frac{\sqrt{3}T_s}{U_{dc}}
\left(\frac{U_\beta}{2}-\frac{\sqrt{3}U_\alpha}{2}\right)
```

**六扇区最终公式**　每行的两个矢量依次对应 T₁、T₂。直接代入横纵分量、母线电压和周期即可。

| 扇区 | T₁ | T₂ |
|---|---|---|
| Ⅰ　0°～60°<br>V₁、V₂ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(\frac{\sqrt{3}U_\alpha}{2}-\frac{U_\beta}{2}\right)$ | $\frac{\sqrt{3}T_s}{U_{dc}}U_\beta$ |
| Ⅱ　60°～120°<br>V₂、V₃ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(\frac{\sqrt{3}U_\alpha}{2}+\frac{U_\beta}{2}\right)$ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(\frac{U_\beta}{2}-\frac{\sqrt{3}U_\alpha}{2}\right)$ |
| Ⅲ　120°～180°<br>V₃、V₄ | $\frac{\sqrt{3}T_s}{U_{dc}}U_\beta$ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(-\frac{\sqrt{3}U_\alpha}{2}-\frac{U_\beta}{2}\right)$ |
| Ⅳ　180°～240°<br>V₄、V₅ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(\frac{U_\beta}{2}-\frac{\sqrt{3}U_\alpha}{2}\right)$ | $-\frac{\sqrt{3}T_s}{U_{dc}}U_\beta$ |
| Ⅴ　240°～300°<br>V₅、V₆ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(-\frac{\sqrt{3}U_\alpha}{2}-\frac{U_\beta}{2}\right)$ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(\frac{\sqrt{3}U_\alpha}{2}-\frac{U_\beta}{2}\right)$ |
| Ⅵ　300°～360°<br>V₆、V₁ | $-\frac{\sqrt{3}T_s}{U_{dc}}U_\beta$ | $\frac{\sqrt{3}T_s}{U_{dc}}\left(\frac{\sqrt{3}U_\alpha}{2}+\frac{U_\beta}{2}\right)$ |

零矢量作用时间为 T₀ = Ts − T₁ − T₂。若 T₀ < 0，目标超出六边形，按 Ts / (T₁ + T₂) 等比例缩短两段时间，令 T₀ = 0。
