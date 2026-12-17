#include "main.h"
#include "stdint.h"

#define VERSION 106    // 上位机版本号

//电机参数
#define Pn 7   								//极对数
#define DCBUSVALUE 12.0f  		//母线电压值
#define ENCODER 2         		//编码器选择  0霍尔 1旋变 2绝对值(spi)
#define PluseNum 16384 				//2000 //1024  //编码器单圈脉冲数


#define CURRENTOVER_MAX 4.0f	//软件过流电流

//示波器
#define SCOPEGROUP1 1								//示波器1默认（DATAABLE数组的下标志）
#define SCOPEGROUP2 10							//示波器2默认
#define SCOPEGROUP3 11							//示波器3默认
#define SCOPEGROUP4 12							//示波器4默认

