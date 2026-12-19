# 03 · class7 固定角度开环调试｜Keil Watch 排查流程

实测 2026-12-18 · 整理 2026-12-19 · [学习总览](../00-overview/README.md) · [SVPWM 函数推导](../01-svpwm/function.md) · [class7 实测版本](https://github.com/vn1s3iio/codex_clode/tree/d167a88/xiaobaiFOC/keil_project/class7/STM32g431_FOC)

手转电机时上位机有角度，给定 30° 却没看到电机动。排查时**每次只改变一个输入，沿途找第一个没有跟着变的变量**。

```text
① 查启动条件   Key_EnPWM → Motor_EnableFlag → 故障位
② 查指令接收   上位机 → paraset_s、CountTeta
③ 查算法输入   current_s.Ud、Uq → TetaRef → 正余弦
④ 查计算结果   Ualfa、Ubeta → sector → epwm1～3
⑤ 查硬件指令   CCR1～3、PA11
⑥ 查实际响应   Ia、Ib、Ic → encoderCount
⑦ 对比启停来源   实体按键和上位机 → Key_EnPWM
```

## 0 · 打开 Keil，先让程序跑起来

1. 断开动力电源，保留调试供电。F7 编译，确认板上固件与工程一致。Ctrl + F5 进入 Debug，按 F5 全速运行。
2. 打开 **View → Watch Windows → Watch 1**，在 `<Enter expression>` 逐行输入下方变量。勾选 **View → Periodic Window Update**。数值显示为 0x 开头时，右键切换为十进制。
3. 连接串口上位机。手转电机看 `encoderCount`，确认 Watch 在刷新。上位机跟着变化说明数据能回传，下发命令还要单独验证。

> **安全**　带电时避免停在断点或单步，CPU 暂停后 TIM1 仍可能输出。接动力前确认启动请求、Ud、Uq 都为 0。实测版本在校准阶段会主动使能驱动，母线恢复后也可能重新启动。先限流，备好硬件断电手段，按电机允许电流短时测试。勿强改保护位。

## 1 · Watch 1 先看启动条件

[KeyPro()](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Function/User/User.c#L196) 处理按键，[Adcpro()](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motorlib.c#L41) 检查母线和零偏。下面是三次截图里的状态。

| Watch 变量 | 仅调试供电、已按键 | 接动力后待机 | 30° 使能 |
|---|---:|---:|---:|
| `motorflag_s.Key_EnPWM` | 1 | 0 | 1 |
| `motorflag_s.Motor_EnableFlag` | 0 | 1 | 1 |
| `motorflag_s.ERR_OVERCURRENT` | 0 | 0 | 0 |
| `motorflag_s.ERR_UDC` | 1 | 0 | 0 |
| `adcvalue_s.Udc` | 0.06 V | 12.31 V | 13.60 V |
| `adcvalue_s.adcstateflag` | 0 | 2 | 2 |
| `adcvalue_s.ADCcount` | 0 | 0 | 0 |

**第一次卡在 Motor_EnableFlag = 0。** 当时没接动力电源，欠压保护符合预期。按键请求与系统准备状态要分开看。

- **母线电压异常**　先核对实际供电。若实测为 12 V 而 Watch 接近 0，查 `aADCxINJConvertedData[3]`（约 596）和 `adcvalue_s.gain_udc`（25）。换算为原始值 × 3.3 ÷ 4096 × 25。
- **校准未完成**　程序要求 7 V < Udc < 17 V。状态 0 为未开始，1 为累计 5000 次采样，2 为完成。**计数为 0 既可能是没开始，也可能是刚完成**。若一直为 1，观察计数是否增长、母线是否反复越界。
- **过流为 1**　先断动力，查相电流和零偏。该版本会锁存过流，不能靠再按一次启动键排除故障。

## 2 · Watch 1 核对角度和电压给定

先保持失能。只改角度，确认给定进入控制程序，再改电压。以下为本次记录，0.5 V 仅是实验指令。

| 上位机输入 | 接收变量 | 控制程序实际使用 |
|---|---|---|
| 固定角度 | `motorflag_s.Theta_mode` = 2 | `ThetaPro()` 走固定角度分支 |
| 30° | `theta_s.CountTeta` = 30 | `theta_s.TetaRef` = 30 |
| d 轴电压 | `paraset_s.openloop_Udref` = 0.5 | `current_s.Ud` = 0.5 |
| q 轴电压 | `paraset_s.openloop_Uqref` = 0 | `current_s.Uq` = 0 |

**第二次卡在角度已到 30°，但 Ud、Uq 都为 0。** 此时矢量长度为零，`sector = 0`，三路计算值都是 4200。只改角度不会产生有效电压。

[串口接收](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Function/User/Comm_usart.c#L210)写入给定值，[motor_control()](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motor.c#L80) 每轮复制。直接改 Watch 里的 `current_s.Ud` 会被覆盖。

```c
current_s.Ud = paraset_s.openloop_Udref;
current_s.Uq = paraset_s.openloop_Uqref;
```

## 3 · Watch 2 对照计算值和硬件指令

保持 Ud = 0.5 V、Uq = 0 V。先在待机时看软件计算，再比较两次使能时的截图。

| Watch 表达式 | 30° 使能 | 90° 使能 |
|---|---:|---:|
| `theta_s.Sin_Teta` | 2047 | 4096 |
| `theta_s.Cos_Teta` | 3547 | 0 |
| `epwm_s.Udref` | 606 | 606 |
| `epwm_s.Uqref` | 0 | 0 |
| `epwm_s.Ualfa` | 524 | 0 |
| `epwm_s.Ubeta` | 302 | 606 |
| `epwm_s.sector`（程序编码） | 3 | 1 |
| `epwm_s.epwm1` → `TIM1->CCR1` | 3898 → 3898 | 4200 → 4200 |
| `epwm_s.epwm2` → `TIM1->CCR2` | 4200 → 4200 | 3897 → 3897 |
| `epwm_s.epwm3` → `TIM1->CCR3` | 4502 → 4502 | 4503 → 4503 |
| `(GPIOA->ODR >> 11) & 1` | 1 | 1 |

箭头两边分别加进 Watch。计算按 12 V 定标，0.5 × 8400 × √3 ÷ 12 取整为 606。实际母线约 13.6 V，不能把 0.5 V 当成实测绕组电压。

- **epwm 变化，CCR 都是 4200**　校准完成、正常待机时符合预期。若已请求启动，回到第 1 步查允许条件，再查 [输出分支](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motor.c#L88)。
- **CCR 一致，PA11 为 1**　已写入定时器并发出使能命令。实际引脚波形仍需示波器确认，下一步先看电流。

## 4 · 用相电流和编码器确认实际响应

| Watch 变量 | 30° | 90° |
|---|---:|---:|
| `current_s.Ia` | +1.18 A | −0.03 A |
| `current_s.Ib` | −0.05 A | +1.13 A |
| `current_s.Ic` | −1.15 A | −1.13 A |

接近零的电流从 B 相换到 A 相，三相之和都接近零，符合静止时电流方向随给定变化的预期。**有电流还不能证明转子移动。**

保持同一次使能，对比每一步稳定后的 `encoderCount`。7 对极、每圈 16384 个计数，电角度增加 60°，理想跟随时机械角增加 60° ÷ 7 ≈ 8.57°，计数变化约 390。此前 11728 是失能读数，12250 是使能读数，差值 522 不能直接用来算定位误差。

| 实机现象 | 判断依据 |
|---|---|
| 同一角度重复启停，肉眼看不出动作 | 转子可能已接近对齐位置。改目标角度，再看位置变化。 |
| 0° → 10° → … → 360°，每步逆时针挪一点 | 每步理想机械角仅 1.43°，约 65 个计数。这次连续跟随验证了开环定向。 |
| 360° 直接跳到 600°，顺时针回转 | 600° 与 240° 同向，最近方向差为 −120°。直接给终点与逐步经过中间角度，转动路径可能不同。 |
| 电机继续正转，但实际电角度曲线突然下降 | 先查 359° → 0° 回绕。上位机同时看 [00] 给定电角度、[01] 实际电角度、[08] 机械角度，用编码器确认方向。 |

**结束测试**　失能后核对 `Key_EnPWM = 0`、PA11 输出位为 0、正常待机三路 CCR 回到 4200，确认电流回到零附近，再断动力。

## 5 · 最后排查上位机启停

实体按键使能后，电机能跟随角度变化。换成上位机点击“启动”，电机却没反应。此时已验证过 SVPWM 和电机响应，重点查两种操作能否改变同一个 `motorflag_s.Key_EnPWM`。

**查到的差异**　按键在 `KeyPro()` 里直接翻转启动请求。上位机通过整数表写入，实测版本的 [parameter_init()](../../xiaobaiFOC/keil_project/class7/STM32g431_FOC/Motor/Motor.c#L39) 缺少 `data_Arr16[0]`（启停）和 `[1]`（控制模式）的绑定。Ud 用的是另一张浮点表 `fdata_Arr[0]`，所以能写 Ud 也不能证明启停命令生效。

**复测方法**　断开动力、保留调试供电。补齐绑定后，分别用实体按键和上位机执行启动、停止，观察 Watch 中的 `Key_EnPWM` 是否都按 0 → 1 → 0 变化。

**另一个待验证的风险**　`writeCD` 冷却期间可能跳过写入却仍返回指令值。界面显示“写入成功”时也要核对 Watch。停止命令未验证可靠前，不依赖上位机停机。
