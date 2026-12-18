2026.12.4~15
实现：前面已知道电机转到了哪里、电流是多少。接下来要让电机按照我们的要求转动：SVPWM通过改变UVW电压占空比，而改变电压矢量，产生旋转磁场带动转子转动（TIM1负责产生互补PWM波，SVPWM负责计算三个PWM波的占空比），

CubeMx：无新配置

现象：1、给定固定角度，电机转一下
	   2、给定固定频率，形成旋转磁场，电机连续转
		  
普通任务主循环：MainLoop()
新增函数：ThetaPro()  //给定电机角度/频率模式    0 角度自增  1编码器闭环 2固定位置
		  SVPWM()   //调制PWM的CCR时间（taon,tbon,tcon），形成不同电压矢量（abc三相）
                  PWM_Enable()
		  Set_SVPWM_Compare
		  PWM_DisEnable()
		  Key_EnPWM


总结：SVPWM工作流程
	首先给定旋转坐标系下的 Ud、Uq 和电角度 θ，经过电压定标和反 Park 变换，得到静止坐标系下的 Ualpha、Ubeta。再计算三个辅助投影量 Va、Vb、Vc，根据其正负判断目标电压矢量所在的扇区，并计算相邻两个基本电压矢量的作用时间 t1、t2。经过过调制限制后，将剩余时间分配给零矢量，按照七段式 SVPWM 的排列方式，计算三个开关切换时刻 taon、tbon、tcon，根据七段式确认桥臂开关顺序分配epwm1、epwm2、epwm3，再写入三相 PWM 的CCR，从而控制三相桥臂 MOS 管的通断时间，改变三相绕组的平均电压，合成目标电压矢量。

问题1：data_Arr16[2] = &motorflag_s.Theta_mode为什么读取地址？
	答： 就是上位机该数字，data_Arr16读取，然后comm.c里面用指针解码，将数字传给motorflag_s.Theta_mode
data_Arr16[2]
┌──────────────┐
│  0x20000100  │
└──────┬───────┘
       │ 指向
       ↓
motorflag_s.Theta_mode
地址：0x20000100
┌──────────────┐
│      1       │
└──────────────┘

