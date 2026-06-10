/**
  ******************************************************************************
  * @file    Templates/Templates/Inc/main.h
  * @author  Application Team
  * @brief   Header for main.c module
  ******************************************************************************

  *
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

/* Includes ------------------------------------------------------------------*/
#include "Inos_Api.h"

#include "Inos_App_Info_Cfg.h"



/* Exported types ------------------------------------------------------------*/
typedef struct
{
  uint16 Point;       //周波点数
  uint8 MeterType;    //电能表类型
  uint8 MeterDataLen; //采样数据长度
  uint8 Decimals;     //偏移小数位数
  uint32 VC[3];       //电压系数
  uint32 CC[3];       //电流系数
  uint32 PC[3];       //相位系数
  uint32 ZC;          //零线电流系数
  uint8 Mode;         //输出模式
  
  uint8 OpenState;    //SPI输出打开状态
}S_Spi_Meter_Para;

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions ------------------------------------------------------- */
void App_Event_Proc(Os_Ueventbits_t ulEventBits);

#endif /* __MAIN_H */

/*****************************END OF FILE****/
