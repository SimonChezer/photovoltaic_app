#ifndef INOS_PV_SOUTH_H
#define INOS_PV_SOUTH_H

#include "main.h"

/** @briefID */
#define PV_SOUTH_ID_INVALID   0       ///< ЧID
#define PV_SOUTH_ID_JINLANG   1       ///<
#define PV_SOUTH_ID_HUAWEI    2       ///< Ϊ
#define PV_SOUTH_ID_SUNGROW   3       ///<Դ
#define PV_SOUTH_ID_MAX       8       ///< ֳ֧(չ)

/** @brief ModbusջС */
#define PV_SOUTH_RX_BUF_SIZE  256

/** @brief ModbusĬ豸ַ */
#define PV_SOUTH_DEV_ADDR     0x01

/*============================================================================
 *  Modbus״̬ò (ɰ)
 *============================================================================*/
/** @brief ״̬ѯ(ms) */
#ifndef PV_SOUTH_POLL_INTERVAL_MS
#define PV_SOUTH_POLL_INTERVAL_MS       300u
#endif
/** @brief Ӧʱʱ(ms) */
#ifndef PV_SOUTH_RX_TIMEOUT_MS
#define PV_SOUTH_RX_TIMEOUT_MS          2000u
#endif
/** @brief(ms),ȴ豸 */
#ifndef PV_SOUTH_CMD_GAP_MS
#define PV_SOUTH_CMD_GAP_MS             200u
#endif
/** @briefڼ(ms),һֳȴһ */
#ifndef PV_SOUTH_CYCLE_INTERVAL_MS
#define PV_SOUTH_CYCLE_INTERVAL_MS      1000u
#endif
/** @briefԴ(״) */
#ifndef PV_SOUTH_MAX_RETRY
#define PV_SOUTH_MAX_RETRY              3u
#endif
/** @brief ָӦʱʱ(ms) */
#ifndef PV_SOUTH_SET_RX_TIMEOUT_MS
#define PV_SOUTH_SET_RX_TIMEOUT_MS      3000u
#endif
/** @brief ָԴ(״) */
#ifndef PV_SOUTH_SET_MAX_RETRY
#define PV_SOUTH_SET_MAX_RETRY          3u
#endif

#define POW10_1  10LL
#define POW10_2  100LL
#define POW10_3  1000LL
#define POW10_4  10000LL
#define POW10_5  100000LL

//зŰ汾 int16 / int32
#define SCALE_I16(val, exp)  ((int16)(((int64)(val)) * POW10_##exp))
#define SCALE_I32(val, exp)  ((int32)(((int64)(val)) * POW10_##exp))

// ޷Ű汾 uint16 / uint32
#define SCALE_U16(val, exp)  ((uint16)(((uint32)(val)) * POW10_##exp))
#define SCALE_U32(val, exp)  ((uint32)(((uint64)(val)) * POW10_##exp))

/*============================================================================
 *  ݽṹ (Ž)
 *  ݹModbusĴ,ڰֶ
 * Դ:1бݿ
 *============================================================================*/
typedef struct {
  /* - ѹ (λ:0.1V,ԭʼֵ) */
  uint16 uPhaseA;                     ///<1Aѹ
  uint16 uPhaseB;                     ///<1Bѹ
  uint16 uPhaseC;                     ///<1Cѹ

  /* - (λ:0.01A Э) */
  uint32 iPhaseA;                     ///<1A
  uint32 iPhaseB;                     ///<1B
  uint32 iPhaseC;                     ///<1C

  /*й */
  int32 totalActivePower;             ///< ��������1��˲ʱ���й�����
  int32 activePowerA;                 ///< ��������1��˲ʱA�й�����
  int32 activePowerB;                 ///< ��������1��˲ʱB�й�����
  int32 activePowerC;                 ///< ��������1��˲ʱC�й�����

  /* �޹����� */
  int32 totalReactivePower;           ///< ��������1��˲ʱ���޹�����
  int32 reactivePowerA;               ///< ��������1��˲ʱA�޹�����
  int32 reactivePowerB;               ///< ��������1��˲ʱB�޹�����
  int32 reactivePowerC;               ///< ��������1��˲ʱC�޹�����

  /* �������� */
  int16 totalPowerFactor;             ///< ��������1���ܹ�������
  int16 powerFactorA;                 ///< ��������1��A��������
  int16 powerFactorB;                 ///< ��������1��B��������
  int16 powerFactorC;                 ///< ��������1��C��������

  /* ������ */
  uint16 todayEnergy;                  ///< ��������1���շ�����
  uint32 totalEnergy;                  ///< ��������1���ܷ�����
  
  /* �����ֶ�,���ڰ�����չ */
  uint16 reserved[8];                 ///< Ԥ����չ
} PvInverterData_t;

