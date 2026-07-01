#include "pv_south.h"
#include <string.h>

/** CRC-16 Modbus 查表法查找表 */
static const uint16 s_crc16Table[256] = {
  0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241,
  0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
  0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40,
  0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
  0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40,
  0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
  0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641,
  0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
  0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240,
  0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
  0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41,
  0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
  0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41,
  0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
  0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640,
  0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
  0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240,
  0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
  0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41,
  0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
  0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41,
  0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
  0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640,
  0x7200, 0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041,
  0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241,
  0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
  0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40,
  0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
  0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40,
  0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
  0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641,
  0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040
};

/** 已注册的厂家驱动表 */
static PvSouth_Driver_t *s_driverTable[PV_SOUTH_ID_MAX];

/** 当前选中的厂家驱动 */
static PvSouth_Driver_t *s_currentDriver = NULL;

/** 当前厂家ID */
static uint16 s_currentId = PV_SOUTH_ID_INVALID;

/** 全局逆变器数据实例 */
PvInverterData_t s_inverterData;

/** 厂家切换后需要重置状态机的标志 */
static uint8 s_needPollReset = 0;

/** 当前Modbus从机地址(运行时可修改) */
static uint8 s_devAddr = PV_SOUTH_DEV_ADDR;

/** 从机地址变更待生效标志 */
static uint8 s_needAddrChange = 0;

/** 待生效的新从机地址 */
static uint8 s_newDevAddr = PV_SOUTH_DEV_ADDR;

void PvSouth_RegisterDriver(PvSouth_Driver_t *driver)
{
  if (driver == NULL || driver->id == PV_SOUTH_ID_INVALID || driver->id >= PV_SOUTH_ID_MAX)
  {
    return;
  }
  s_driverTable[driver->id] = driver;
}

Os_Ubool_t PvSouth_SetId(uint16 id)
{
  if (id == PV_SOUTH_ID_INVALID || id >= PV_SOUTH_ID_MAX)
  {
    Inos_Print("PvSouth: 无效厂家ID=%u", id);
    return INOS_FALSE;
  }

  if (s_driverTable[id] == NULL)
  {
    Inos_Print("PvSouth: 厂家ID=%u 未注册", id);
    return INOS_FALSE;
  }

  s_currentId = id;
  s_currentDriver = s_driverTable[id];

  Inos_Print("PvSouth: 切换厂家 [%s](ID=%u)", s_currentDriver->name, s_currentId);

  /* 切换后自动重新初始化(清零数据+调用厂家Init) */
  PvSouth_Init();

  /* 标记状态机需要重置,下次PollProcess时自动重置 */
  s_needPollReset = 1;

  return INOS_TRUE;
}

uint16 PvSouth_GetId(void)
{
  return s_currentId;
}

const char *PvSouth_GetName(void)
{
  if (s_currentDriver != NULL)
  {
    return s_currentDriver->name;
  }
  return "NONE";
}

void PvSouth_SetDevAddr(uint8 addr)
{
  if (addr == 0 || addr > 247)
  {
    Inos_Print("PvSouth: 无效从机地址 %u(有效范围1~247)", addr);
    return;
  }

  s_newDevAddr = addr;
  s_needAddrChange = 1;
  Inos_Print("PvSouth: 从机地址将在当前命令完成后变更为 0x%02X", addr);
}

uint8 PvSouth_GetDevAddr(void)
{
  return s_devAddr;
}

void PvSouth_Init(void)
{
  Inos_Print("当前ID: %u", s_currentId);

  if (s_currentDriver == NULL)
  {
    Inos_Print("PvSouth: 未选择厂家, 跳过初始化");
    return;
  }

  /* 初始化逆变器数据为0xFF(标记未读取) */
  memset(&s_inverterData, 0xFF, sizeof(s_inverterData));

  if (s_currentDriver->Init != NULL)
  {
    s_currentDriver->Init();
  }
}

