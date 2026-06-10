#ifndef __INOS_DRV_API_H__
#define __INOS_DRV_API_H__



#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#undef EXT
#ifdef INOS_DRV_API_C
#define EXT
#else
#define EXT extern
#endif






/// 设备ID 定义
#define USART_DEBUG_DEVICE_ID           (uint8)1     ///< 调试串口

#define USART_EXTMOD_DEVICE_ID          (uint8)2     ///< 载波模块串口
#define USART_METER_DEVICE_ID           (uint8)3     ///< 计量串口
#define EXTFLASH_DEVICE_ID              (uint8)4     ///< 外部FALSH
#define METER_SPI_DEVICE_ID             (uint8)5     ///< 计量SPI采样数据推送
#define METER_SPI_COM_DEVICE_ID         (uint8)6     ///< 计量SPI通信
#define DEBUG_LDE_DEVICE_ID             (uint8)7     ///< debug灯
#define STATE_LDE_DEVICE_ID             (uint8)8     ///< 状态灯
#define METER_WD_DEVICE_ID              (uint8)9     ///< 外部看门狗
#define INTFLASH_DEVICE_ID              (uint8)10     ///< 内部FLASH
#define I2C_EEPROM_DEVICE_ID            (uint8)11     ///< I2C EEPROM
#define RTC_DEVICE_ID                   (uint8)12     ///< RTC时钟
#define COM_LDE_DEVICE_ID               (uint8)13     ///< COMLED灯
#define RUN_LDE_DEVICE_ID               (uint8)14     ///< RUNLED灯
#define ADC_CAP_DEVICE_ID               (uint8)15     ///< 电源电压ADC
#define ESAM_DEVICE_ID                  (uint8)16     ///< ESAM
#define ESAM_CTRL_DEVICE_ID             (uint8)17     ///< ESAM电源控制
#define MULTI_DEVICE_ID                 (uint8)18     ///< 多功能引脚
#define SOUTH_485_DEVICE_ID             (uint8)19     ///< 南向485串口
#define WIRELESS_RST_DEVICE_ID          (uint8)20     ///< WIRELESS_RST   无线模组复位控制
#define WIRELESS_UART_DEVICE_ID         (uint8)21     ///< WIRELESS_UART  无线模组串口
#define SOUTH_CAN_DEVICE_ID             (uint8)22     ///< 南向CAN



/// 权限种类配置宏
#define DEVICE_AUTH_READ        0x01        ///< 读权限
#define DEVICE_AUTH_WRITE       0x02        ///< 写权限
#define DEVICE_AUTH_CTRL        0x04        ///< 控制权限


/// 操作结果定义
#define DEVICE_OPERATION_OK             (int16)1     ///< 驱动设备操作成功
#define DEVICE_OPERATION_ERR            (int16)-1    ///< 驱动设备操作失败
#define DEVICE_OPERATION_NO_AUTH        (int16)-2    ///< 无权限操作驱动设备
#define DEVICE_OPERATION_MUTEX_ERR      (int16)-3    ///< 驱动信号量操作失败
#define DEVICE_OPERATION_TIMEOUT        (int16)-4    ///< 操作驱动设备超时
#define DEVICE_OPERATION_CMD_INV        (int16)-5    ///< 设备控制命令无效

/// 计量SPI接收缓存大小定义
#define DRV_METER_SPI_REVBUF_SIZE               (24000U)


  
  
/// Uart 设备配置参数
#define DEVICE_UART_NONE_PARITY         (uint8)0x00        ///< 配置为无校验
#define DEVICE_UART_ODD_PARITY          (uint8)0x01        ///< 配置为奇校验
#define DEVICE_UART_EVEN_PARITY         (uint8)0x02        ///< 配置为偶校验

  
/// IO 设备控制命令
#define DEVICE_IO_OUT_L                 (uint8)0x00        ///< 输出低电平
#define DEVICE_IO_OUT_H                 (uint8)0x01        ///< 输出高电平

  
  

/**
  * @brief  南向485配置
  */
