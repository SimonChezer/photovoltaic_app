/*
 * 
 *
 * @brief      Lib Api Functions declare
 * @author     Puck
 * @date       2024-01-18
 * @version    v001
 * @copyright  Inos Group
 * 
 * 
 *
 */


#ifndef __INOS_LIB_API_H__
#define __INOS_LIB_API_H__




#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#undef EXT
#ifdef  INOS_LIB_DEBUG_C
#define EXT
#else
#define EXT extern
#endif



//定义打印调试信息的格式
#define PRINT_FORMAT_PURE       0 ///< 纯净打印模式:不含任何格式
#define PRINT_FORMAT_NORMAL     1 ///< 普通模式,所有App打印输出
#define PRINT_FORMAT_SHELL      2 ///< shell打印模式:只有通信 App才能



#define INOS_ASSERT(x)          Inos_Assert(x,__FILE__,__LINE__)
#define INOS_ASSERT_FAILED()    INOS_ASSERT(0)


#define  Inos_Print(...)  _Inos_Print(PRINT_FORMAT_NORMAL,__VA_ARGS__)        ///< 用户级打印模式:含App名称,系统毫秒,自动换行
EXT void Inos_Print_Hex(void *pucData, uint16 usDataBytes, uint8 ucNumOfCrlf);
EXT void Inos_Print_Hex_Uint16(void *pucData, uint16 usDataBytes, uint8 ucNumOfCrlf);
EXT void Inos_Print_Hex_Uint32(void *pucData, uint16 usDataBytes, uint8 ucNumOfCrlf);
EXT void Inos_Print_Dec(void *pucData, uint16 usDataBytes, uint8 ucNumOfCrlf);
EXT void Inos_Assert(uint8 Condition,const char File[],uint16 Line);
EXT void _Inos_Print(uint8 ucPrintType, const char * pcFormat, ...);





#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif


