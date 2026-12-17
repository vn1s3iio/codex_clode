#include "Comm_usart.h"

extern DMA_HandleTypeDef hdma_usart1_rx;  //已经在usart.c中定义
extern DMA_HandleTypeDef hdma_usart1_tx;
extern UART_HandleTypeDef huart1;

uint8_t receive_buff[128];    
uint8_t receive_data[128];
uint8_t transmit_buffer[9];
uint8_t Scope_buff[90];

uint16_t data_length;
uint8_t receiveflag;
uint16_t data_length;

uint16_t ttest1;

/****************************************************************
接收时：DMA存入receive_buff。空闲时，进入中断，把DMA中数据复制到receive_buff
        空闲中断优点：能及时发现“这一批数据可能发完了”
发送时：DMA10组搬一次给串口
*****************************************************************/

void USER_IRQHandler(void)    //串口中断接收数据
{
	if(__HAL_UART_GET_FLAG(&huart1,UART_FLAG_IDLE)==SET)//判断是否是空闲中断
	{		
		__HAL_UART_CLEAR_IDLEFLAG(&huart1);     //清除串口标志
				HAL_UART_DMAStop(&huart1); //  停止DMA传输
    // 计算接收到的数据长度
    data_length  = 128 - __HAL_DMA_GET_COUNTER(&hdma_usart1_rx);  
		
		if(data_length>=1)    //如果接收到的数据长度大于1
		{
			if(receiveflag == 0)
				receiveflag = 1;   //接收到数据了
			for(int i = 0;i<data_length;i++)
			{
				receive_data[i] = receive_buff[i];
			}
		}		
		
    //清除空闲中断标志
		HAL_UART_Receive_DMA(&huart1,(uint8_t*)receive_buff,128);//重新打开DMA接收
		__HAL_DMA_ENABLE(&hdma_usart1_rx);
		__HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE); 

	}
}

void ScopeCommPro(void)
{	
	//datasave();	
	static uint16_t iComm;	
	
	if(iComm>9)    //0-9循环一次，10ms发一组数据
	{
		if(ttest1++>500)  //测试数据，100-500循环
			ttest1 = 100;
		
		iComm = 0;
	}
	
	Scope_buff[0] = 0x09;  //数据包头
	Scope_buff[1] = 0x09;
	Scope_buff[2] = 85;	
	
	Scope_buff[iComm*8+0+3] = ttest1>>8;  //放进当前组的通道1
	Scope_buff[iComm*8+1+3] = ttest1;
	/************************************************************
	iComm = 0 → 写入 [3]、[4]
	iComm = 1 → 写入 [11]、[12]
	iComm = 2 → 写入 [19]、[20]
	……
	iComm = 9 → 写入 [75]、[76]

	eg:300的十六进制为0x012C
	   高字节：[3]=0x01
     低字节：[4]=0x2C
	*************************************************************/
	
	Scope_buff[88] = 0x33;  //数据包尾
	Scope_buff[89] = 0x44;

	if(iComm==9)   //iComm在每次循环的最后，串口DAM一次性发送示波器数据
	{
		if(receiveflag == 0)  //没有接收时，发送数据
		{
			if(HAL_DMA_GetState(&hdma_usart1_tx)==HAL_DMA_STATE_READY)
				HAL_UART_Transmit_DMA(&huart1,Scope_buff,90);				
		}
	}
	if(receiveflag != 0)   //根据接收的信息返回数据
	{
		receiveflag++;
		if((HAL_DMA_GetState(&hdma_usart1_tx)==HAL_DMA_STATE_READY))
		{
				HAL_UART_Transmit_DMA(&huart1,transmit_buffer,9);
				receiveflag = 0;	
		}
	}
	iComm++;
}
