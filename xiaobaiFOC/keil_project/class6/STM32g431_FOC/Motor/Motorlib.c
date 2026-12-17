#include "motorlib.h"
#include "motorConfig.h"
#include "math.h"
#include "sensorless.h"

////变量结构体
EPWM_s epwm_s; 
MOTORFLAG_s motorflag_s;
CURRENT_s current_s;
ADCVALUE_s adcvalue_s;
THETA_s theta_s;
SCOPE_s scope_s;
SPEED_s speed_s;
POSITION_s position_s;

int16_t DATATABLE[30];
float reserve = 0.0f;  //保留 reserve;
int32_t* i32OnlyRead_Arr[10];  				//监控组

int16_t* data_Arr16[30];//内部参数数组16位数据
float* fdata_Arr[30];		//内部参数数组32位浮点
int32_t* data_Arr32[30];//内部参数数组32位整形

/*****************************************
ADC采样处理
输入：Iraw（原始的三相电流、母线电压）
输出：Ia、Ib、Ic、Udc、motorflag
******************************************/
void Adcpro(ADCVALUE_s *adcvalue,CURRENT_s *current,MOTORFLAG_s *motorflag ,uint16_t* Iraw)
{
		adcvalue->Iu_Sample = -Iraw[0];  //反向，一般电流取流入电机方向为正
    adcvalue->Iv_Sample = -Iraw[1];
    adcvalue->Iw_Sample = -Iraw[2];	
		//ADC系数转化（12位ADC4096）
		adcvalue->Iu = ((float)adcvalue->Iu_Sample*3.3f/4096-adcvalue->adc_refer)*adcvalue->gain_cur;
		adcvalue->Iv = ((float)adcvalue->Iv_Sample*3.3f/4096-adcvalue->adc_refer)*adcvalue->gain_cur;
		adcvalue->Iw = ((float)adcvalue->Iw_Sample*3.3f/4096-adcvalue->adc_refer)*adcvalue->gain_cur;	
		//adcvalue->Udc = ((float)Iraw[3]*3.3f/4096.0f-adcvalue->adc_refer)*adcvalue->gain_udc;
		adcvalue->Udc = ((float)Iraw[3]*3.3f/4096.0f-0)*adcvalue->gain_udc;
		//母线异常判断（欠压/过压，正负5V以内）
		if((adcvalue->Udc>DCBUSVALUE-5.0f)&&(adcvalue->Udc<DCBUSVALUE+5.0f)) //母线电压正常
		{		
			motorflag->ERR_UDC = 0;    //清楚异常标志
			if(adcvalue->adcstateflag <2) //上电后adc电流校准未开启
			{				
				//电流校准零偏补偿（此时电机还没转，电流为0，把 ADC 读数的平均值记下来，以后每次读数都减掉它）
				if(adcvalue->ADCcount<5000) //5000次=0.5s
				{				
						adcvalue->adcstateflag = 1;
						adcvalue->ADCcount++;
						adcvalue->Iu_Sample_offer = adcvalue->Iu_Sample_offer*0.998f+(float)adcvalue->Iu*0.002f;  //滤波，得到直流量（电机静止时真实的电流值，存在硬件误差，长期存在）
						adcvalue->Iv_Sample_offer = adcvalue->Iv_Sample_offer*0.998f+(float)adcvalue->Iv*0.002f;
						adcvalue->Iw_Sample_offer = adcvalue->Iw_Sample_offer*0.998f+(float)adcvalue->Iw*0.002f;
				}
				else
				{
						adcvalue->adcstateflag = 2;  //校准完成
						adcvalue->ADCcount = 0;					
				}				
			}
			
			if(adcvalue->adcstateflag == 2) //adc电流校准完成
			{
				 current->Ia = (adcvalue->Iu-adcvalue->Iu_Sample_offer);  
				 current->Ib = (adcvalue->Iv-adcvalue->Iv_Sample_offer);
				 current->Ic = (adcvalue->Iw-adcvalue->Iw_Sample_offer);
				 motorflag->Motor_EnableFlag = 1; //母线电流正常，电机使能位打开		

				//判断是否过流保护（正负4A）
				 if((((current->Ia>CURRENTOVER_MAX)||(current->Ia<-CURRENTOVER_MAX))||((current->Ib>CURRENTOVER_MAX)||(current->Ib<-CURRENTOVER_MAX))||((current->Ic>CURRENTOVER_MAX)||(current->Ic<-CURRENTOVER_MAX))))
				 {
					 motorflag->ERR_OVERCURRENT = 1; 
				 }	 			
				 if(fabs(adcvalue->currentoffera-1.0f)<0.5f&&fabs(adcvalue->currentofferb-1.0f)<0.5f&&fabs(adcvalue->currentofferc-1.0f)<0.5f&&adcvalue->currentofferEN==1)
				 {
					current->Ia = current->Ia*adcvalue->currentoffera;//软件校正
					current->Ib = current->Ib*adcvalue->currentofferb;
					current->Ic = current->Ic*adcvalue->currentofferc;
				 }
			}
			else
			{
				current->Ia = adcvalue->Iu;
				current->Ib = adcvalue->Iv;
				current->Ic = adcvalue->Iw;
			}
		 }			 
		else //母线电压异常
		{
			current->Ia = adcvalue->Iu;
			current->Ib = adcvalue->Iv;
			current->Ic = adcvalue->Iw;
			adcvalue->ADCcount = 0;		
			adcvalue->adcstateflag = 0;
			motorflag->Motor_EnableFlag = 0;
			motorflag->ERR_UDC = 1;
		}
	
}

