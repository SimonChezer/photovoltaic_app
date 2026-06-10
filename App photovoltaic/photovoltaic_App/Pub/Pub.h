#ifndef INOS_PUB_H
#define INOS_PUB_H

#include "Inos_App_Info_Cfg.h"

#undef EXT
#ifdef INOS_PUB_C
#define EXT
#else
#define EXT extern
#endif







// typedef unsigned long long int uint64;
// typedef unsigned int            uint32;
// typedef int                     int32;
// typedef unsigned short int      uint16;
// typedef short int               int16;
// typedef unsigned char           uint8;
// //typedef signed char             int8; //很多平台中char表示无符号数
// typedef char             int8; //很多平台中char表示无符号数
// typedef unsigned int            STK;
// typedef unsigned int            SP;
// typedef unsigned char           uint8;
// typedef unsigned int            ALIGN_TYPE;
// typedef float                   FP32S;




#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#define EQ == 

#ifndef CS_BYTES
#define CS_BYTES   2
#endif

#define CONST const   //定义Flash变量
//#define NO_INIT //定义非初始化变量
//定义类型
#define TO_STR(x) #x
                    
//typedef unsigned long int bool;

#define S_INTS 0x00//是否有符号INT类型
#define S_INTU 0x01//是否无符号INT类型
#define S_BCD  0x02//是否为BCD类型,这种情况下源数据->目标数据无需进行格式转换
#define S_BIN  0x03//二进制状态字之类的

//#define NO_INIT //__no_init

#define APP_TYPE_LEN sizeof(APP_T)

//定义结构体数据按字节对齐的开始和结束宏
//使用如下:
//
//DATA_PACKED_BEGIN//从这里开始定义的结构体都是字节对齐的 
//
//...定义需要字节对齐的结构体
//
//DATA_PACKED_END//从下面开始的结构体都恢复原有的对齐方式
//
#define INIT(X,Y) .X=Y//__VA_ARGS__

//#define INIT(X,Y) Y

#define DATA_PACKED_BEGIN
#define DATA_PACKED_END


#define NULL_1BYTES 0xFF
#define NULL_2BYTES 0xFFFF
#define NULL_4BYTES 0xFFFFFFFF

#define NULL_STORA_DI 0xFFFFFFFF
#define NULL_PROTO_DI 0xFFFFFFFF

//定义某结构体成员相对该结构体起始位置的偏移
#define S_OFF(X,Y) ((uint32)(&(((X *)0)->Y)))//获得一个结构体的偏移

//取得一个结构体数组变量的成员个数,X为结构体变量名称
#define S_NUM(X) (sizeof(X)/sizeof(X[0]))
#define S_SIZE(X) ((uint16)((uint8 *)&X[1] - (uint8 *)&X[0]))

//定义设置某个变量的宏方法
//#define SET_VAR(X,Y,X_START,X_LEN) do{ASSERT(&(X)>=X_START && &(X)<X_START+X_LEN);X=Y;}while(0)
#define SET_VAR(X,Y,X_START,X_LEN) do{ASSERT((uint8 *)&(X)>= (uint8 *)(X_START) && (uint8 *)&(X)< (uint8 *)(X_START)+X_LEN);X=Y;}while(0)

//定义除法x=y/z,宏内部判断Z!=0
#define DIV(x,y,z) do{ASSERT(z!=0);x=y/z;}while(0)

//head和tail定义为uint16型是为了确保Buf的首地址处于偶数地址上
#define DECLARE_BUF_TYPE(Type,Len,Name) typedef struct{\
            uint16 Head;\
            Type Buf[Len];\
            uint16 Tail;\
            }Name

#define DECLARE_VAR_TYPE(Type,Name) typedef struct{\
          uint8 Head;\
          Type Var;\
          uint8 Tail;\
          }Name

//定义带头尾的BUF
#define DECLARE_HT_BUF(Type,Len,Name) typedef struct{\
            uint32 Head;\
            Type Buf[Len];\
            uint32 Tail;\
            }S_##Name;\
            EXT S_##Name Name

//定义带头尾的变量
#define DECLARE_HT_VAR(Type,Name) typedef struct{\
          uint8 Head;\
          Type Var;\
          uint8 Tail;\
          }S_##Name;\
          EXT S_##Name Name

//定义带头尾和CS的变量
#define DECLARE_HT_CS_VAR(Type,Name) typedef struct{\
          uint8 Head;\
          Type Var;\
          uint8 CS[CS_BYTES];\
          uint8 Tail;\
          }S_##Name;\
          EXT S_##Name Name

//定义各种应用需要的函数
#if (APP_TYPE == INOS_APP_BOOT_TYPE || APP_TYPE == INOS_APP_BOOT_NO_UPDATE_TYPE || APP_TYPE == INOS_APP_DRV_TYPE)
EXT void Assert_Failed(const char File[], uint16 Line);
EXT void Assert(uint8 Condition,const char File[],uint16 Line);
#define ASSERT(x) Assert(x,__FILE__,__LINE__)//OS_ASSERT(x)//
#define ASSERT_FAILED() Assert_Failed(__FILE__,__LINE__)//OS_ASSERT_FAILED()//
#else
#define ASSERT INOS_ASSERT
#define ASSERT_FAILED INOS_ASSERT_FAILED          
#endif  
            
