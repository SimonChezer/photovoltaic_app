#ifndef __INOS_COMP_API_H__
#define __INOS_COMP_API_H__




#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#undef EXT
#ifdef INOS_COMP_API_C
#define EXT
#else
#define EXT extern
#endif


EXT Os_Ubool_t Inos_Comp_Init(void);


///esam支持的IDX个数
#define ESAM_IDX_NUM  3

// 安全传输服务处理的最值宏定义
#define MAX_MAC_SIZE                 (10)  // 最大的MAC存储缓冲区长度
#define MAX_ADD_DATA_SIZE            (20)  // 最大的安全标识附加数据存储缓冲区长度
#define MAX_RN_SIZE                  (70)  // 最大的随机数长度

//----------------------------------------------------------------------------------
//------------------结构体定义----------------------------------------------------------
//----------------------------------------------------------------------------------
//----------------------安全传输服务相关--------------------------------------------------------------------
// 用于描述数据安全MAC的数据类型结构体
typedef struct {
    uint8 num;  // 实际MAC的字节数
    uint8 mac[MAX_MAC_SIZE];  // MAC存储缓冲区
} StruMac;

// 用于描述安全标识SID的数据类型的结构体
typedef struct {
    uint32 sid;  // 安全标识
    uint8 num;  // 安全标识实际附加数据的字节数
    uint8 addData[MAX_ADD_DATA_SIZE];  // 安全标识附加数据存储缓冲区
} StruSid;

// 用于描述安全标识+MAC的数据类型的结构体
typedef struct {
    StruSid sidData;  // 安全标识信息
    StruMac macData;  // MAC信息
} StruSidMac;

// 用于描述随机数RN的数据类型的结构体
typedef struct {
    uint8 num;  // 实际RN的字节数
    uint8 rn[MAX_RN_SIZE];  // rn存储缓冲区
} StruRn;

// 用于描述随机数+MAC的数据类型的结构体
typedef struct {
    StruRn rnData;  // 随机数信息
    StruMac macData;  // MAC信息
} StruRnMac;

// 用于描述数据验证信息的联合体，SID_MAC、RN、RN_MAC、SID
typedef union {
    StruSidMac sidMacInfo;  // 数据验证码信息
    StruRn rnInfo;  // 随机数
    StruRnMac rnMacInfo;  // 随机数+数据MAC
    StruSid sidInfo;  // 安全标识
} UnionSecurity;

// 用于描述数据验证信息的结构体
typedef struct {
    uint8 securityChoice : 4;  // 数据验证码信息选择，0-SID_MAC,1-RN,2-RN_MAC,3-SID
    uint8 cipherFlag : 1;  // 密文标志   0-CHOICE_CLEAR_TEXT（明文）, 1-CHOICE_CIPHER_TEXT（密文）
    uint8 transFlag : 1;  // 安全传输标志   0-INSECURITY_APDU（非安全传输APDU）, 1-SECURITY_APDU（安全传输APDU）
    uint8 accessLevel : 2;  // 当前APDU的安全模式 0-明文，1-明文+数据验证码、2-密文、3-密文+数据验证码
} StruSecurityTrans;

// 安全相关信息结构体
typedef struct {
    StruSecurityTrans securityTrans;  // 安全选择
    UnionSecurity security;  // 安全信息联合体
} StruSecurityInfo;

// 安全传输包与明文传输包的转换信息类型汇总定义
typedef struct {
    uint8 head;  // 头 固定0X55

    uint8 convertType;  // 0:安全传输请求APDU转明文请求APDU;  1:明文应答APDI转安全传输应答APDU;

    uint8 currClientAddr;  // 必须填写，当前客户机地址 ,用于区分主站（0xAZ）和终端(0x0Z)
    uint8 saType;  // 必须填写，服务器地址类型 0x00:单地址,0x01:通配地址,0x02:组地址,0x03:广播地址,0xFF:无效地址

    uint8 dar;  // 转换错误结果DAR（Data Access Result）,非0:错误，0:成功

    uint8 *pInDataStart;  // 复用，如果明文应答包传输包转安全传输应答包时,传入需要加密或加MAC的明文APDU的起始地址; 如果安全请求传输包转明文请求传输包时,传入需要解密或验证的安全APDU的起始地址。
    uint8 *pOutDataStart;  // 复用，如果是解密或验证操作,输出明文APDU的起始地址； 如果是加密或加MAC操作，输出安全APDU的起始地址。

    uint16 inApduLen;  // 复用，输入的APDU实际长度 ， 如果是解密操作传入安全APDU的长度；如果是加密操作，传入明文APDU的长度。
    uint16 outApduLen;  // 复用，输出APDU的实际长度 ， 如果是解密操作输出明文APDU的长度；如果是加密操作，输出安全APDU的长度。

    uint16 maxInDataBufferLen;  // 复用，对应pDecode_Start，如果是解密或验证操作,用于限制需要解密或验证的安全APDU的大小; 如果是加密或加MAC操作，用于限制需要加密或加MAC的明文APDU的大小。
    uint16 maxOutDataBufferLen;  // 复用,对应pData_Start, 用于限制转换后的明文APDU或安全传输APDU的大小。

    StruSecurityInfo securityInfo;  // 安全传输信息 ，convertType=0时初始化为全0,安全APDU请求数据解密或验证操作后返回安全相关信息；convertType=1时明文APDU响应数据进行加密或生成MAC时使用返回的数据原样传入。

    uint8 tail;  // 尾 固定0X55
} StruSecurityFrameInfo;


//#define ESAM_EN 0 //0不启用ESAM，非0启用ESAM

#define STORA_DEVICE_0 0 //E方

#define STORA_DEVICE_1 1//Flash


EXT uint32 Inos_Comp_Storage_GetSize(uint8 ucMemID);
                         
EXT int8 Inos_Comp_Storage_Read(uint8 ucMemID, uint32 ulAddr, void * const pvReadBuf, uint16 usReadBufLenBytes, uint16 usReadBytes);

EXT int8 Inos_Comp_Storage_Write(uint8 ucMemID, uint32 ulAddr, void * const pvWriteBuf, uint16 usWriteBytes);

EXT int8 Inos_Comp_Storage_Block_Erase(uint8 ucMemID, uint32 ulBlockNo);

EXT int8 Inos_Comp_Meter_GetAddr(uint8 *const pucGetBuf, uint16 usGetBufLenBytes);


EXT int16 Inos_Comp_Esam_Send_Rec(uint8 *pucSend, uint16 usSendLen,uint8 *pucRec, uint8 *pucRecStart,uint16 usRecMaxSize);

EXT int16 Inos_Comp_Security_Apdu_Convert(StruSecurityFrameInfo *pxSecurityFrameInfo);

EXT uint8  Inos_Comp_Security_Conn_Status_Get(void);

EXT uint16  Inos_Comp_Security_Conn_Size_Get(void);

EXT int16 Inos_Comp_Security_Esam_Send_Rec(uint8 *pucSendBuf, uint16 usSendBytes,uint8 *pucRecBuf, uint16 usRecBufLenBytes);

EXT void Inos_Comp_TaskWdt_Reset(void);

EXT int8 Inos_Comp_South_Security_Esam_ConnId_Get(void);

EXT int8 Inos_Comp_South_Security_Esam_ConnId_Give(uint8 ucConnId);

EXT int16 Inos_Comp_South_Security_Esam_Send_Rec(uint8 *pucSendBuf, uint16 usSendBytes,uint8 *pucRecBuf, uint16 usRecBufLenBytes);

#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif
