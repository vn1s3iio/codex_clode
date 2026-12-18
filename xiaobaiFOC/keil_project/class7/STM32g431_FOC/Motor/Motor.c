#include "Motor.h"
#include "motorlib.h"
#include "motorConfig.h"
#include "user.h"
#include "math.h"
#include "flash.h"

//注入通道采样值（来自user.c）
extern uint16_t  aADCxINJConvertedData[4];
extern uint16_t  aADCxConvertedData[4];
extern uint16_t encoderCount;
extern int16_t Led1Value;

//flash保存相关电机参数（用于软件零位对齐+电流校正ZeroFind()）
uint32_t flashpage1datasave[16] = {0};
uint32_t flashpage1dataread[16] = {0};

//电机参数初始化
void parameter_init(void)
{
		motorflag_s.Encorder = ENCODER;		  //motorflag_s的外部声明在motorlib.h里	
		motorflag_s.version = VERSION;    // 新增	
		motorflag_s.Theta_mode = TETA_MODE;   //角度给定  0 角度自增  1编码器闭环 2固定位置

		adcvalue_s.adc_refer = ADCREFER;    //adc电流0参考值偏移量，用于Adcpro()
		adcvalue_s.gain_cur = ADCCURGAIN;   //uvw电流增益
		adcvalue_s.gain_udc = ADCUDCGAIN;   //udc母线增益
	
	  theta_s.OnePulseNum = PluseNum;  // 编码器一圈的计数值
    theta_s.MotorPn = Pn;            // 电机极对数
	  theta_s.CountTeta = 0;  						  //固定绝对角度
		theta_s.TetaInc = 7.0f;   //给定频率模式初值，机械角度转一圈
	
		scope_s.scope1 = SCOPEGROUP1;									//示波器通道数据初始化
		scope_s.scope2 = SCOPEGROUP2;
		scope_s.scope3 = SCOPEGROUP3;
		scope_s.scope4 = SCOPEGROUP4;
	
		//定义对应关系，上位机读取到data_Arr16的数字，在comm.c里解码，即*data_Arr16[index] = value1;再传给motorflag_s.Theta_mode
		data_Arr16[2] = &motorflag_s.Theta_mode;    //角度给定模式

		data_Arr16[10] = &theta_s.CountTeta;     //给定固定电角度
	
		data_Arr16[20] = &scope_s.scope1;    //绑定上位机示波器通道选择参数的地址，示波器通道选择
		data_Arr16[21] = &scope_s.scope2;
		data_Arr16[22] = &scope_s.scope3;
		data_Arr16[23] = &scope_s.scope4;
	
		data_Arr16[29] =  &motorflag_s.version;
		
		fdata_Arr[0] = (float *)&paraset_s.openloop_Udref;    //开环ud
	  fdata_Arr[1] = (float *)&paraset_s.openloop_Uqref;		//开环uq
		fdata_Arr[2] = (float *)&paraset_s.openloop_Idref;    //开环id
	  fdata_Arr[3] = (float *)&paraset_s.openloop_Iqref;
		fdata_Arr[10] = &theta_s.TetaInc;
		
		//下位机上传监控数据,只读数据绑定,转化位32位整数给上位机显示	
		i32OnlyRead_Arr[0] = (int32_t *)&Monitor_s.Motor_Bit16;
		i32OnlyRead_Arr[1] = (int32_t *)&Monitor_s.Conrorl_mode;
		i32OnlyRead_Arr[2] = (int32_t *)&Monitor_s.Theta_mode;
		i32OnlyRead_Arr[3] = (int32_t *)&Monitor_s.Uref; 
		i32OnlyRead_Arr[4] = (int32_t *)&Monitor_s.Iact; 
		i32OnlyRead_Arr[5] = (int32_t *)&Monitor_s.Speedact; 

}

void motor_control(void)
{	
		//ADC采样处理，测得电流、电压
		Adcpro(&adcvalue_s,&current_s,&motorflag_s ,aADCxINJConvertedData);
		
		//编码器处理，测得角度
		coderpro(&theta_s,encoderCount);		
		//电角度信号处理，输入
		ThetaPro(&theta_s,&motorflag_s);
//		//park变换
//		Park_abctodq(&current_s,&theta_s);
	
	//=================SVPWM调制===================================					
			current_s.Ud = paraset_s.openloop_Udref;   //电压给定值传递
			current_s.Uq = paraset_s.openloop_Uqref;

	// SVPWM计算互补PWM的通断时间
	SVPWM(&current_s,&theta_s,PWM_PERIOD,&epwm_s);
	
	//motorflag_s.Motor_EnableFlag = 1;
			//if((motorflag_s.Key_EnPWM == 1||motorflag_s.Zero_EnPWM)&&(motorflag_s.Motor_EnableFlag == 1))  //判断是否打开PWM
			if(motorflag_s.Key_EnPWM == 1 && motorflag_s.Motor_EnableFlag == 1)  //判断是否打开PWM
			{
				if(motorflag_s.ERR_OVERCURRENT == 0)
				{
					Set_SVPWM_Compare(epwm_s.epwm1,epwm_s.epwm2,epwm_s.epwm3);
					PWM_Enable();    //允许G431的PWM信号通过驱动芯片控制MOS管，双重保护
//					Motor_Bit16.bits.RUN = 1;   //主要用于向上位机反馈运行状态
				}
				else//软件过流封驱动
				{
					PWM_DisEnable();
				}
			}
			else if(adcvalue_s.adcstateflag == 1) //上电零漂校准，给0电压
			{
				PWM_Enable();
				Set_SVPWM_Compare(4200,4200,4200);
//				Motor_Bit16.bits.RUN = 1;
			}
			else
			{
				//积分清零
				PWM_DisEnable();
//				//电流环变量初始化
//				//转速环变量初始化
//				CurLoopInit(&current_s);
//				SpeedLoopInit(&speed_s);
				Set_SVPWM_Compare(4200,4200,4200);
//				Motor_Bit16.bits.RUN = 0;
			}			
}