typedef struct
{
  uint32 BaudRate;    ///< 波特率  0:300bps,1:600bps,2:1200bps,3:2400bps,4:4800bps,5:7200bps,6:9600bps,7:19200bps,8:38400bps,9:57600bps,10:115200bps,11:230400bps,12:460800bps
  uint8 Parity;       ///< 校验位  0:无校验,1:奇校验,2:偶校验
  uint8 WordLength;   ///< 数据长度 位数8:8位
  uint8 StopBits;     ///< 停止位数 1:一位 2:二位
  uint8 HwFlowCtl;    ///< 流控 0:无流控
  
  uint32 ByteDelayMs; ///< 字节间隔延时时间 毫秒单位

}Inos_Uart_Cfg_t;

  
/**
  * @brief  CAN 收发格式结构体
  */
typedef struct
{
  uint32 StdId;    ///< 标准标识符 该参数必须为Min_Data = 0到Max_Data = 0x7FF之间的一个数字

  uint32 ExtId;    ///< 扩展标识符。该参数必须是Min_Data = 0到Max_Data = 0x1FFFFFFF之间的一个数字

  uint32 IDE;      ///< 指定要传输的消息的标识符类型 0x00：标准帧  0x80：扩展帧

  uint32 RTR;      ///< 指定要传输的消息的帧类型 0x00: Data frame  0x40：Remote frame 

  uint32 DLC;      ///< 指定要传输的帧的长度

  uint8 *pucBuf;    ///< 收发数据时的数据缓存区
  
  uint8 usBytes;    ///< 发数据时的发送长度，收数据时的接收缓存长度

}Inos_CAN_Msg_t;


/**
  * @brief  日期时间结构体类型
  */
typedef struct
{
  uint8 ucSec;
  uint8 ucMin;
  uint8 ucHour;
  uint8 ucWeek;     ///< 0表示周日,1-6分别表示周1->周6
  uint8 ucDate;
  uint8 ucMonth;
  uint8 ucYear;
  uint16 usMs;
  
}Inos_Rtc_t;

EXT int16 Inos_Drv_MeterSpi_Rec(uint8 *const pucRecBuf, uint16 usSpiRecBufOff,uint16 usRecBufLenBytes);
EXT int32 Inos_Drv_MeterSpi_Rec_GetCwp(uint8 *const pucRecBuf, uint16 usSpiRecBufOff,uint16 usRecBufLenBytes,uint32 *pulCwp); ///< 读取基表波形数据

EXT uint8 Inos_Drv_Select_Check(void);                                                                  ///< 检测当前硬件版本，区分单三相

EXT int16 Inos_Drv_South485Uart_Rec(uint8 *const pucRecBuf, uint16 usRecBufLenBytes);                   ///< 接收南向485数据
EXT int16 Inos_Drv_South485Uart_Send(uint8 *const pucSendBuf, uint16 usSendBytes);                      ///< 向南向485发送数据
EXT int16 Inos_Drv_South485Uart_Config(Inos_Uart_Cfg_t *pxUartParaCfg);                                 ///< 配置南向485

EXT int8 Inos_Drv_WirelessRst_Ctrl(uint8 Level);                                                        ///< 无线模组UART复位控制
EXT int16 Inos_Drv_WirelessUart_Rec(uint8 *const pucRecBuf, uint16 usRecBufLenBytes);                   ///< 接收无线模组UART数据
EXT int16 Inos_Drv_WirelessUart_Send(uint8 *const pucSendBuf, uint16 usSendBytes);                      ///< 向无线模组UART发送数据
EXT int16 Inos_Drv_WirelessUart_Config(uint32 BaudRate, uint8 Parity);                                   ///< 配置无线模组UART

EXT int16 Inos_Drv_SouthCAN_Rec(Inos_CAN_Msg_t *pxRecMsg);                       ///< 接收南向CAN数据
EXT int16 Inos_Drv_SouthCAN_Send(Inos_CAN_Msg_t *pxSendMsg);                          ///< 向南向CAN发送数据

EXT int8 Inos_Rtc_Ms_Read(Inos_Rtc_t *pxRtc);                     ///< 读取rtc时间，带有毫秒



#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif


