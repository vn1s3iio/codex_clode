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
PARASET_s paraset_s;
MONITOR_s Monitor_s;

int16_t DATATABLE[30];
float reserve = 0.0f;          //保留 reserve;
int32_t* i32OnlyRead_Arr[10];  			  	//监控组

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
		//ADC系数转化（12位ADC4096）,数字量换算成电流值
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

//电机角度/频率 处理函数 0 角度自增  1编码器闭环 2固定位置 
void ThetaPro(THETA_s *theta,MOTORFLAG_s *mode)
{
	//转速/min->电角度/s     系数=1/60*2*pi *pn	
	if(mode->Theta_mode == 0)   //Theta_mode、TetaInc来自上位机
	{
		 //位置开环给定角度信号生成	，旋转电压矢量
		 //theta->TetaInc+=theta->TetaIncInc;  //加速度-->速度		
		 if(theta->TetaInc>100.0f)  //开环最大转速
		 {theta->TetaInc=100.0f;}		 
		 theta->Tetatmp+=(theta->TetaInc*0.036f);  //希望每秒旋转一个电周期
		 //电角度限定，产生三角波
		 if(theta->Tetatmp>360)
		 {theta->Tetatmp-=360;}
	   else if(theta->Tetatmp<0)
	   {theta->Tetatmp+=360;}	 
		 theta->TetaRef = (uint16_t)theta->Tetatmp;
	}
		else if(mode->Theta_mode == 2)//固定角度
	{
		theta->TetaRef = theta->CountTeta;
	}
//	else if(mode->Theta_mode == 1)//编码器闭环
//	{
//		theta->Teta = theta->Teta - theta->PosInit;
//		if(theta->Teta>360)
//		{theta->Teta-=360;}
//	  else if(theta->Teta<0)
//	  {theta->Teta+=360;}
//		theta->TetaRef = theta->Teta;
//	}
	
//	if(mode->Conrorl_mode == 5) //无感控制,后续用PMSM就不用搞这么多补偿判断了
//	{
//		static float Speedlast;
//			
//		theta->flag = 1;					
//		if(Speed_estPare.Speed_RPM2>250)  //滞环选择
//		{
//			if(Speed_estPare.Speed_RPM2<300)//切电流环
//			{
//				paraset_s.openloop_Iqref = 0.5f;	
//				theta->TetaRef = theta->TetaSMO;				
//				theta->flag = 2;								
//			}
//			else  //切速度环
//			{
//				theta->TetaRef = theta->TetaSMO;
//				theta->flag = 3;
//			}	
//			//转速估算发散，自动复位
//			if(fabs(Speed_estPare.Speed_RPM2 - Speedlast)>2.0f)
//			{
//				theta->flag = 1;
//				theta->TetaInc = 0;
//			}	
//		}	
//		else if(Speed_estPare.Speed_RPM2<300) //进行IF启动
//		{
//			paraset_s.openloop_Iqref = 1.0f;	
//			
//			theta->TetaInc+=0.02f;							//随便给一个速度拉升
//			if(theta->TetaInc>35.0f) theta->TetaInc = 35.0f;
//			
//			theta->Tetatmp+=(theta->TetaInc*0.036f);
//			//电角度限定
//			if(theta->Tetatmp>360)
//			{theta->Tetatmp-=360;}
//			else if(theta->Tetatmp<0)
//	   {theta->Tetatmp+=360;}	 
//			theta->TetaRef = (uint16_t)theta->Tetatmp;							
//		}
//		
//		if(Motor_Bit16.bits.RUN != 1)//待机下不要给角度
//		{
//			theta->TetaRef = 0;
//			theta->TetaInc = 0;
//			theta->flag = 1;
//		}	

//		Speedlast = Speed_estPare.Speed_RPM2;
//	}
//	else if(theta->flag!=0)
//	{
//		theta->flag = 0;
//		paraset_s.openloop_Iqref = 0.5f;	
//	}
//		//三角函数换算
//		theta->Sin_Teta = SinTetaCalculate(theta->TetaRef);
//		theta->Cos_Teta = CosTetaCalculate(theta->TetaRef);	

			// 角度转换为弧度
			float rad = theta->TetaRef * 3.1415926f / 180.0f;
			// 计算正余弦并进行定点化
			theta->Sin_Teta = (int16_t)(sinf(rad) * 4096.0f);    //2^12=4096，方便移位，定点数运算，需要将小数放大后保存为整数
			theta->Cos_Teta = (int16_t)(cosf(rad) * 4096.0f);
}
/********************************************************************************************************************
输入：IdIq(UdUq)、角度、定时器频率
输出：EPWM
********************************************************************************************************************/
void SVPWM(CURRENT_s *current,THETA_s *theta,uint16_t pwm_count,EPWM_s *epwm)
{
			//按照载波频率定标，提前转为定点算法(标幺)，8400
			epwm->Udref = (int32_t)(current->Ud*pwm_count*1.73205f/DCBUSVALUE);   //Udef=Ud/Umax，是归一化，Umax是六边形内切圆，即U/sqrt(3)=U/1.732;8400是放大到定时器计数尺度
			epwm->Uqref = (int32_t)(current->Uq*pwm_count*1.73205f/DCBUSVALUE);
	
			//alfa beta 反park变化
      epwm->Ualfa = (((int32_t)epwm->Udref) * theta->Cos_Teta - ((int32_t)epwm->Uqref) * theta->Sin_Teta) >> 12;
      epwm->Ubeta = (((int32_t)epwm->Udref) * theta->Sin_Teta + ((int32_t)epwm->Uqref) * theta->Cos_Teta) >> 12;
			//想象成三条线分六边形，VaVb就是剩下的T1T2
      epwm->Va = epwm->Ubeta;  //水平alpha轴，Ubeta=0
      epwm->Vb = -(epwm->Ubeta >> 1) + ((((int32_t)epwm->Ualfa) * 0x0ddb)>>12);   //60°直线
      epwm->Vc = -(epwm->Ubeta >> 1) - ((((int32_t)epwm->Ualfa) * 0x0ddb)>>12);   //120°直线
			//扇区判断，二进制形式
	    /***********************************************************************************
					| 实际扇区   角度范围       A   B   C   sector 
					| Ⅰ       | 0°～60°    | 1 | 1 | 0 | **3** |
					| Ⅱ       | 60°～120°  | 1 | 0 | 0 | **1** |
					| Ⅲ       | 120°～180° | 1 | 0 | 1 | **5** |
					| Ⅳ       | 180°～240° | 0 | 0 | 1 | **4** |
					| Ⅴ       | 240°～300° | 0 | 1 | 1 | **6** |
					| Ⅵ       | 300°～360° | 0 | 1 | 0 | **2** |
      **************************************************************************************/
      if ( epwm->Va > 0 )  epwm->A = 1;
      else epwm->A = 0;
      if ( epwm->Vb > 0 )  epwm->B = 1;
      else epwm->B = 0;
      if ( epwm->Vc > 0 )  epwm->C = 1;
      else epwm->C = 0;
      epwm->sector = epwm->A + ( epwm->B << 1) + ( epwm->C << 2 );   //A+2B+4C
			//作用时间计算
      switch(epwm->sector)
      {
			case 3:
				epwm->t1 = epwm->Vb;
				epwm->t2 = epwm->Va;
				break;
      case 1:
          epwm->t1 = -epwm->Vb;
          epwm->t2 = -epwm->Vc;
          break;
			case 5:
          epwm->t1 = epwm->Va;
          epwm->t2 = epwm->Vc;
          break;
			case 4:
          epwm->t1 = -epwm->Va;
          epwm->t2 = -epwm->Vb;
          break;
			case 6:
          epwm->t1 = epwm->Vc;
          epwm->t2 = epwm->Vb;
          break;
      case 2:
          epwm->t1 = -epwm->Vc;
          epwm->t2 = -epwm->Va;
          break;
      default:
          break;
      }
 			
			//过调制限定，同比例缩小
      if ((epwm->t1 + epwm->t2) > pwm_count)
      {
          epwm->cTime1 = (int16_t)((pwm_count * ((int32_t)epwm->t1)) / ( epwm->t1 + epwm->t2 ));   //t1/(t1+t2)*8400
          epwm->cTime2 = (int16_t)((pwm_count * ((int32_t)epwm->t2)) / ( epwm->t1 + epwm->t2 ));
          epwm->t1 = epwm->cTime1;
          epwm->t2 = epwm->cTime2;
      }
			
			//计算三个开关切换时刻
      epwm->taon = (pwm_count - epwm->t1 - epwm->t2 ) >> 1;   //两个零矢量，要除2，也就是>>1
      epwm->tbon = epwm->taon + epwm->t1;
      epwm->tcon = epwm->tbon + epwm->t2;
			/***********************************************************************************
			eg：30°,用V1V2（这里的100是三桥壁）
			0            taon        tbon        tcon          8400
			│            │          │          │            │
			│    000     │   100    │   110    │    111     │
			│     V0     │    V1    │    V2    │     V7     │
			├───────────────────────────|
				  	T0/2         T1          T2           T0/2
			**************************************************************************************/
						
			//占空比计算，不同扇区，三个桥臂的开通顺序不同
      switch(epwm->sector)
      {
			case 0:
				  epwm->epwm1 = PWM_PERIOD/2;
          epwm->epwm2 = PWM_PERIOD/2;
          epwm->epwm3 = PWM_PERIOD/2;
					break;
			case 3:
					epwm->epwm1 = epwm->taon;
					epwm->epwm2 = epwm->tbon;
					epwm->epwm3 = epwm->tcon;
					break;
      case 1:
				  epwm->epwm1 = epwm->tbon;
          epwm->epwm2 = epwm->taon;
          epwm->epwm3 = epwm->tcon;
          break;
			case 5:
				  epwm->epwm1 = epwm->tcon;
          epwm->epwm2 = epwm->taon;
          epwm->epwm3 = epwm->tbon;
          break;
			case 4:
				  epwm->epwm1 = epwm->tcon;
          epwm->epwm2 = epwm->tbon;
          epwm->epwm3 = epwm->taon;
          break;
      case 6:
				  epwm->epwm1 = epwm->tbon;
          epwm->epwm2 = epwm->tcon;
          epwm->epwm3 = epwm->taon;
          break;
      case 2:
				  epwm->epwm1 = epwm->taon;
          epwm->epwm2 = epwm->tcon;
          epwm->epwm3 = epwm->tbon;
          break;
      default: break;
      }		
}