/*============================================================================
 *  Modbus����������ṹ
 *  ÿ����¼����һ���Ĵ����Ķ�ȡ�����ͽ�����Ĵ洢λ��
 *============================================================================*/
/** @brief Modbus���ݽ������� */
typedef enum {
  PV_PARSE_TYPE_UINT16 = 0,           ///< ֱ��uint16
  PV_PARSE_TYPE_BCD16,                ///< 16λBCD��תuint16
  PV_PARSE_TYPE_UINT32_H,             ///< uint32��λ(�����һ��)
  PV_PARSE_TYPE_UINT32_L,             ///< uint32��λ
  PV_PARSE_TYPE_UINT16_N,             ///< ����N��uint16(��byteCount�Զ����)
  PV_PARSE_TYPE_S16,                  ///< �з���16λ(���ֽ���ǰ)
  PV_PARSE_TYPE_S32,                  ///< �з���32λ(������ǰ,�����ں�,ÿ���ڸ��ֽ���ǰ)
  PV_PARSE_TYPE_U32,                  ///< �޷���32λ(������ǰ,�����ں�,ÿ���ڸ��ֽ���ǰ)
} PvParseType_e;

/** @brief Modbus�����������Ŀ */
typedef struct {
  uint16 regAddr;                     ///< �Ĵ�����ʼ��ַ
  uint16 regCount;                    ///< �Ĵ�������
  PvParseType_e parseType;            ///< ��������
  uint16 dataOffset;                  ///< �洢ƫ��(�ֽ�ƫ��, offsetof)
} PvModbusCmdEntry_t;

/*============================================================================
 *  ����ָ�����ṹ��
 *  ���ڴ洢����ָ��(��0x06/0x10)���ͺ��Ӧ����
 *============================================================================*/
/** @brief ����ָ���� */
typedef struct {
  uint8  devAddr;                     ///< �豸��ַ
  uint8  funcCode;                    ///< ������(0x06/0x10��)
  uint16 regAddr;                     ///< �Ĵ�����ַ
  uint16 regData;                     ///< д�������ֵ(������0x06ʱ��Ч)
  uint8  response[8];                 ///< ԭʼӦ��֡(���8�ֽ�)
  uint16 responseLen;                 ///< Ӧ��֡ʵ�ʳ���
  Os_Ubool_t success;                 ///< �Ƿ����óɹ�
  uint8  retryUsed;                   ///< ʵ��ʹ�õ����Դ���
} PvSouth_SetResult_t;

/*============================================================================
 *  ���������ӿڽṹ��
 *============================================================================*/
/** @brief ���������ӿڽṹ��
 *  ���г���ͨ��ʵ�ִ˽ṹ��ע���Լ��ĺ�������
 */
