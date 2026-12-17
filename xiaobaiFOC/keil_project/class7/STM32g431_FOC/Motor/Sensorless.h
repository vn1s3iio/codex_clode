#include "main.h"
#include "math.h"

typedef struct 	{ 
	        int32_t  Alpha; 			// Input:   alpha-axis
				  int32_t  Beta;			// Input:   beta-axis
				  int32_t  IQTan;				// Output:  phase-a	
  				int32_t  IQAngle;		
	        int32_t  IQAngle_JZ;
         } IQAtan , *p_IQAtan;


#define IQAtan_DEFAULTS  {0,0,0,0,0}
extern  IQAtan      IQAtan_Pare; 

typedef struct {
        float   ele_angle;  //速度电角度值（计算速度）  
        float   old_ele_angleIQ;   // 电机历史电角度
        float   Speed_ele_angle;      // 电机电角度
        float   Speed_ele_angleIQFitter;  //速度电角度值（计算速度） 
        float   MXZ_State;	
        float   Speed_RPM;       	 //电机旋转速度 	 
        float   Speed_RPM2;       	 //电机旋转速度 	 
        float     speed_coeff;       //计算速度的系数
			  float SpeedK1;
				float SpeedK2;
	   }Speed_est;

#define Speed_est_DEFAULTS {0,0,0,0,0,0,0} // 初始化参数
extern  Speed_est   Speed_estPare ;