void PvSouth_ReadData(uint8 *pData, uint16 len)
{
  if (s_currentDriver == NULL)
  {
    Inos_Print("PvSouth: 未选择厂家, ReadData失败");
    return;
  }

  if (s_currentDriver->ReadData != NULL)
  {
    s_currentDriver->ReadData(pData, len);
  }
  else
  {
    Inos_Print("PvSouth: [%s] 不支持ReadData接口", s_currentDriver->name);
  }
}

Os_Ubool_t PvSouth_ParseResponse(uint8 *pRxBuf, uint16 rxLen, const PvModbusCmdEntry_t *pCmdEntry)
{
  if (s_currentDriver == NULL)
  {
    Inos_Print("PvSouth: 未选择厂家, ParseResponse失败");
    return INOS_FALSE;
  }

  if (s_currentDriver->ParseResponse != NULL)
  {
    return s_currentDriver->ParseResponse(pRxBuf, rxLen, &s_inverterData, pCmdEntry);
  }
  else
  {
    Inos_Print("PvSouth: [%s] 不支持ParseResponse接口", s_currentDriver->name);
    return INOS_FALSE;
  }
}

uint16 PvSouth_BuildSetFrame(uint8 funcCode, uint16 regAddr, const uint16 *pRegData, uint16 regCount, uint8 *pTxBuf, uint16 bufSize)
{
  if (s_currentDriver == NULL)
  {
    Inos_Print("PvSouth: 未选择厂家, BuildSetFrame失败");
    return 0;
  }

  if (s_currentDriver->BuildSetFrame != NULL)
  {
    return s_currentDriver->BuildSetFrame(funcCode, regAddr, pRegData, regCount, pTxBuf, bufSize);
  }
  else
  {
    Inos_Print("PvSouth: [%s] 不支持BuildSetFrame接口", s_currentDriver->name);
    return 0;
  }
}

int16 PvSouth_WaitResponse(uint8 *pRxBuf, uint16 bufSize, uint32 timeoutMs)
{
  int16 rxLen;
  uint32 elapsed = 0;
  uint32 pollInterval = 500;  /* 500ms轮询间隔 */

  if (pRxBuf == NULL || bufSize == 0)
  {
    return -2;
  }

  while (elapsed < timeoutMs)
  {
    rxLen = Inos_Drv_South485Uart_Rec(pRxBuf, bufSize);
    if (rxLen > 0)
    {
      return rxLen;
    }

    Inos_Task_DelayMs(pollInterval);
    elapsed += pollInterval;
  }

  return -1;  /* 超时 */
}

const PvModbusCmdEntry_t *PvSouth_GetCmdTable(uint16 *pCmdNum)
{
  if (s_currentDriver == NULL)
  {
    if (pCmdNum != NULL) *pCmdNum = 0;
    return NULL;
  }

  if (s_currentDriver->GetCmdTable != NULL)
  {
    return s_currentDriver->GetCmdTable(pCmdNum);
  }

  if (pCmdNum != NULL) *pCmdNum = 0;
  return NULL;
}

const PvModbusCmdEntry_t *PvSouth_FindCmdEntryByRegAddr(uint16 regAddr)
{
  uint16 cmdNum;
  const PvModbusCmdEntry_t *pCmdTable = PvSouth_GetCmdTable(&cmdNum);
  uint16 i;

  if (pCmdTable == NULL || cmdNum == 0)
  {
    return NULL;
  }

  for (i = 0; i < cmdNum; i++)
  {
    if (pCmdTable[i].regAddr == regAddr)
    {
      return &pCmdTable[i];
    }
  }

  return NULL;
}

const PvInverterData_t *PvSouth_GetInverterData(void)
{
  return &s_inverterData;
}

PvInverterData_t *PvSouth_GetInverterDataRW(void)
{
  return &s_inverterData;
}

uint16 PvSouth_Crc16Modbus(const uint8 *pData, uint16 len)
{
  uint8 index;
  uint16 crc = 0xFFFF;

  while (len--)
  {
    index = (uint8)(crc ^ *pData);
    crc = (crc >> 8) ^ s_crc16Table[index];
    pData++;
  }

  return crc;
}

