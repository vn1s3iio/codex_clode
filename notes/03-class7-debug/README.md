# 03 · 从“电机没动”到看见转子跟随

2026-12-18 · [学习总览](../00-overview/README.md) · [SVPWM 函数推导](../01-svpwm/function.md) · [class7 实测版本](https://github.com/vn1s3iio/codex_clode/tree/d167a88/xiaobaiFOC/keil_project/class7/STM32g431_FOC)

上位机能读到手转电机的角度，给定 30° 却看不出动作。最后保持使能，每次增加 10°，看见转子一步一步逆时针跟随。**固定角度给定决定磁场指向哪里，转子移动多少还取决于它原来在哪里。**

```text
上位机写入 → 角度和电压 → SVPWM 算出比较值
                               ↓
按键请求 + 校准完成 + 无故障 → 写 CCR、使能驱动
                               ↓
                      看相电流 → 看编码器
```

Keil 进入 Debug 后按 F5 全速运行，打开 Watch 和 Periodic Window Update。手转能看到角度变化，只验证了数据回传。下发是否成功，要看单片机里的给定值。

> 带电时避免断点和单步，CPU 暂停后 TIM1 仍可能输出。接通动力前先清除启动请求和电压给定。固定角度下电机静止也会发热，按电机额定值限流、短时测试，结束后失能。下文的 0.5 V 是实测给定值。

## 1 · 按键已按下，驱动为什么没开

[KeyPro()](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Function/User/User.c#L196) 翻转 `Key_EnPWM`，LED2 显示请求。[Adcpro()](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motorlib.c#L43) 判断母线电压和校准状态。

| Watch | 未接动力，已按键 | 接电后待机 |
|---|---:|---:|
| motorflag_s.Key_EnPWM | 1 | 0 |
| adcvalue_s.Udc | 0.06 V | 12.31 V |
| motorflag_s.ERR_UDC | 1 | 0 |
| adcvalue_s.adcstateflag | 0 | 2 |
| adcvalue_s.ADCcount | 0 | 0 |
| motorflag_s.Motor_EnableFlag | 0 | 1 |

程序要求 7 V < Udc < 17 V。未接动力时欠压符合预期。接电后，零偏校准累计 5000 次采样，再进入状态 2。**同样是 ADCcount = 0，状态 0 表示没开始，状态 2 表示已完成并清零。**

本次 `ERR_OVERCURRENT = 0`。固定角度模式直接用给定角，不依赖编码器找零。这里无需靠补写 `ZeroPro()` 或强改使能标志来排故。

## 2 · 角度到了，电压还没到

`Theta_mode = 2`，`CountTeta = TetaRef = 30°`，正余弦定点值为 2047、3547。此时 Ud、Uq 都为 0，反 Park 变换后两个分量仍为 0。扇区码为 0，三路比较值都是 4200，绕组平均线电压为零。

[上位机写入](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Function/User/Comm_usart.c#L219)后，[motor_control()](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motor.c#L80) 每轮都会重新赋值。

```c
current_s.Ud = paraset_s.openloop_Udref;
current_s.Uq = paraset_s.openloop_Uqref;
```

只改 Watch 里的 `current_s.Ud` 会被覆盖。通过上位机写入 Ud = 0.5 V、Uq = 0 V，确认给定值和控制变量一致，再看 `epwm_s`。即使还没启动，也能先验证计算。

## 3 · 从软件计算追到绕组电流

保持 Ud、Uq 不变，只改电角度。两次使能时，PA11 输出位均为 1，软件过流和母线故障标志均为 0。

| Watch 实测 | 30° | 90° |
|---|---:|---:|
| epwm_s.Ualfa / Ubeta（计数） | 524 / 302 | 0 / 606 |
| epwm_s.sector（程序编码） | 3 | 1 |
| epwm_s.epwm1～3 | 3898 / 4200 / 4502 | 4200 / 3897 / 4503 |
| TIM1 的 CCR1～3 | 3898 / 4200 / 4502 | 4200 / 3897 / 4503 |
| current_s.Ia（A） | +1.18 | −0.03 |
| current_s.Ib（A） | −0.05 | +1.13 |
| current_s.Ic（A） | −1.15 | −1.13 |

- **比较值一致**说明程序已写入定时器。`(GPIOA->ODR >> 11) & 1` 读到 1，说明单片机发出了使能命令。实际引脚波形还需示波器确认。
- **接近零的电流从 B 相换到 A 相**，两次三相电流之和都接近零，符合静止时电流方向随给定改变的预期。转子有没有跟随，还要看位置。
- 程序按 12 V 定标，运行时母线约 13.6 V。0.5 V 是指令，实际绕组电压不能直接照抄理论算例。

## 4 · 用连续给定验证转子跟随

电机有 7 对极，编码器每圈 16384 个计数。假设转子始终跟随，电角度变化 60° 对应机械角度变化 60° ÷ 7 ≈ 8.57°，编码器变化约 16384 × 8.57 ÷ 360 ≈ 390 个计数。

30° 截图里的 11728 是失能读数，90° 的 12250 是使能读数。两者相差 522，不能用来判定定位误差。应在同一次使能中，比较每次稳定后的 `encoderCount`。

| 实际操作 | 观察与解释 |
|---|---|
| 同一角度反复启停 | 转子若已接近对齐位置，再次使能可能几乎不动。 |
| 0° → 10° → … → 360° | 每次逆时针挪一点。每步理论上仅 1.43° 机械角，累计约 51.43°。 |
| 360° 直接跳到 600° | 实测顺时针回转。600° 与 240° 同向，从 360° 看，最近的方向差为 −120°。 |

**跳到 600° 只给了终点，逐步加到 600° 才给出了沿途方向。** 若从 360° 继续每次加 10° 到 600°，理想跟随时会沿原方向再转约 34.29° 机械角。这是理论预测。