typedef struct {
    uint16 id;                          ///< ����ID
    const char *name;                   ///< ��������
    void (*Init)(void);                 ///< ��ʼ��
    void (*ReadData)(uint8 *pData, uint16 len);  ///< ���ݳ���(Modbus RTU��֡������)
    /** @brief ����485���յ�Modbus RTUӦ��֡,����������������ݽṹ
     *  @param[in]  pRxBuf    - ���յ���ԭʼ����
     *  @param[in]  rxLen     - �������ݳ���
     *  @param[out] pData     - ���������������ݽṹ
     *  @param[in]  pCmdEntry - ��ǰ�������Ŀ(���ڰ�dataOffset�洢)
     *  @return Os_Ubool_t - INOS_TRUE:�����ɹ�, INOS_FALSE:ʧ��
     */
    Os_Ubool_t (*ParseResponse)(uint8 *pRxBuf, uint16 rxLen, PvInverterData_t *pData, const PvModbusCmdEntry_t *pCmdEntry);
    /** @brief ��ȡ���������
     *  @param[out] pCmdNum - ����������Ŀ����
     *  @return const PvModbusCmdEntry_t* - �����ָ��
     */
    const PvModbusCmdEntry_t *(*GetCmdTable)(uint16 *pCmdNum);
    /** @brief ��װ����ָ��Modbus RTU֡(��CRC)
     *  ��ͬ���ҵ�����֡��ʽ���ܲ�ͬ,�ɸ���������ʵ��
     *  @param[in]  funcCode - ������(0x06/0x10��)
     *  @param[in]  regAddr  - �Ĵ�����ַ
     *  @param[in]  regData  - д������(������0x06ʱΪ�Ĵ���ֵ)
     *  @param[out] pTxBuf   - ���������(��CRC������֡)
     *  @param[in]  bufSize  - ��������С
     *  @return uint16 - ����֡����(��CRC), 0��ʾʧ��/��֧��
     */
    uint16 (*BuildSetFrame)(uint8 funcCode, uint16 regAddr, uint16 regData, uint8 *pTxBuf, uint16 bufSize);
} PvSouth_Driver_t;

/*============================================================================
 *  ȫ����������ݷ���
 *============================================================================*/
/** @brief ��ȡ��ǰ���������ָ��(ֻ��)
 *  @return const PvInverterData_t* - ����ָ��
 */
const PvInverterData_t *PvSouth_GetInverterData(void);

/** @brief ��ȡ��ǰ���������ָ��(�ɶ�д,���ڽ���д��)
 *  @return PvInverterData_t* - ����ָ��
 */
PvInverterData_t *PvSouth_GetInverterDataRW(void);

/*============================================================================
 *  API��������
 *============================================================================*/
/** @brief ע�᳧������
 *  @param[in] driver - ָ��̬�����ṹ���ָ��(����ΪNULL)
 */
void PvSouth_RegisterDriver(PvSouth_Driver_t *driver);

/** @brief ���õ�ǰ����ID���Զ����³�ʼ��
 *  @param[in] id - ����ID
 *  @return Os_Ubool_t - INOS_TRUE:�л��ɹ�, INOS_FALSE:ID��Ч��δע��
 */
Os_Ubool_t PvSouth_SetId(uint16 id);

/** @brief ��ȡ��ǰ����ID
 *  @return uint16 - ��ǰ����ID
 */
uint16 PvSouth_GetId(void);

/** @brief ��ȡ��ǰ��������
 *  @return const char* - ���������ַ���, δѡ��ʱ����"NONE"
 */
const char *PvSouth_GetName(void);

/** @brief PvSouthģ���ʼ��(ʹ�õ�ǰ�����õ�ID)
 */
void PvSouth_Init(void);

/** @brief ͳһ���ݳ����ӿ�(�Զ����õ�ǰ���ҵ�ReadData)
 *  @param[in] pData - ����CRC������֡
 *  @param[in] len   - ����֡����(����CRC)
 */
void PvSouth_ReadData(uint8 *pData, uint16 len);