/*============================================================================
 *  Modbus状态机实现
 *============================================================================*/

/** @brief 状态机: 空闲状态,等待下一轮抄读周期 */
static void PvSouth_StateIdle(PvSouth_PollCtrl_t *pCtrl)
{
  uint64 elapsed = Inos_MsCount_Get() - pCtrl->cycleTimerMs;
  if (elapsed < PV_SOUTH_CYCLE_INTERVAL_MS)
  {
    return;
  }

  /* 获取命令表 */
  pCtrl->pCmdTable = PvSouth_GetCmdTable(&pCtrl->cmdNum);
  if (pCtrl->pCmdTable == NULL || pCtrl->cmdNum == 0)
  {
    Inos_Print("PvSouth: 命令表为空");
    return;
  }

  /* 开始新一轮抄读 */
  pCtrl->cmdIdx = 0;
  pCtrl->retryCount = 0;
  pCtrl->state = PV_SOUTH_STATE_SEND;
  Inos_Print("PvSouth: === 开始新一轮抄读 ===");
}

/** @brief 状态机: 组帧并发送当前命令 */
static void PvSouth_StateSend(PvSouth_PollCtrl_t *pCtrl)
{
  const PvModbusCmdEntry_t *pEntry = &pCtrl->pCmdTable[pCtrl->cmdIdx];
  uint8 drainBuf[PV_SOUTH_RX_BUF_SIZE];

  /* Drain stale data before sending a new request, so late replies are not parsed as this command. */
  while (Inos_Drv_South485Uart_Rec(drainBuf, sizeof(drainBuf)) > 0) { }

  /* 组装Modbus RTU请求帧(不含CRC) */
  pCtrl->txBuf[0] = s_devAddr;
  pCtrl->txBuf[1] = pEntry->funcCode;
  pCtrl->txBuf[2] = (uint8)(pEntry->regAddr >> 8);
  pCtrl->txBuf[3] = (uint8)(pEntry->regAddr & 0xFF);
  pCtrl->txBuf[4] = (uint8)(pEntry->regCount >> 8);
  pCtrl->txBuf[5] = (uint8)(pEntry->regCount & 0xFF);

  /* 发送(组帧+CRC+485发送) */
  PvSouth_ReadData(pCtrl->txBuf, 6);
  /* 记录完整帧长度用于READ_WAIT_RX回声检测; 0x04请求帧固定8字节(1+1+2+2+2 CRC) */
  pCtrl->txFrameLen = 8;

  /* 记录发送时间,进入等待应答 */
  pCtrl->stateTimerMs = Inos_MsCount_Get();
  pCtrl->state = PV_SOUTH_STATE_WAIT_RX;

  Inos_Print("PvSouth: 发送 cmd[%u/%u] reg=0x%04X retry=%u",
             pCtrl->cmdIdx + 1, pCtrl->cmdNum, pEntry->regAddr, pCtrl->retryCount);
}

/** @brief 状态机: 非阻塞轮询接收应答 */
static void PvSouth_StateWaitRx(PvSouth_PollCtrl_t *pCtrl)
{
  /* 尝试非阻塞接收 */
  pCtrl->rxLen = Inos_Drv_South485Uart_Rec(pCtrl->rxBuf, sizeof(pCtrl->rxBuf));

  if (pCtrl->rxLen > 0)
  {
    /* ── RS485回声检测: 如果收到的数据与发出的帧相同,说明是硬件回声,丢弃并继续等待 ── */
    if ((uint16)pCtrl->rxLen == pCtrl->txFrameLen &&
        memcmp(pCtrl->rxBuf, pCtrl->txBuf, pCtrl->txFrameLen) == 0)
    {
      Inos_Print("PvSouth: RS485 echo detected (%d bytes), discarded", pCtrl->rxLen);
      pCtrl->rxLen = 0;
      /* 不转状态,继续在此等待真正的应答 */
      return;
    }

    /* 收到非回声数据,进入解析 */
    Inos_Print("PvSouth: 收到应答 %d 字节", pCtrl->rxLen);
    pCtrl->state = PV_SOUTH_STATE_PARSE;
    return;
  }

  /* 检查超时 */
  {
    uint64 elapsed = Inos_MsCount_Get() - pCtrl->stateTimerMs;
    if (elapsed >= PV_SOUTH_RX_TIMEOUT_MS)
    {
      Inos_Print("PvSouth: cmd[%u] 超时 retry=%u", pCtrl->cmdIdx, pCtrl->retryCount);
      pCtrl->retryCount++;

      if (pCtrl->retryCount < PV_SOUTH_MAX_RETRY)
      {
        /* 重试: 回到发送 */
        pCtrl->state = PV_SOUTH_STATE_SEND;
      }
      else
      {
        /* 重试耗尽: 跳过 */
        Inos_Print("PvSouth: cmd[%u] 重试耗尽,跳过", pCtrl->cmdIdx);
        pCtrl->state = PV_SOUTH_STATE_NEXT_CMD;
      }
    }
  }
}

