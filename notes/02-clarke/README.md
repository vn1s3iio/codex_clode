# 02 · Clarke 变换为什么只用两相电流？

2026-12-17 · [返回总览](../00-overview/README.md)

三线制电机满足 Ia + Ib + Ic = 0，因此 **Ic = −Ia − Ib**。代入等幅值 Clarke 公式：

| 分量 | 三相公式 | 两相简化 |
|---|---|---|
| Iα | (2Ia − Ib − Ic) / 3 | Ia |
| Iβ | (Ib − Ic) / √3 | (Ia + 2Ib) / √3 |

例如 Ia = 4 A、Ib = 1 A、Ic = −5 A，两种算法都得到 Iα = 4 A、Iβ ≈ 3.46 A。

[G431TEST 的 Park_abctodq()](../../xiaobaiFOC/开发板配套软件V1.0.6/开发板配套软件V1.0.6/Foc/motorlib.c#L385) 先做 Clarke，再做 Park。这里的 0.57735 就是 1/√3。

```c
current->Ialfa = current->Ia;
current->Ibeta = (current->Ia + 2.0f * current->Ib) * 0.57735f;
```