/** @brief ͳһӦ��֡�����ӿ�
 *  @param[in]  pRxBuf    - ���յ���ԭʼ����
 *  @param[in]  rxLen     - �������ݳ���
 *  @param[in]  pCmdEntry - ��ǰ�������Ŀ(���ڰ�dataOffset�洢)
 *  @return Os_Ubool_t - INOS_TRUE:�����ɹ�, INOS_FALSE:ʧ��
 */
Os_Ubool_t PvSouth_ParseResponse(uint8 *pRxBuf, uint16 rxLen, const PvModbusCmdEntry_t *pCmdEntry);

/** @brief ͳһ485���սӿ�(�ȴ�Ӧ��֡)
 *  @param[out] pRxBuf  - ���ջ�����
 *  @param[in]  bufSize - ��������С
 *  @param[in]  timeoutMs - ��ʱʱ��(ms)
 *  @return int16 - >=0:���յ������ݳ���, -1:��ʱ, -2:���մ���
 */
int16 PvSouth_WaitResponse(uint8 *pRxBuf, uint16 bufSize, uint32 timeoutMs);

/** @brief ��ȡ��ǰ���������
 *  @param[out] pCmdNum - ����������Ŀ����
 *  @return const PvModbusCmdEntry_t* - �����ָ��,���򷵻�NULL
 */
const PvModbusCmdEntry_t *PvSouth_GetCmdTable(uint16 *pCmdNum);

/** @brief ͳһ����֡��װ�ӿ�(�Զ����õ�ǰ���ҵ�BuildSetFrame)
 *  @param[in]  funcCode - ������(0x06/0x10��)
 *  @param[in]  regAddr  - �Ĵ�����ַ
 *  @param[in]  regData  - д������
 *  @param[out] pTxBuf   - ���������(��CRC������֡)
 *  @param[in]  bufSize  - ��������С
 *  @return uint16 - ����֡����(��CRC), 0��ʾʧ��/��֧��
 */
uint16 PvSouth_BuildSetFrame(uint8 funcCode, uint16 regAddr, uint16 regData, uint8 *pTxBuf, uint16 bufSize);

/** @brief CRC-16 Modbus ���У��
 *  @param[in] pData - ���ݻ�����
 *  @param[in] len   - ���ݳ���
 *  @return uint16 - CRC-16У��ֵ(С������ֽ���ǰ)
 */
uint16 PvSouth_Crc16Modbus(const uint8 *pData, uint16 len);

/*============================================================================
 *  Modbus״̬���ӿ�
 *============================================================================*/
/** @brief Modbus״̬��״̬ö�� */
typedef enum {
  PV_SOUTH_STATE_IDLE = 0,      /**< ����,�ȴ���һ�ֳ������� */
  PV_SOUTH_STATE_SEND,          /**< ���͵�ǰ���� */
  PV_SOUTH_STATE_WAIT_RX,       /**< �ȴ�Ӧ��(��������ѯ) */
  PV_SOUTH_STATE_PARSE,         /**< ����Ӧ��֡ */
  PV_SOUTH_STATE_NEXT_CMD,      /**< �л�����һ������ */
  PV_SOUTH_STATE_SET_SEND,      /**< ����ָ��: ��֡������ */
  PV_SOUTH_STATE_SET_WAIT_RX,   /**< ����ָ��: �ȴ�Ӧ�� */
} PvSouth_PollState_e;

