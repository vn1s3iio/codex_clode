#include "main.h"

//MotolFlag
typedef struct __MOTORFLAG
{
	int16_t EnableCurrent; //电流环使能	
	int16_t EnableSpeed; //转速环使能标志	
	int16_t Conrorl_mode;	//电机发波控制方式  1电压给定 2电流给定 3速度环 4位置环 
	int16_t Theta_mode; //角度给定方式         0 角度自增  1编码器闭环 2固定位置
	
	int16_t Motor_EnableFlag;  //电机控制总使能,故障下关闭
	int16_t Key_EnPWM;					//手动按键使能开关
	int16_t ZeroFlag;  //找零点状态标志 0未开启  1进行中 2找零点完成
	int16_t Zero_EnPWM;//零点使能
	//故障标志位
	int16_t ERR_OVERCURRENT; //过流标志
	int16_t ERR_UDC; //过流标志
	int16_t ResetErr; //故障复位标志
	int16_t Encorder;  //编码器选择  0霍尔 1旋变 2绝对值
	
	int16_t version;
	
}MOTORFLAG_s;
