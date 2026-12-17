#include "main.h"

void MainLoop(void); //主循环
void SysInit(void);
void hardware_init(void);  //初始化
void Set_SVPWM_Compare(int16_t c1,int16_t c2,int16_t c3);

#define LED1_GPIO_Port GPIOB
#define LED1_Pin GPIO_PIN_11
#define KEY1_GPIO_Port GPIOA  //在main.h里有定义，但是大小写不一样
#define KEY1_Pin GPIO_PIN_4