#ifdef TRACE_EN
#define TRACE() Trace((char *)__FILE__,__LINE__)
#else
#define TRACE()					
#endif
		
#define PRINT OS_Debug_Print

#define _SET_BIT(x,y) ((x)|=0x01L<<(y))
#define _CLR_BIT(x,y) ((x)&=~(0x01L<<(y)))
#define _GET_BIT(x,y) (((x)>>(y))&0x01)
            

//#define __PACKED //__packed
            
//校验相关函数
#define Check_Sum OS_Check_Sum
#define Set_Sum OS_Set_Sum

//全局变量请全部采用结构体的定义方式，并且该结构体带CS域名,举例:
//typedef struct
//{
//  uint8 a;
//  ...
//  uint8 CS[CS_BYTES];
//}S_test;
//在读取结构体变量前，使用结构体检验函数，检查该结构体是否合法
//修改完该结构体数据后，使用设置检验和函数设置CS域
//对结构体的校验相关函数
#define DATA_READY 0x5AA56734
#define SET_DATA_READY_FLAG(Var) do{(Var).Data_Ready_Flag=DATA_READY;}while(0)
#define RESET_DATA_READY_FLAG(Var) do{(Var).Data_Ready_Flag=0;}while(0)

#define Check_STRUCT_Sum OS_Check_STRUCT_Sum
#define Set_STRUCT_Sum OS_Set_STRUCT_Sum

#define CHK_CS(Var) OS_Check_STRUCT_Sum((void *)&(Var),sizeof(Var),(uint8 *)((Var).CS),sizeof((Var).CS))
#define SET_CS(Var) OS_Set_STRUCT_Sum((void *)&(Var),sizeof(Var),(uint8 *)((Var).CS),sizeof((Var).CS))
//设置某个结构体变量的时间域
//#define SET_STRUCT_TIME(Var,Time)  do{ASSERT(sizeof(Time) EQ sizeof(S_HEX_Time));\
          mem_cpy((void *)&((Var).Time),(void *)&(Time),sizeof(Time),(void *)&((Var).Time),sizeof((Var).Time));\
          SET_STRUCT_SUM(Var);}while(0)
            
#define CHECK_STRUCT_VAR(Var) ((CHK_BYTE==(Var).Head  && CHK_BYTE==(Var).Tail)?1:0)
#define INIT_STRUCT_VAR(Var)  do{(Var).Head=CHK_BYTE;(Var).Tail=CHK_BYTE;}while(0)

#define CLEAR_STRUCT_VAR(Var)  do{mem_set((void*)(&(Var)),0x00,sizeof(Var),(void*)(&(Var)),sizeof(Var));\
                                   INIT_STRUCT_VAR(Var);\
                                 }while(0)


#define CHK_CS_BYTES 0xAAAAAAAA//用于生成校验的特征字
#define CHK_BYTE                0x55
#define CHK_HT(Var) ((CHK_BYTE EQ (Var).Head  && CHK_BYTE EQ (Var).Tail)?1:0)
#define SET_HT(Var)  do{(Var).Head=CHK_BYTE;(Var).Tail=CHK_BYTE;}while(0)
                                   



//定义可位寻址的字节类型
typedef struct
{
    uint8 Bit0 : 1;
    uint8 Bit1 : 1;
    uint8 Bit2 : 1;
    uint8 Bit3 : 1;
    uint8 Bit4 : 1;
    uint8 Bit5 : 1;
    uint8 Bit6 : 1;
    uint8 Bit7 : 1;
}S_Bit8;

typedef struct
{
    uint8 Bit0 : 1;
    uint8 Bit1 : 1;
    uint8 Bit2 : 1;
    uint8 Bit3 : 1;
    uint8 Bit4 : 1;
    uint8 Bit5 : 1;
    uint8 Bit6 : 1;
    uint8 Bit7 : 1;
    
    uint8 Bit8 : 1;
    uint8 Bit9 : 1;
    uint8 Bit10 : 1;
    uint8 Bit11 : 1;
    uint8 Bit12 : 1;
    uint8 Bit13 : 1;
    uint8 Bit14 : 1;
    uint8 Bit15 : 1;   
}S_Bit16;

//定义字节与位变量的联合
typedef union
{
    S_Bit8 Bit;
    uint8 Byte;
}U_Byte_Bit;

typedef union
{
    S_Bit16 Bit;
    uint16 Word;
}U_Word_Bit;



#define MS_TIMER        (uint32)Inos_MsCount_Get()






#define MAX_SIZE(a,b,c) ((a)>(b)?(a):(b))>(c)?((a)>(b)?(a):(b)):(c)

//EXT volatile uint16 Pub_Buf0[200];//其他需要大buf的地方使用该buf


EXT uint8 Check_BCD_Data(void* pBCD, uint16 Len);

EXT uint8 GetBufSum_Pub(uint8 Src[], uint16 Src_Len);

