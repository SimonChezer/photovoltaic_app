#include "sungrow.h"
#include <stddef.h>
#include <string.h>

/*============================================================================
 *  阳光电源厂家命令表
 *  格式: {寄存器地址, 寄存器个数, 解析类型, 存储偏移}
 *  后期按需补充更多寄存器条目
 *============================================================================*/
static const PvModbusCmdEntry_t s_sungrowCmdTable[] = {
/* 寄存器地址  寄存器数  功能码  解析类型                  存储偏移(offsetof) */
/* ── 单寄存器读取(逐个读取) ──*/
{ 0x139A,     1,     0x04,  PV_PARSE_TYPE_UINT16,  offsetof(PvInverterData_t, uPhaseA)            },  /* A相电压 */
{ 0x139B,     1,     0x04,  PV_PARSE_TYPE_UINT16,  offsetof(PvInverterData_t, uPhaseB)            },  /* B相电压 */
{ 0x139C,     1,     0x04,  PV_PARSE_TYPE_UINT16,  offsetof(PvInverterData_t, uPhaseC)            },  /* C相电压 */
{ 0x139D,     1,     0x04,  PV_PARSE_TYPE_UINT16,  offsetof(PvInverterData_t, iPhaseA)            },  /* A相电流 */
{ 0x139E,     1,     0x04,  PV_PARSE_TYPE_UINT16,  offsetof(PvInverterData_t, iPhaseB)            },  /* B相电流 */
{ 0x139F,     1,     0x04,  PV_PARSE_TYPE_UINT16,  offsetof(PvInverterData_t, iPhaseC)            },  /* C相电流 */

/* ── 有功功率(5030-5031, S32, 低字在前) ── */
{ 0x13A6,     2,     0x04,  PV_PARSE_TYPE_S32_LE,  offsetof(PvInverterData_t, totalActivePower) },  /* 总有功功率 */

/* ── 无功功率(5032-5033, S32, 低字在前) ── */
{ 0x13A8,     2,     0x04,  PV_PARSE_TYPE_S32_LE,  offsetof(PvInverterData_t, totalReactivePower) },  /* 总无功功率 */

/* ── 功率因数(5034, S16) ── */
{ 0x13AA,     1,     0x04,  PV_PARSE_TYPE_S16,     offsetof(PvInverterData_t, totalPowerFactor) },  /* 总功率因数 */

{ 0x138A,     1,     0x04,  PV_PARSE_TYPE_UINT16,  offsetof(PvInverterData_t, todayEnergy)            },  /* 日发电量 */
{ 0x138B,     2,     0x04,  PV_PARSE_TYPE_U32_LE,  offsetof(PvInverterData_t, totalEnergy)            },  /* 总发电量 */
};
#define SUNGROW_CMD_TABLE_SIZE  (sizeof(s_sungrowCmdTable) / sizeof(s_sungrowCmdTable[0]))

/*============================================================================
 *  BCD转uint16辅助函数
 *  例如: 0x08FC BCD -> 8*1000 + 0*100 + 15*10 + 12 = 无效
 *  但本例中 0x08FC 直接就是十进制2300,说明寄存器值=实际值*10
 *  此处按标准BCD解码: 每4bit代表一个十进制位
 *============================================================================*/
static uint16 PvSouth_BcdToUint16(uint16 bcdVal)
{
  uint16 result = 0;
  uint16 multiplier = 1;
  uint8 i;
  uint8 digit;

  for (i = 0; i < 4; i++)
  {
    digit = (uint8)((bcdVal >> (i * 4)) & 0x0F);
    if (digit > 9)
    {
      /* 非法BCD位,直接返回原始值 */
      return bcdVal;
    }
    result += digit * multiplier;
    multiplier *= 10;
  }

  return result;
}