/** @brief 状态机: 解析应答帧并存储 */
static void PvSouth_StateParse(PvSouth_PollCtrl_t *pCtrl)
{
  Os_Ubool_t ret;

  ret = PvSouth_ParseResponse(pCtrl->rxBuf, (uint16)pCtrl->rxLen, &pCtrl->pCmdTable[pCtrl->cmdIdx]);

  if (ret == INOS_TRUE)
  {
    Inos_Print("PvSouth: cmd[%u] 解析成功", pCtrl->cmdIdx);
  }
  else
  {
    Inos_Print("PvSouth: cmd[%u] 解析失败 retry=%u", pCtrl->cmdIdx, pCtrl->retryCount);
    pCtrl->retryCount++;

    if (pCtrl->retryCount < PV_SOUTH_MAX_RETRY)
    {
      pCtrl->state = PV_SOUTH_STATE_SEND;
      return;
    }
    Inos_Print("PvSouth: cmd[%u] 解析重试耗尽,跳过", pCtrl->cmdIdx);
  }

  pCtrl->state = PV_SOUTH_STATE_NEXT_CMD;
}

/** @brief 状态机: 推进到下一条命令或完成一轮 */
static void PvSouth_StateNextCmd(PvSouth_PollCtrl_t *pCtrl)
{
  pCtrl->cmdIdx++;
  pCtrl->retryCount = 0;

  /* 从机地址变更: 在当前命令完成后生效,不打断状态机 */
  if (s_needAddrChange)
  {
    s_needAddrChange = 0;
    s_devAddr = s_newDevAddr;
    Inos_Print("PvSouth: 从机地址已变更为 0x%02X", s_devAddr);
  }

  if (pCtrl->cmdIdx >= pCtrl->cmdNum)
  {
    /* 一轮完成 */
    Inos_Print("PvSouth: === 一轮抄读完成 ===");
    pCtrl->cycleTimerMs = Inos_MsCount_Get();
    pCtrl->cycleCompleteFlag = 1;
    pCtrl->state = PV_SOUTH_STATE_IDLE;
  }
  else
  {
    /* 命令间隔延时 */
    Inos_Task_DelayMs(PV_SOUTH_CMD_GAP_MS);
    pCtrl->state = PV_SOUTH_STATE_SEND;
  }
}

