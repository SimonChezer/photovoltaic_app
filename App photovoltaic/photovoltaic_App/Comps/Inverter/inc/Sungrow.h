#ifndef INOS_SUNGROW_H
#define INOS_SUNGROW_H

#include "pv_south.h"

/** @brief 阳光电源厂家驱动注册(在PvSouth模块初始化前调用) */
void Sungrow_Register(void);

/** @brief 阳光电源厂家初始化 */
void Sungrow_Init(void);

/** @brief 阳光电源厂家数据抄读(Modbus RTU组帧并发送)
 *  @param[in] pData - 不含CRC的数据帧(设备地址+功能码+数据)
 *  @param[in] len   - 数据帧长度(不含CRC)
 */
void Sungrow_ReadData(uint8 *pData, uint16 len);

/** @brief 阳光电源厂家应答帧解析
 *  @param[in]  pRxBuf - 接收到的原始数据
 *  @param[in]  rxLen  - 接收数据长度
 *  @param[out] pData  - 解析后的逆变器数据结构
 *  @return Os_Ubool_t - INOS_TRUE:解析成功, INOS_FALSE:失败
 */
Os_Ubool_t Sungrow_ParseResponse(uint8 *pRxBuf, uint16 rxLen, PvInverterData_t *pData, const PvModbusCmdEntry_t *pCmdEntry);

/** @brief 获取阳光电源厂家命令表
 *  @param[out] pCmdNum - 返回命令条目数量
 *  @return const PvModbusCmdEntry_t* - 命令表指针
 */
const PvModbusCmdEntry_t *Sungrow_GetCmdTable(uint16 *pCmdNum);

/** @brief 阳光电源厂家设置指令帧组装(Modbus RTU 0x06/0x10写寄存器,含CRC)
 *  @param[in]  funcCode - 功能码(0x06写单寄存器/0x10写多寄存器)
 *  @param[in]  regAddr  - 寄存器地址
 *  @param[in]  pRegData - 写入数据数组(0x06时为单个元素,0x10时为多个元素)
 *  @param[in]  regCount - 寄存器个数(0x06时为1,0x10时为N)
 *  @param[out] pTxBuf   - 输出缓冲区(含CRC的完整帧)
 *  @param[in]  bufSize  - 缓冲区大小
 *  @return uint16 - 完整帧长度(含CRC), 0表示失败
 */
uint16 Sungrow_BuildSetFrame(uint8 funcCode, uint16 regAddr, const uint16 *pRegData, uint16 regCount, uint8 *pTxBuf, uint16 bufSize);

#endif