static Os_Ubool_t Sungrow_StoreU16ByRegAddr(PvInverterData_t *pData, uint16 regAddr, uint16 value)
{
  switch (regAddr)
  {
    case 0x139A:
      pData->uPhaseA = value;
      break;
    case 0x139B:
      pData->uPhaseB = value;
      break;
    case 0x139C:
      pData->uPhaseC = value;
      break;
    case 0x139D:
      pData->iPhaseA = SCALE_U16(value, 1);
      break;
    case 0x139E:
      pData->iPhaseB = SCALE_U16(value, 1);
      break;
    case 0x139F:
      pData->iPhaseC = SCALE_U16(value, 1);
      break;
    case 0x13AA:
      pData->totalPowerFactor = (int16)value;
      break;
    case 0x138A:
      pData->todayEnergy = value;
      break;
    default:
      return INOS_FALSE;
  }

  return INOS_TRUE;
}

static Os_Ubool_t Sungrow_StoreS32ByRegAddr(PvInverterData_t *pData, uint16 regAddr, int32 value)
{
  switch (regAddr)
  {
    case 0x13A6:
      pData->totalActivePower = SCALE_I32(value, 4);
      break;
    case 0x13A8:
      pData->totalReactivePower = SCALE_I32(value, 4);
      break;
    default:
      return INOS_FALSE;
  }

  return INOS_TRUE;
}

static Os_Ubool_t Sungrow_StoreU32ByRegAddr(PvInverterData_t *pData, uint16 regAddr, uint32 value)
{
  switch (regAddr)
  {
    case 0x138B:
      pData->totalEnergy = value;
      break;
    default:
      return INOS_FALSE;
  }

  return INOS_TRUE;
}

/*============================================================================
 *  驱动实例
 *============================================================================*/
/** @brief 阳光电源厂家驱动实例 */
static PvSouth_Driver_t s_sungrowDriver = {
    .id           = PV_SOUTH_ID_SUNGROW,
    .name         = "Sungrow",
    .Init         = Sungrow_Init,
    .ReadData     = Sungrow_ReadData,
    .ParseResponse = Sungrow_ParseResponse,
    .GetCmdTable  = Sungrow_GetCmdTable,
    .BuildSetFrame = Sungrow_BuildSetFrame,
};

void Sungrow_Register(void)
{
  PvSouth_RegisterDriver(&s_sungrowDriver);
}

void Sungrow_Init(void)
{
  Inos_Print("Sungrow_Init");
}

void Sungrow_ReadData(uint8 *pData, uint16 len)
{
  uint8 frame[64] = {0};
  uint16 crc;

  if (pData == NULL || len == 0 || len > (sizeof(frame) - 2))
  {
    return;
  }

  /* 拷贝不含CRC的数据部分 */
  memcpy(frame, pData, len);

  /* 计算CRC并追加(小端序: 低字节在前) */
  crc = PvSouth_Crc16Modbus(frame, len);
  frame[len]     = (uint8)(crc & 0xFF);
  frame[len + 1] = (uint8)((crc >> 8) & 0xFF);

  /* 发送完整帧 */
  Inos_Drv_South485Uart_Send(frame, len + 2);
}

/*============================================================================
 *  Modbus RTU应答帧解析 (支持多种功能码)
 *
 *  支持的功能码应答格式:
 *  03 (读保持寄存器): [addr][03][bytecount][data...][CRC_L][CRC_H]
 *  04 (读输入寄存器): [addr][04][bytecount][data...][CRC_L][CRC_H]
 *  06 (写单个寄存器): [addr][06][regAddr_H][regAddr_L][value_H][value_L][CRC_L][CRC_H]
 *  10 (写多个寄存器): [addr][10][regAddr_H][regAddr_L][regCount_H][regCount_L][CRC_L][CRC_H]
 *  84/83 (错误应答):  [addr][80+funcCode][errorCode][CRC_L][CRC_H]
 *
 *  示例:
 *    01 04 02 08 FC BE B1  -> 读输入寄存器, 数据0x08FC(BCD=2300)
 *    01 03 02 00 13 F9 89  -> 读保持寄存器, 数据0x0013
 *    01 06 0B FE 00 A1 2B A6 -> 写单个寄存器确认
 *    01 84 02 C2 C1        -> 错误应答, 错误码0x02(非法数据地址)
 *============================================================================*/