/** @brief 状态机: 设置指令 - 组帧并发送(调用厂家抽象接口) */
static void PvSouth_StateSetSend(PvSouth_PollCtrl_t *pCtrl)
{
  uint16 frameLen;
  const uint16 *pDataPtr;

  /* 根据功能码选择数据源: 0x06使用单个数据,0x10使用数据缓冲区 */
  if (pCtrl->setFuncCode == 0x06)
  {
    pDataPtr = &pCtrl->setRegData;
  }
  else
  {
    pDataPtr = pCtrl->setRegDataBuf;
  }

  /* 调用当前厂家的BuildSetFrame组装完整帧(含CRC) */
  frameLen = PvSouth_BuildSetFrame(pCtrl->setFuncCode,
                                   pCtrl->setRegAddr,
                                   pDataPtr,
                                   pCtrl->setRegCount,
                                   pCtrl->txBuf,
                                   sizeof(pCtrl->txBuf));

  if (frameLen == 0)
  {
    Inos_Print("PvSouth: 设置帧组装失败(厂家不支持), 恢复抄读");
    PvSouth_RestoreFromSet(pCtrl);
    return;
  }

  pCtrl->setFrameLen = frameLen;
  Inos_Drv_South485Uart_Send(pCtrl->txBuf, pCtrl->setFrameLen);

  /* ── RS485回声排空: 发送后短延时等待echo到达,然后清空RX缓冲区 ──
   * 原理: echo是串口硬件回环,在字符传输完成后立即返回(约10ms内);
   *       逆变器应答需要至少3.5字符时间(~4ms)的静默间隔+处理延迟,通常>50ms。
   *       10ms延时足以让echo到达并被排空,而不会影响后续的逆变器应答。
   * 注意: 0x06应答帧与请求帧格式相同,不能用内容比较做echo检测,必须用时序排空。 */
  Inos_Task_DelayMs(10);
  {
    uint8 drainBuf[64];
    while (Inos_Drv_South485Uart_Rec(drainBuf, sizeof(drainBuf)) > 0) { /* 排空echo */ }
  }

  pCtrl->stateTimerMs = Inos_MsCount_Get();
  pCtrl->state = PV_SOUTH_STATE_SET_WAIT_RX;

  Inos_Print("PvSouth: 设置指令已发送 func=0x%02X reg=0x%04X data=0x%04X count=%u len=%u retry=%u",
             pCtrl->setFuncCode, pCtrl->setRegAddr, pCtrl->setRegData,
             pCtrl->setRegCount, pCtrl->setFrameLen, pCtrl->setRetryCount);
}

/** @brief 辅助函数: 从设置状态恢复到之前的抄读状态 */
void PvSouth_RestoreFromSet(PvSouth_PollCtrl_t *pCtrl)
{
  pCtrl->setPending = 0;
  pCtrl->state = pCtrl->savedState;
  pCtrl->cmdIdx = pCtrl->savedCmdIdx;
  pCtrl->retryCount = pCtrl->savedRetryCount;

  Inos_Print("PvSouth: 恢复抄读 state=%d cmdIdx=%u", pCtrl->state, pCtrl->cmdIdx);
}

