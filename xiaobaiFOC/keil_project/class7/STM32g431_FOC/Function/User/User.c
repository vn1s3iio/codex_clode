#include "User.h"
#include "Comm_usart.h"
#include "tim.h"
#include "adc.h"
#include "motorlib.h"
#include "drvSpi.h"
#include "motor.h"

void KeyPro(void);
void Commpro(void);

/****************************hardware参数初始化**********************************/
//ADC   参数初始
uint16_t   aADCxINJConvertedData[4];  //注入采样数组
uint16_t   aADCxConvertedData[4];			//常规采样数组
uint16_t encoderCount;                //编码器计数值

//usart   参数初始
extern DMA_HandleTypeDef hdma_usart1_rx;
extern DMA_HandleTypeDef hdma_usart1_tx;
extern UART_HandleTypeDef huart1;
extern uint8_t receive_buff[128]; 

//key  led  参数初始
__IO uint32_t  uwtick_key,uwtick_Comm;  //滴答定时器
unsigned char Key_Value,Key_Dowm,Key_Up,Key_Old;
int16_t Led1Value = 0;


//初始化
void SysInit(void)
{
	hardware_init();
	
	parameter_init();	//电机参数初始化
}
	
void hardware_init(void)
{	
	//串口初始化
	__HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);  //空闲中断使能，方便接收一大段数据
	HAL_UART_Receive_DMA(&huart1, (uint8_t*)receive_buff, 128);  //串口接收DMA使能

  //PWM_Enable()——TIM1
	HAL_TIM_Base_Start(&htim1);
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_1);
	HAL_TIMEx_PWMN_Start(&htim1,TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_2);
	HAL_TIMEx_PWMN_Start(&htim1,TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_3);
	HAL_TIMEx_PWMN_Start(&htim1,TIM_CHANNEL_3);

	__HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_1,8400/2);
	__HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_2,8400/2);
	__HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_3,8400/2);
	
	//ADC初始化
//	HAL_ADC_Start_DMA(&hadc1,(uint32_t *)aADCxConvertedData,4); //轮询
	__HAL_ADC_ENABLE_IT(&hadc1,ADC_IT_JEOC);                    //注入二选一
	HAL_ADCEx_InjectedStart(&hadc1);    //开启ADC注入采样

	//TIM3 编码器
	HAL_TIM_Encoder_Start(&htim3,TIM_CHANNEL_ALL);  //开启定时器3，选择所有通道
		__HAL_TIM_SetCounter(&htim3,0);								//初始计数值=编码器脉冲数初始为0
		HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_3);		//开启中断
}

//主循环
/**********************************Mainloop******************************/
void MainLoop(void)
{
		KeyPro();   //按键处理
	  Commpro();  //串口处理
	
}
/***********************************************************************/


/*****************  class7 PWM使能引脚控制 **********************/
void PWM_Enable(void)
{
	//打开PWM
	HAL_GPIO_WritePin(PWNEN_GPIO_Port, PWNEN_Pin, GPIO_PIN_SET);
	//HAL_GPIO_WritePin(GPIOG, GPIO_PIN_12, GPIO_PIN_RESET);  //使能为0	
}

void PWM_DisEnable(void)
{	
	 //关闭PWM
	//HAL_GPIO_WritePin(GPIOG, GPIO_PIN_12, GPIO_PIN_SET);  //失能为1
	HAL_GPIO_WritePin(PWNEN_GPIO_Port, PWNEN_Pin, GPIO_PIN_RESET);
}

/********************************class5*********************************/
//编码器中断回调
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)//IC：捕获，进入中断
{
	if(htim->Instance == TIM3)
	{
		if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_3)  //编码器Z相零点触发
		{
			__HAL_TIM_SET_COUNTER(&htim3,0);    //把 TIM3 的硬件计数器 CNT 清零
		}
	}
}

/********************************class4*********************************/
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)  //ADC注入采样的中断
{
	//ADC采样获取  三相电流和母线电压采集
	aADCxINJConvertedData[0] = hadc->Instance->JDR1;
	aADCxINJConvertedData[1] = hadc->Instance->JDR2;
	aADCxINJConvertedData[2] = hadc->Instance->JDR3;
	aADCxINJConvertedData[3] = hadc->Instance->JDR4;  //4个通道保存ADC的转化结果
	
	//class5，获取电机角度，直接保存在encoderCount里
	if(motorflag_s.Encorder == 1)    //motorflag_s.Encorder初始化在motor.c里
		encoderCount = __HAL_TIM_GET_COUNTER(&htim3);		//预留ABZ编码器
	else if(motorflag_s.Encorder == 2)
		encoderCount=AS5047_read(ANGLEUNC);   //读取磁编码器数据，即角度信息 						//SPI读编码器，线数16384 		
	
	//class6 ADC采样处理
	motor_control();
}

