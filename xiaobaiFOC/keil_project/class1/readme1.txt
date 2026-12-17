2026.11.10
实现按键扫描、点灯操作

主循环：MainLoop()
主函数：KeyPro()

1、LED2-PB12通过滴答定时器自动翻转，用到了Led_TogglePin()

2、SW1-PA4按键一按下，翻转LED2，用到了Key_Scan()、Led_disp()