//用在comm_usart.c里，把各个结构体中的数据，整理到int16_t DATATABLE[30];
void datasave(void)
{
	//第一组  0-9   电机状态
	DATATABLE[0] = (int16_t)theta_s.TetaRef;				//00给定电角度
	DATATABLE[1] = (int16_t)theta_s.Teta;						//01实际电角度
	DATATABLE[2] = (int16_t)epwm_s.epwm1;						//02马鞍波
	DATATABLE[3] = reserve;		//03保留
	DATATABLE[4] = reserve;		//04保留
	DATATABLE[5] = (int16_t)(adcvalue_s.Udc*1000);	//05Udc
	DATATABLE[6] = (int16_t)(speed_s.speedshow);		//06转速/分
	DATATABLE[7] = (int16_t)(position_s.Postion);   //07绝对电角度
	DATATABLE[8] = (int16_t)(theta_s.MotorTeta);	  //08机械角度
	DATATABLE[9] = reserve;													//09保留
//	
	//第二组  10-19   观测变量
	DATATABLE[10] = (int16_t)(current_s.Ia*1000);		//10Ia
	DATATABLE[11] = (int16_t)(current_s.Ib*1000);		//11Ib
	DATATABLE[12] = (int16_t)(current_s.Ic*1000);		//12Ic
	DATATABLE[13] = (int16_t)(current_s.Ialfa*1000);//13Ialfa
	DATATABLE[14] = (int16_t)(current_s.Ibeta*1000);//14Ibeta
	DATATABLE[15] = (int16_t)(current_s.Id*1000);		//15Id
	DATATABLE[16] = (int16_t)(current_s.Iq*1000);		//16Iq
	DATATABLE[17] = (int16_t)(current_s.Ud*1000);		//17Ud
	DATATABLE[18] = (int16_t)(current_s.Uq*1000);		//18Uq
	DATATABLE[19] = reserve;												//19保留
//	
	//第三组  自定义变量
	DATATABLE[20] = (int16_t)((float)IQAtan_Pare.Alpha*1000/65535);		//21test2		  反电动势α
	DATATABLE[21] = (int16_t)((float)IQAtan_Pare.Beta*1000/65535);		//22test3			反电动势β
	DATATABLE[22] = (int16_t)(theta_s.TetaSMO);												//23test4			观测位置
	DATATABLE[23] = (int16_t)(Speed_estPare.Speed_RPM);								//23test4		  观测转速
	DATATABLE[24] = (int16_t)(Speed_estPare.Speed_RPM2);							//24test5		  
	DATATABLE[25] = reserve;
	DATATABLE[26] = reserve;
	DATATABLE[27] = reserve;
	DATATABLE[28] = reserve;
	DATATABLE[29] = reserve;
}
/****************************************************************************
正交编码器信号处理:将编码器原始读数转换成机械角度、电角度，并计算电机转过的距离和方向
输入：coderCount（spi线束0-16384）
输出：theta(机械角度 MotorTeta、电角度 Teta、位置增量 ThetacountInc、累计位置 ThetaSum)
*****************************************************************************/
void coderpro(THETA_s *theta,uint16_t coderCount)
{
	if(theta->motordir == 1)//1编码器反向
	{
		theta->encoder = theta->OnePulseNum - coderCount;
	}
	else
	{
		theta->encoder =	coderCount; 
	}
	
	theta->OldTheta = theta->NewTheta;								//保留上一个机械角度脉冲
	theta->NewTheta = (int16_t)theta->encoder;				//更新编码器值
	if(theta->NewTheta>=theta->OnePulseNum)
		theta->NewTheta = 0;
	
	theta->realencoder = theta->encoder%theta->OnePulseNum;  //机械角度脉冲
	/*****************************************************************************************
	取余，保证在一圈里：4096  % 16384 = 4096
										 16384 % 16384 = 0
										 17000 % 16384 = 616
	不过spi本身就保证在16384以内了，所以这个意义是，0反向变成16384取余后还是0
	******************************************************************************************/
	theta->MotorTeta = (int16_t)((int32_t)(theta->realencoder * 360) / (theta->OnePulseNum));  //机械角度换算
	
	theta->encoderelc = theta->encoder%(theta->OnePulseNum/theta->MotorPn);//电角度脉冲
	theta->Teta = (int16_t)((theta->encoderelc * 360) / (theta->OnePulseNum/theta->MotorPn));   //算电角度
	/*****************************************************************************************
	一个电周期对应的编码器刻度：theta->OnePulseNum/theta->MotorPn
	一个电周期的机械角度：(theta->encoderelc * 360) / theta->OnePulseNum
	电角度：/theta->MotorPn
	******************************************************************************************/
	
	//theta->Teta += theta_s.PosInit;//;338;//25;  
  if(theta->Teta>=360)    //范围0-360
      theta->Teta -= 360;
	
	theta->ThetacountInc = theta->NewTheta- theta->OldTheta;	//计算两次采样之间的位置增量（用采样线数计算）
	if(theta->ThetacountInc>theta->OnePulseNum/2)//反转过零点
		theta->ThetacountInc = theta->NewTheta - theta->OnePulseNum - theta->OldTheta;
	if(theta->ThetacountInc<-theta->OnePulseNum/2)//正转过零点
		theta->ThetacountInc = theta->OnePulseNum - theta->OldTheta + theta->NewTheta;		
	/*****************************************************************************************
	16380 → 16381 → 16382 → 16383 → 0 → 1 → 2 → 3   正转7个刻度
	但是直接相减：3 - 16380 = -16377;
	所以改成：16384 - 16380 + 3 = 7
	*****************************************************************************************/
	
	theta->ThetaSum += (float)theta->ThetacountInc;  //累计转动位置，可用于计算转动圈数
}