/** @brief Modbus״̬�����ƿ� */
typedef struct {
  /* --- ���������ֶ� --- */
  PvSouth_PollState_e state;            /**< ��ǰ״̬ */
  uint16 cmdIdx;                        /**< ��ǰ�������� */
  uint16 cmdNum;                        /**< �������� */
  uint8  retryCount;                    /**< ��ǰ���������Դ��� */
  uint64 stateTimerMs;                  /**< ״̬��ʱ��(��ʱ�ж�) */
  uint64 cycleTimerMs;                  /**< �������ڼ�ʱ�� */
  uint8  txBuf[64];                     /**< ���ͻ����� */
  uint8  rxBuf[PV_SOUTH_RX_BUF_SIZE];  /**< ���ջ����� */
  int16  rxLen;                         /**< �������ݳ��� */
  uint16 txFrameLen;                    /**< ���һ�η��͵�����֡����(��CRC,����RS485�������) */
  const PvModbusCmdEntry_t *pCmdTable;  /**< �����ָ�� */
  uint8  cycleCompleteFlag;             /**< һ�ֳ�����ɱ�־: 0=��, 1=�����(��PvSouth_IsCycleComplete��鲢���) */

  /* --- ����ָ���ֶ� --- */
  uint8  setPending;                    /**< ����ָ���������־: 0=��, 1=�д����� */
  uint8  setFuncCode;                   /**< ���ù�����(0x06/0x10) */
  uint16 setRegAddr;                    /**< ���üĴ�����ַ */
  uint16 setRegData;                    /**< ����д������(������0x06ʱʹ��) */
  uint16 setFrameLen;                   /**< ����֡����(��BuildSetFrame���) */
  uint8  setRetryCount;                 /**< ����ָ�����Լ��� */
  PvSouth_PollState_e savedState;       /**< ��������ǰ�����״̬ */
  uint16 savedCmdIdx;                   /**< ��������ǰ������������� */
  uint8  savedRetryCount;               /**< ��������ǰ��������Դ��� */
  PvSouth_SetResult_t setResult;        /**< ����ָ���� */
} PvSouth_PollCtrl_t;

/** @brief ��ʼ��Modbus״̬��
 *  @param[out] pCtrl - ״̬�����ƿ�(�ɵ����߷���)
 */
void PvSouth_PollInit(PvSouth_PollCtrl_t *pCtrl);

/** @brief Modbus״̬�����ε���(�������Ե���,���=PV_SOUTH_POLL_INTERVAL_MS)
 *  @param[in,out] pCtrl - ״̬�����ƿ�
 */
void PvSouth_PollProcess(PvSouth_PollCtrl_t *pCtrl);

/*============================================================================
 *  ����ָ��ӿ�
 *============================================================================*/
/** @brief �ύһ������ָ��(��������ʱ�̵���,״̬�����ں��ʵ�ʱ��ִ��)
 *  ������0x06: ���豸д�뵥���Ĵ���
 *  @param[in,out] pCtrl     - ״̬�����ƿ�
 *  @param[in]     funcCode  - Modbus������(0x06=д���Ĵ���, 0x10=д��Ĵ���)
 *  @param[in]     regAddr   - Ŀ��Ĵ�����ַ(��0x0BEA)
 *  @param[in]     regData   - д������(������0x06ʱΪ�����Ĵ���ֵ,���������)
 *  @return Os_Ubool_t - INOS_TRUE:���ύ, INOS_FALSE:��������ָ���ڴ�����
 */
Os_Ubool_t PvSouth_SubmitSetCmd(PvSouth_PollCtrl_t *pCtrl, uint8 funcCode, uint16 regAddr, uint16 regData);

/** @brief ��ȡ���һ������ָ��Ľ��
 *  @param[in]  pCtrl - ״̬�����ƿ�
 *  @return const PvSouth_SetResult_t* - ���ָ��
 */
const PvSouth_SetResult_t *PvSouth_GetSetResult(const PvSouth_PollCtrl_t *pCtrl);

/** @brief ������״̬�ָ���֮ǰ�ĳ���״̬
 *  @param[in,out] pCtrl - ״̬�����ƿ�
 */
void PvSouth_RestoreFromSet(PvSouth_PollCtrl_t *pCtrl);

/** @brief ���һ�ֳ����Ƿ�����(�����Զ������־)
 *  @param[in] pCtrl - ״̬�����ƿ�
 *  @return Os_Ubool_t - INOS_TRUE=һ�ָ����, INOS_FALSE=δ���
 */
Os_Ubool_t PvSouth_IsCycleComplete(PvSouth_PollCtrl_t *pCtrl);
#endif