EXT void Hex2Bcd(uint32 Data, uint8* pDst, uint16 Len, uint8* pDst_Start, uint16 DstLen);
EXT void S_Hex2Bcd(int32 Data, uint8* pDst, uint16 Len, uint8* pDst_Start, uint16 DstLen);
EXT uint32 Bcd2Hex(uint8 Src[], uint8 SrcLen);
EXT int32 S_Bcd2Hex(uint8 Src[], uint8 SrcLen);
EXT uint8 Bcd2Hex_Byte(uint8 Byte);
EXT uint8 Hex2Bcd_Byte(uint8 Byte);
EXT void Bcd_Dec(uint8 Type, uint8* pData0, uint8* pData1, uint8 Len, uint8* pDst, uint8* pDst_Start, uint16 DstLen);
EXT void Hex2Bcd_Buf(void* pSrc, uint16 SrcLen, void* pDst, void* pDst_Start, uint16 DstLen);
EXT void Bcd2Hex_Buf(void* pSrc, uint16 SrcLen, void* pDst, void* pDst_Start, uint16 DstLen);
EXT uint16 Hex1_To_Ascii2_Buf(uint8 *Src,uint16 SrcLen,uint8 *Dst,uint16 MaxDstLen);
EXT uint16 Revs_Hex1_To_Ascii2_Buf(uint8 *Src,uint16 SrcLen,uint8 *Dst,uint16 MaxDstLen);
EXT uint8 Get_Array_Bit(uint8 Src[], uint16 Bit);
EXT void Set_Array_Bit(uint8 Dst[], uint16 Dst_Len, uint16 Bit, uint8 Value);
EXT uint32 Sum_Bytes(uint8 Src[], uint16 SrcLen);
EXT uint8 mem_cpy(void *pDst, void *pSrc,uint32 SrcLen,void *pDst_Start,uint32 DstLen);
EXT uint8 mem_set(void *pDst, uint8 Value,uint32 SetLen,void *pDst_Start,uint32 DstLen);
EXT uint8 str_cpy(char *pDst, char *pSrc,void *pDst_Start, uint32 DstLen);
EXT uint8 CHeck_Same_Buf(uint8 *Src,uint8 *Dst,uint16 Len);
EXT uint8 Get_Buf_MulitByte_Sum(uint8 *Src,uint16 SrcLen,uint8 ByteGroup,uint8 *Dst,uint8 DstLen);
EXT uint8 Cal_Buf_Xor(uint8 *pBuf,uint16 Len);
EXT uint8 Cal_Buf_Xor_Neg(uint8 *pBuf,uint16 Len);
EXT uint64 Pow_10x(uint8 a);
EXT void *Bin_Search(const void *key, const void *base, uint16 num, uint16 size, int16 (*cmp)(const void *key, const void *elt), uint16 *pIndex);
EXT uint32 Sum_4Bytes(uint8 Src[], uint16 SrcLen);
EXT void Reverse_Data(uint8 *data, uint16 len);
EXT uint32 Pow_Int(uint32 Val, uint8 a);
EXT uint32 BCD2ASC(uint8 *bcd, uint8 *asc, uint32 len);
EXT void float_to_str(char *str,double num);
EXT uint8 DecToString(uint8 *Dst,uint32 BcdValue,uint8 MaxSize);
EXT uint8 Atoi_BufLen(uint8 *Src,uint16 SrcLen,uint8 *dst);
EXT void Pub_Timer_Proc(uint32 Ms);
EXT void Comp_Pub_Init(void);
EXT void Comp_Pub_Check(void);
EXT uint32 Get_MS_TIMER(void);
EXT uint32 Get_MS5_TIMER(void);
EXT uint32 Get_MS10_TIMER(void);
EXT uint32 Get_MS100_TIMER(void);
EXT uint32 Get_SEC_TIMER(void);
EXT uint16 StringsToBytes(uint8* pSrc, uint8* pDst, uint16 nSrcLength,uint16 MaxDstLen);
EXT uint8 Get_Compile_Time(const char Soft_Version_Date[], const char Soft_Version_Time[], char *pDst, uint16 Dst_Len);
EXT uint8 Get_App_Soft_Version(char *pDst, char *pDst_Start, uint16 Dst_Len);
EXT const char *Get_App_Hard_Version(void);
EXT uint8 Get_App_Version(char *pDst, char *pDst_Start, uint16 Dst_Len);
EXT uint8 CHeck_Same_Byte(uint8 *Src,uint8 Byte,uint16 Len);
EXT uint8 IsBufferAllZero(uint8 *buffer, uint32 length);

EXT uint8 Get_Bits_Nums(uint32 data,uint8 Bit);
EXT uint8 Judge_Bits_Logic(uint32 father,uint32 child);


EXT uint16 OS_Crc16_0(uint8 *pSrc, uint16 Len) ;
EXT uint16 OS_Crc16_1(uint8 *pSrc, uint16 Len);
EXT void OS_Set_STRUCT_Sum(void *pSrc,uint16 SrcLen,uint8 *pCS,uint8 CS_Bytes);
EXT uint8 OS_Check_STRUCT_Sum(void *pSrc,uint16 SrcLen,uint8 *pCS,uint8 CS_Bytes);


#endif