Os_Ubool_t Sungrow_ParseResponse(uint8 *pRxBuf, uint16 rxLen, PvInverterData_t *pData, const PvModbusCmdEntry_t *pCmdEntry)
{
  uint8 devAddr;
  uint8 funcCode;
  uint16 rxCrc;
  uint16 calcCrc;

  if (pRxBuf == NULL || pData == NULL || pCmdEntry == NULL || rxLen < 5)
  {
    Inos_Print("Sungrow: 应答帧参数错误");
    return INOS_FALSE;
  }

  /* 解析帧头 */
  devAddr  = pRxBuf[0];
  funcCode = pRxBuf[1];

  /* 基本校验: 设备地址(使用运行时地址,而非硬编码默认值) */
  if (devAddr != PvSouth_GetDevAddr())
  {
    Inos_Print("Sungrow: 设备地址不匹配 0x%02X (期望0x%02X)", devAddr, PvSouth_GetDevAddr());
    return INOS_FALSE;
  }

  /* 错误应答处理: 功能码最高位为1表示错误 */
  if (funcCode & 0x80)
  {
    uint8 errCode = pRxBuf[2];
    Inos_Print("Sungrow: 设备返回错误 功能码=0x%02X 错误码=0x%02X", funcCode, errCode);
    return INOS_FALSE;
  }

  /* 根据功能码分别处理 */
  switch (funcCode)
  {
    /*------------------------------------------------------------
     *  03: 读保持寄存器 / 04: 读输入寄存器
     *  应答格式: [addr][func][byteCount][data...][CRC_L][CRC_H]
     *------------------------------------------------------------*/
    case 0x03:
    case 0x04:
    {
      uint8 byteCount;
      uint16 expectedByteCount;

      if (rxLen < 5)
      {
        Inos_Print("Sungrow: 读应答帧长度不足 %u", rxLen);
        return INOS_FALSE;
      }

      byteCount = pRxBuf[2];
      expectedByteCount = (uint16)(pCmdEntry->regCount * 2u);

      if ((uint16)byteCount != expectedByteCount)
      {
        Inos_Print("Sungrow: byteCount mismatch byteCount=%u expected=%u", byteCount, expectedByteCount);
        return INOS_FALSE;
      }

      /* 帧长度校验: 3(头) + byteCount + 2(CRC) */
      if (rxLen < (uint16)(3 + byteCount + 2))
      {
        Inos_Print("Sungrow: 应答帧长度不足 %u, 期望%u", rxLen, (uint16)(3 + byteCount + 2));
        return INOS_FALSE;
      }

      /* CRC校验 */
      rxCrc = (uint16)pRxBuf[3 + byteCount] | ((uint16)pRxBuf[3 + byteCount + 1] << 8);
      calcCrc = PvSouth_Crc16Modbus(pRxBuf, 3 + byteCount);
      if (rxCrc != calcCrc)
      {
        Inos_Print("Sungrow: CRC校验失败 rx=0x%04X calc=0x%04X", rxCrc, calcCrc);
        return INOS_FALSE;
      }

      /* 提取数据(根据解析类型分别处理) */
      if (byteCount >= 2)
      {
        uint8 regNum = byteCount / 2;

        if ((pCmdEntry->parseType == PV_PARSE_TYPE_S32_LE || pCmdEntry->parseType == PV_PARSE_TYPE_S32_BE) && regNum >= 2)
        {
          /* 根据解析类型自动判断端序 */
          int32 value32 = (pCmdEntry->parseType == PV_PARSE_TYPE_S32_LE)
                        ? MODBUS_S32_LE(pRxBuf, 3) : MODBUS_S32_BE(pRxBuf, 3);

          if (Sungrow_StoreS32ByRegAddr(pData, pCmdEntry->regAddr, value32) == INOS_FALSE)
          {
            int32 *pDest32 = (int32 *)((uint8 *)pData + pCmdEntry->dataOffset);
            *pDest32 = value32;
          }
          Inos_Print("Sungrow: S32 reg=0x%04X val=%d (0x%08X)", pCmdEntry->regAddr, (int)value32, (uint32)value32);
        }
        else if ((pCmdEntry->parseType == PV_PARSE_TYPE_U32_LE || pCmdEntry->parseType == PV_PARSE_TYPE_U32_BE) && regNum >= 2)
        {
          /* 根据解析类型自动判断端序 */
          uint32 valueU32 = (pCmdEntry->parseType == PV_PARSE_TYPE_U32_LE)
                          ? MODBUS_U32_LE(pRxBuf, 3) : MODBUS_U32_BE(pRxBuf, 3);

          if (Sungrow_StoreU32ByRegAddr(pData, pCmdEntry->regAddr, valueU32) == INOS_FALSE)
          {
            uint32 *pDestU32 = (uint32 *)((uint8 *)pData + pCmdEntry->dataOffset);
            *pDestU32 = valueU32;
          }
          Inos_Print("Sungrow: U32 reg=0x%04X val=%u (0x%08X)", pCmdEntry->regAddr, (unsigned)valueU32, valueU32);
        }
        else if (pCmdEntry->parseType == PV_PARSE_TYPE_S16 && regNum >= 1)
        {
          /* S16: high byte first, low byte second. */
          uint16 raw = ((uint16)pRxBuf[3] << 8) | (uint16)pRxBuf[4];

          if (Sungrow_StoreU16ByRegAddr(pData, pCmdEntry->regAddr, raw) == INOS_FALSE)
          {
            int16 *pDest16 = (int16 *)((uint8 *)pData + pCmdEntry->dataOffset);
            *pDest16 = (int16)raw;
          }
          Inos_Print("Sungrow: S16 reg=0x%04X val=%d (0x%04X)", pCmdEntry->regAddr, (int)(int16)raw, (uint16)raw);
        }
        else
        {
          /* Store by register address instead of assuming the C struct is register-contiguous. */
          uint16 *pDest = (uint16 *)((uint8 *)pData + pCmdEntry->dataOffset);
          uint8 regIdx;

          for (regIdx = 0; regIdx < regNum; regIdx++)
          {
            uint16 regAddr = (uint16)(pCmdEntry->regAddr + regIdx);
            uint16 rxData = ((uint16)pRxBuf[3 + regIdx * 2] << 8) | (uint16)pRxBuf[4 + regIdx * 2];
            uint16 rawValue;

            /* 按寄存器地址查找命令表,自动判断是否为32位类型及端序 */
            {
              const PvModbusCmdEntry_t *pLookup = PvSouth_FindCmdEntryByRegAddr(regAddr);

              if (pLookup != NULL && (pLookup->parseType == PV_PARSE_TYPE_S32_LE || pLookup->parseType == PV_PARSE_TYPE_S32_BE)
                  && ((uint8)(regIdx + 1) < regNum))
              {
                int32 value32 = (pLookup->parseType == PV_PARSE_TYPE_S32_LE)
                              ? MODBUS_S32_LE(pRxBuf, 3 + regIdx * 2) : MODBUS_S32_BE(pRxBuf, 3 + regIdx * 2);

                if (Sungrow_StoreS32ByRegAddr(pData, regAddr, value32) == INOS_FALSE)
                {
                  int32 *pDest32 = (int32 *)((uint8 *)pData + pLookup->dataOffset);
                  *pDest32 = value32;
                }
                Inos_Print("Sungrow: func=0x%02X reg=0x%04X S32 val=%d", funcCode, regAddr, (int)value32);
                regIdx++;
                continue;
              }

              if (pLookup != NULL && (pLookup->parseType == PV_PARSE_TYPE_U32_LE || pLookup->parseType == PV_PARSE_TYPE_U32_BE)
                  && ((uint8)(regIdx + 1) < regNum))
              {
                uint32 valueU32 = (pLookup->parseType == PV_PARSE_TYPE_U32_LE)
                                ? MODBUS_U32_LE(pRxBuf, 3 + regIdx * 2) : MODBUS_U32_BE(pRxBuf, 3 + regIdx * 2);

                if (Sungrow_StoreU32ByRegAddr(pData, regAddr, valueU32) == INOS_FALSE)
                {
                  uint32 *pDestU32 = (uint32 *)((uint8 *)pData + pLookup->dataOffset);
                  *pDestU32 = valueU32;
                }
                Inos_Print("Sungrow: func=0x%02X reg=0x%04X U32 val=%u", funcCode, regAddr, (unsigned)valueU32);
                regIdx++;
                continue;
              }
            }

            if (pCmdEntry->parseType == PV_PARSE_TYPE_BCD16)
            {
              rawValue = PvSouth_BcdToUint16(rxData);
            }
            else
            {
              rawValue = rxData;
            }

            if (Sungrow_StoreU16ByRegAddr(pData, regAddr, rawValue) == INOS_FALSE)
            {
              pDest[regIdx] = rawValue;
            }
            Inos_Print("Sungrow: func=0x%02X reg=0x%04X data=0x%04X val=%u", funcCode, regAddr, rxData, rawValue);
          }
        }
      }
      break;
    }

    /*------------------------------------------------------------
     *  06: 写单个寄存器 (应答与请求格式相同)
     *  应答格式: [addr][06][regAddr_H][regAddr_L][value_H][value_L][CRC_L][CRC_H]
     *------------------------------------------------------------*/
    case 0x06:
    {
      /* 帧长度固定: 8字节 */
      if (rxLen < 8)
      {
        Inos_Print("Sungrow: 06应答帧长度不足 %u", rxLen);
        return INOS_FALSE;
      }

      /* CRC校验 */
      rxCrc = (uint16)pRxBuf[6] | ((uint16)pRxBuf[7] << 8);
      calcCrc = PvSouth_Crc16Modbus(pRxBuf, 6);
      if (rxCrc != calcCrc)
      {
        Inos_Print("Sungrow: 06 CRC校验失败 rx=0x%04X calc=0x%04X", rxCrc, calcCrc);
        return INOS_FALSE;
      }

      Inos_Print("Sungrow: 写单寄存器确认 reg=0x%02X%02X val=0x%02X%02X",
                 pRxBuf[2], pRxBuf[3], pRxBuf[4], pRxBuf[5]);
      break;
    }

    /*------------------------------------------------------------
     *  10: 写多个寄存器
     *  应答格式: [addr][10][regAddr_H][regAddr_L][regCount_H][regCount_L][CRC_L][CRC_H]
     *------------------------------------------------------------*/
    case 0x10:
    {
      /* 帧长度固定: 8字节 */
      if (rxLen < 8)
      {
        Inos_Print("Sungrow: 10应答帧长度不足 %u", rxLen);
        return INOS_FALSE;
      }

      /* CRC校验 */
      rxCrc = (uint16)pRxBuf[6] | ((uint16)pRxBuf[7] << 8);
      calcCrc = PvSouth_Crc16Modbus(pRxBuf, 6);
      if (rxCrc != calcCrc)
      {
        Inos_Print("Sungrow: 10 CRC校验失败 rx=0x%04X calc=0x%04X", rxCrc, calcCrc);
        return INOS_FALSE;
      }

      Inos_Print("Sungrow: 写多寄存器确认 reg=0x%02X%02X count=0x%02X%02X",
                 pRxBuf[2], pRxBuf[3], pRxBuf[4], pRxBuf[5]);
      break;
    }

    /*------------------------------------------------------------
     *  未支持的功能码
     *------------------------------------------------------------*/
    default:
    {
      Inos_Print("Sungrow: 未支持的功能码 0x%02X", funcCode);
      return INOS_FALSE;
    }
  }

  return INOS_TRUE;
}

