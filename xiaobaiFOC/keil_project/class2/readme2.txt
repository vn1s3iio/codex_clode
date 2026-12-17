2026.12.2
实现接收数据，发送数据发到上位机

CubeMx：新配置USART,PB6-PB7；NVIC优先级；Usart的DMA勾选

主循环：MainLoop()
新增函数：SysInit();  //将主函数与初始化分开   
		  hardware_init();  //初始化
		  Commpro();   //串口处理
                  ScopeCommPro()  //示波器

1、接收数据：DMA存入receive_buff。空闲时，进入中断，把DMA中数据复制到receive_buff。主要用到中断函数USER_IRQHandler()

2、发送数据：DMA10组搬一次给串口。主要用到ScopeCommPro()