/********************************class3*********************************/
//串口处理
void Commpro(void)
{
	if(uwTick - uwtick_Comm<1) return; //主循环会不断调用 Commpro()，按键扫描每1ms执行一次函数
	uwtick_Comm = uwTick;	

	//示波器通信
	ScopeCommPro();	
}


/********************************class2*********************************/
//按键扫描
unsigned char Key_Scan(void)
{
	unsigned char c = 0;
	if(HAL_GPIO_ReadPin(KEY1_GPIO_Port,KEY1_Pin)==GPIO_PIN_SET)  //SW1-PA4，按下是低电平，松开是高电平，现象是SET松开瞬间翻转，RESET的话是按下瞬间翻转
		c = 1;
//	else if(HAL_GPIO_ReadPin(GPIOG,GPIO_PIN_2)==GPIO_PIN_SET)  //（另一个按键PG2）低电平松手，返回2
//		c = 2;
	return c;
}

//LED翻转
void Led_TogglePin(unsigned char c)
{	
	if(c == 1)
		HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);  //LED1-PB11，故障监督输出
	else if(c == 2)
		HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);  //LED2-PB12，点灯输出
}

//直接控制LED亮灭
void Led_disp(unsigned char c,unsigned char state)
{
  GPIO_PinState s;
  state==1?(s = GPIO_PIN_RESET):(s = GPIO_PIN_SET);
//	if(state == 1)
//    s = GPIO_PIN_RESET;  // 输出低电平，点亮
//  else
//    s = GPIO_PIN_SET;    // 输出高电平，熄灭
  //GPIO置位
  if(c == 1)
  	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, s);  //c=1--LED1,c=2--LED2
  else if(c == 2)
  	HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, s);
}

//按键和LED处理
void KeyPro(void)
{
	if(uwTick - uwtick_key<100) return;
	uwtick_key = uwTick;
  //主循环会不断调用 KeyPro()，按键扫描每100ms执行一次函数

	Key_Value = Key_Scan();
	Key_Dowm = Key_Value&(Key_Value^Key_Old);  //^按位异或
	Key_Up = ~Key_Value&(Key_Value^Key_Old);
  Key_Old = Key_Value;
	
	/********************************************************************
      	         上次Key_Old  本次 Key_Value | Key_Dowm  |  Key_Up   
      一直松开  |     0      |       0       |      0    |      0    
      刚刚按下  |     0      |       1       |      1    |      0    
      一直按住  |     1      |       1       |      0    |      0    
      刚刚松开  |     1      |       0       |      0    |      1    
	
	********************************************************************/

	if(Key_Dowm == 1)  //按键1按下
	{
//		Led1Value = Led1Value^1;  //翻转Led1Value,后续没用上
//		Led_disp(2, Led1Value);  // 根据状态控制 LED2
		motorflag_s.Key_EnPWM ^= 1;
    Led_disp(2, motorflag_s.Key_EnPWM);
	}
	else if(Key_Dowm == 2)  //按键2按下
	{
		
	}		
	
	/****************************按键2的情况********************************
	Key_Value = 2;  // 二进制 10
  Key_Old   = 0;  // 二进制 00

  Key_Dowm = 2 & (2 ^ 0)  //（10^00=10）
           = 2 & 2
           = 2;
	********************************************************************/
	
//	static int iled2;
//	if(iled2++>10)
//	{
//		Led_TogglePin(2);   //翻转LED2
//		iled2 = 0;
//	}
	/****************************i++和++i********************************
	i++是先比较再+1
	++i是先+再比较
	所以iled2++>10，必须iled2++至少等于11，又因为是先比较再+，所以是12次才进入if循环
	大约12*100ms=1200ms=1.2s
	********************************************************************/
	
}

/**************************EPWM******************************/
void Set_SVPWM_Compare(int16_t c1,int16_t c2,int16_t c3)
{
	__HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_1,c1);   //epwm_s.epwm1 → CCR1 → A相PWM
	__HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_2,c2);		//pwm2比较值
	__HAL_TIM_SET_COMPARE(&htim1,TIM_CHANNEL_3,c3);		//pwm3比较值
}