// 软件零位对齐+电流校正（数据保存在flashpage1datasave[16]，引入flash,因ttest1重复，又引出comm_usart，datasave();引出sensorless）
/**********************************************
开始校准
    ↓
先把转子吸到一个已知方向，记下编码器读数
    ↓
让给定磁场缓慢转动，观察编码器方向、累计三相电流
    ↓
计算方向与三相比例校正系数
    ↓
再次把转子吸到零方向，确认初始位置
    ↓
保存 Flash，恢复原来的工作模式
******************************************************/
void ZeroFind(void)
{
	static int Zerotime;
	static int16_t halfcountflag;
	static float Iasum,Ibsum,Icsum;
	static int savestate1,savestate2;
	static uint8_t dir;
	if(motorflag_s.ZeroFlag != 0)//
	{
		Zerotime++; //10ms进行计数
		if(Zerotime == 1)
		{
			savestate1 = motorflag_s.Theta_mode;
			savestate2 = motorflag_s.Conrorl_mode;
		}
	
		motorflag_s.Conrorl_mode = 0; //零点对齐控制
		motorflag_s.Theta_mode = 2;   //固定角度进行定位

		motorflag_s.Zero_EnPWM = 1;    //打开PWM开关	
		if(Zerotime<50)
		{
			theta_s.CountTeta = 0;        //固定0角度	
			current_s.Ud = 1.0f;
			current_s.Uq = 0.0f;	
		}
		else if(Zerotime == 50)//一次定位完成
		{
			theta_s.PosInit = theta_s.Teta;
		}
		else if(Zerotime<180+50)//该阶段耗时1.8s,电机开环旋转一周,判断编码器方向,此处逻辑写的极不规范不要模仿哈
		{
			current_s.Ud = 0.5f;
			current_s.Uq = 0.0f;		
			theta_s.CountTeta += (2*Pn);
			if(theta_s.CountTeta>360)
				theta_s.CountTeta -=360;
			
			if(theta_s.Teta>150&&theta_s.Teta<210&&halfcountflag==0)
				halfcountflag = theta_s.Teta;//标记此时位置
			if(halfcountflag != 0&&(halfcountflag!=theta_s.Teta)&&(halfcountflag!=5555))
			{
				if(halfcountflag>theta_s.Teta)
				{
					dir = 1;
				}
				else
				{
					dir = 0;
				}			
					halfcountflag = 5555;	//判定完成
			}	
			Iasum+=fabs(current_s.Ia);
			Ibsum+=fabs(current_s.Ib);
			Icsum+=fabs(current_s.Ic);			
		}
		else if(Zerotime == 180+50)
		{
			if(dir == 1)
				theta_s.motordir = theta_s.motordir==0?1:0;
			flashpage1datasave[FLASH_MOTORDIR] = theta_s.motordir;
					//电流校正
			float average = (Iasum+Ibsum+Icsum)/3;
			adcvalue_s.currentoffera =	(average/Iasum);
			adcvalue_s.currentofferb =	(average/Ibsum);
			adcvalue_s.currentofferc =	(average/Icsum);
			flashpage1datasave[FLASH_OFFERIU] = Float_HEX(adcvalue_s.currentoffera);
			flashpage1datasave[FLASH_OFFERIV] = Float_HEX(adcvalue_s.currentofferb);
			flashpage1datasave[FLASH_OFFERIW] = Float_HEX(adcvalue_s.currentofferc);
			Iasum = 0;
			Ibsum = 0;
			Icsum = 0;
		}
		else if(Zerotime < 180+50+50)
		{
			theta_s.CountTeta = 0;        //固定0角度	
			current_s.Ud = 1.0f;
			current_s.Uq = 0.0f;		
		}
		else if(Zerotime == 180+50+50)//二次定位完成
		{
			motorflag_s.ZeroFlag = 2;//表示零点已对齐过
			theta_s.PosInit = theta_s.Teta;
			//保存到flash数组
			flashpage1datasave[FLASH_ZEROFLAG] = motorflag_s.ZeroFlag;
			flashpage1datasave[FLASH_POSINIT] = theta_s.PosInit;
			//Flash_Save64(DATAADDR1,motorflag_s.ZeroFlag,theta_s.PosInit); 
		}
		else if(Zerotime < 180+60+50)
		{
		  //wait
		}
		else
		{
			Flash_Page1_Save((uint32_t *)flashpage1datasave);
			motorflag_s.ZeroFlag = 0;					
			motorflag_s.Zero_EnPWM = 0;
			motorflag_s.Theta_mode = savestate1;
			motorflag_s.Conrorl_mode = savestate2;
			theta_s.CountTeta = 0;
			Zerotime = 0;  
			halfcountflag = 0;
			dir = 0;
		}
	}
}