const PvModbusCmdEntry_t *Sungrow_GetCmdTable(uint16 *pCmdNum)
{
  if (pCmdNum != NULL)
  {
    *pCmdNum = (uint16)SUNGROW_CMD_TABLE_SIZE;
  }
  return s_sungrowCmdTable;
}

uint16 Sungrow_BuildSetFrame(uint8 funcCode, uint16 regAddr, const uint16 *pRegData, uint16 regCount, uint8 *pTxBuf, uint16 bufSize)
{
  uint16 crc;
  uint16 frameLen;
  uint16 i;

  if (pRegData == NULL || pTxBuf == NULL)
  {
    return 0;
  }

  switch (funcCode)
  {
    /*------------------------------------------------------------
     *  0x06: 写单个寄存器
     *  帧格式: [addr][06][regAddr_H][regAddr_L][data_H][data_L][CRC_L][CRC_H]
     *  示例:   01 06 0B EA 17 70 A4 0E
     *------------------------------------------------------------*/
    case 0x06:
    {
      if (bufSize < 8 || regCount != 1)
      {
        return 0;
      }

      frameLen = 8;
      pTxBuf[0] = PvSouth_GetDevAddr();
      pTxBuf[1] = 0x06;
      pTxBuf[2] = (uint8)(regAddr >> 8);
      pTxBuf[3] = (uint8)(regAddr & 0xFF);
      pTxBuf[4] = (uint8)(pRegData[0] >> 8);
      pTxBuf[5] = (uint8)(pRegData[0] & 0xFF);
      crc = PvSouth_Crc16Modbus(pTxBuf, 6);
      pTxBuf[6] = (uint8)(crc & 0xFF);
      pTxBuf[7] = (uint8)((crc >> 8) & 0xFF);
      break;
    }

    /*------------------------------------------------------------
     *  0x10: 写多个寄存器
     *  帧格式: [addr][10][regAddr_H][regAddr_L][regCount_H][regCount_L]
     *          [byteCount][data_H][data_L]...[CRC_L][CRC_H]
     *  示例:   01 10 0B EA 00 02 04 17 70 00 64 CRC_L CRC_H
     *------------------------------------------------------------*/
    case 0x10:
    {
      uint16 byteCount;
      uint16 minBufSize;

      if (regCount == 0 || regCount > 123)
      {
        Inos_Print("Sungrow: 0x10寄存器个数无效 %u", regCount);
        return 0;
      }

      byteCount = regCount * 2;
      frameLen = 9 + byteCount; /* addr(1) + func(1) + regAddr(2) + regCount(2) + byteCount(1) + data(N) + CRC(2) */
      minBufSize = frameLen;

      if (bufSize < minBufSize)
      {
        Inos_Print("Sungrow: 0x10缓冲区不足 need=%u have=%u", minBufSize, bufSize);
        return 0;
      }

      pTxBuf[0] = PvSouth_GetDevAddr();
      pTxBuf[1] = 0x10;
      pTxBuf[2] = (uint8)(regAddr >> 8);
      pTxBuf[3] = (uint8)(regAddr & 0xFF);
      pTxBuf[4] = (uint8)(regCount >> 8);
      pTxBuf[5] = (uint8)(regCount & 0xFF);
      pTxBuf[6] = (uint8)byteCount;

      /* 填充数据(大端序: 高字节在前) */
      for (i = 0; i < regCount; i++)
      {
        pTxBuf[7 + i * 2] = (uint8)(pRegData[i] >> 8);
        pTxBuf[8 + i * 2] = (uint8)(pRegData[i] & 0xFF);
      }

      /* 计算CRC(不含CRC本身) */
      crc = PvSouth_Crc16Modbus(pTxBuf, frameLen - 2);
      pTxBuf[frameLen - 2] = (uint8)(crc & 0xFF);
      pTxBuf[frameLen - 1] = (uint8)((crc >> 8) & 0xFF);
      break;
    }

    default:
    {
      Inos_Print("Sungrow: BuildSetFrame 不支持功能码 0x%02X", funcCode);
      return 0;
    }
  }

  return frameLen;
}