/** @brief 状态机: 设置指令 - 等待应答 */
static void PvSouth_StateSetWaitRx(PvSouth_PollCtrl_t *pCtrl)
{
  int16 rxLen;
  uint64 elapsed;

  /* 非阻塞接收 */
  rxLen = Inos_Drv_South485Uart_Rec(pCtrl->rxBuf, sizeof(pCtrl->rxBuf));

  if (rxLen > 0)
  {
    /* 收到应答,校验并存储结果 */
    uint16 rxCrc, calcCrc;
    Os_Ubool_t parseOk = INOS_FALSE;

    /* 功能码校验: 过滤无关的抄读应答帧(如0x03/0x04读应答) */
    if (rxLen >= 2 && pCtrl->rxBuf[1] != pCtrl->setFuncCode)
    {
      Inos_Print("PvSouth: 设置等待中收到无关帧 func=0x%02X(期望0x%02X), 忽略",
                 pCtrl->rxBuf[1], pCtrl->setFuncCode);
      /* 不更新setResult,不恢复抄读,继续等待 */
      return;
    }

    if (rxLen >= 8)
    {
      rxCrc = (uint16)pCtrl->rxBuf[rxLen - 2] | ((uint16)pCtrl->rxBuf[rxLen - 1] << 8);
      calcCrc = PvSouth_Crc16Modbus(pCtrl->rxBuf, (uint16)(rxLen - 2));

      if (rxCrc == calcCrc)
      {
        /* 交给当前厂家ParseResponse处理(如JinLang已有0x06解析) */
        PvModbusCmdEntry_t dummyEntry;
        dummyEntry.regAddr = pCtrl->setRegAddr;
        dummyEntry.regCount = 1;
        dummyEntry.parseType = PV_PARSE_TYPE_UINT16;
        dummyEntry.dataOffset = 0;

        parseOk = PvSouth_ParseResponse(pCtrl->rxBuf, (uint16)rxLen, &dummyEntry);
      }
      else
      {
        Inos_Print("PvSouth: 设置应答CRC校验失败 rx=0x%04X calc=0x%04X", rxCrc, calcCrc);
      }
    }

    /* 存储结果 */
    {
      uint16 copyLen = (uint16)rxLen;
      if (copyLen > sizeof(pCtrl->setResult.response))
      {
        copyLen = sizeof(pCtrl->setResult.response);
      }
      memcpy(pCtrl->setResult.response, pCtrl->rxBuf, copyLen);
      pCtrl->setResult.responseLen = copyLen;
      pCtrl->setResult.success = parseOk;
      pCtrl->setResult.retryUsed = pCtrl->setRetryCount;
      pCtrl->setResult.devAddr = pCtrl->rxBuf[0];
      pCtrl->setResult.funcCode = pCtrl->rxBuf[1];
      pCtrl->setResult.regAddr = pCtrl->setRegAddr;
      pCtrl->setResult.regData = pCtrl->setRegData;
    }

    Inos_Print("PvSouth: 设置应答收到 len=%d result=%s",
               rxLen, parseOk ? "OK" : "FAIL");

    /* 恢复抄读调度 */
    PvSouth_RestoreFromSet(pCtrl);
    return;
  }

  /* 超时检查 */
  elapsed = Inos_MsCount_Get() - pCtrl->stateTimerMs;
  if (elapsed >= PV_SOUTH_SET_RX_TIMEOUT_MS)
  {
    pCtrl->setRetryCount++;
    Inos_Print("PvSouth: 设置应答超时 retry=%u", pCtrl->setRetryCount);

    if (pCtrl->setRetryCount < PV_SOUTH_SET_MAX_RETRY)
    {
      /* 重试: 回到SET_SEND */
      pCtrl->state = PV_SOUTH_STATE_SET_SEND;
    }
    else
    {
      /* 重试耗尽: 记录失败,恢复抄读 */
      Inos_Print("PvSouth: 设置指令重试耗尽,放弃");
      pCtrl->setResult.success = INOS_FALSE;
      pCtrl->setResult.retryUsed = pCtrl->setRetryCount;
      pCtrl->setResult.responseLen = 0;
      PvSouth_RestoreFromSet(pCtrl);
    }
  }
}

/** @brief 状态机处理函数类型 */
typedef void (*PvSouth_StateHandler_t)(PvSouth_PollCtrl_t *pCtrl);

/** @brief 状态机调度表 */
static PvSouth_StateHandler_t s_pollStateHandlers[] = {
  [PV_SOUTH_STATE_IDLE]         = PvSouth_StateIdle,
  [PV_SOUTH_STATE_SEND]         = PvSouth_StateSend,
  [PV_SOUTH_STATE_WAIT_RX]      = PvSouth_StateWaitRx,
  [PV_SOUTH_STATE_PARSE]        = PvSouth_StateParse,
  [PV_SOUTH_STATE_NEXT_CMD]     = PvSouth_StateNextCmd,
  [PV_SOUTH_STATE_SET_SEND]     = PvSouth_StateSetSend,
  [PV_SOUTH_STATE_SET_WAIT_RX]  = PvSouth_StateSetWaitRx,
};
#define PV_SOUTH_STATE_HANDLER_NUM  (sizeof(s_pollStateHandlers) / sizeof(s_pollStateHandlers[0]))

void PvSouth_PollInit(PvSouth_PollCtrl_t *pCtrl)
{
  if (pCtrl == NULL) return;
  memset(pCtrl, 0, sizeof(PvSouth_PollCtrl_t));
  pCtrl->state = PV_SOUTH_STATE_IDLE;
  pCtrl->cycleTimerMs = Inos_MsCount_Get();
}

void PvSouth_PollProcess(PvSouth_PollCtrl_t *pCtrl)
{
  if (pCtrl == NULL) return;

  /* 厂家切换后自动重置状态机,丢弃旧命令表,立即开始新厂家的抄读 */
  if (s_needPollReset)
  {
    s_needPollReset = 0;
    PvSouth_PollInit(pCtrl);
    Inos_Print("PvSouth: 状态机已重置(厂家切换)");
    return;
  }

  /* 设置指令抢占检查: 在IDLE或NEXT_CMD状态时注入设置命令 */
  if (pCtrl->setPending && pCtrl->state != PV_SOUTH_STATE_SET_SEND && pCtrl->state != PV_SOUTH_STATE_SET_WAIT_RX)
  {
    /* 保存当前抄读状态 */
    pCtrl->savedState = pCtrl->state;
    pCtrl->savedCmdIdx = pCtrl->cmdIdx;
    pCtrl->savedRetryCount = pCtrl->retryCount;
    pCtrl->setRetryCount = 0;

    /* 切换到设置发送状态 */
    pCtrl->state = PV_SOUTH_STATE_SET_SEND;

    Inos_Print("PvSouth: 设置指令抢占, 保存state=%d cmdIdx=%u", pCtrl->savedState, pCtrl->savedCmdIdx);
  }

  if (pCtrl->state < PV_SOUTH_STATE_HANDLER_NUM)
  {
    s_pollStateHandlers[pCtrl->state](pCtrl);
  }
  else
  {
    Inos_Print("PvSouth: 非法状态 %d, 重置", pCtrl->state);
    PvSouth_PollInit(pCtrl);
  }
}

/*============================================================================
 *  设置指令接口实现
 *============================================================================*/
Os_Ubool_t PvSouth_SubmitSetCmd(PvSouth_PollCtrl_t *pCtrl, uint8 funcCode, uint16 regAddr, const uint16 *pRegData, uint16 regCount)
{
  if (pCtrl == NULL || pRegData == NULL)
  {
    return INOS_FALSE;
  }

  if (regCount == 0 || regCount > 16)
  {
    Inos_Print("PvSouth: 寄存器个数无效 %u (有效范围1~16)", regCount);
    return INOS_FALSE;
  }

  if (pCtrl->setPending)
  {
    Inos_Print("PvSouth: 已有设置指令在处理中, 请等待完成");
    return INOS_FALSE;
  }

  pCtrl->setFuncCode = funcCode;
  pCtrl->setRegAddr = regAddr;
  pCtrl->setRegCount = regCount;

  /* 0x06功能码: 单个寄存器,存储到setRegData兼容旧逻辑 */
  if (funcCode == 0x06)
  {
    pCtrl->setRegData = pRegData[0];
  }
  /* 0x10功能码: 多个寄存器,存储到setRegDataBuf */
  else
  {
    memcpy(pCtrl->setRegDataBuf, pRegData, regCount * sizeof(uint16));
  }

  pCtrl->setPending = 1;

  /* 清空上次结果 */
  memset(&pCtrl->setResult, 0, sizeof(pCtrl->setResult));

  Inos_Print("PvSouth: 设置指令已提交 func=0x%02X reg=0x%04X count=%u", funcCode, regAddr, regCount);
  return INOS_TRUE;
}

const PvSouth_SetResult_t *PvSouth_GetSetResult(const PvSouth_PollCtrl_t *pCtrl)
{
  if (pCtrl == NULL)
  {
    return NULL;
  }
  return &pCtrl->setResult;
}

Os_Ubool_t PvSouth_IsCycleComplete(PvSouth_PollCtrl_t *pCtrl)
{
  if (pCtrl == NULL)
  {
    return INOS_FALSE;
  }

  if (pCtrl->cycleCompleteFlag)
  {
    pCtrl->cycleCompleteFlag = 0;
    return INOS_TRUE;
  }
  return INOS_FALSE;
}
