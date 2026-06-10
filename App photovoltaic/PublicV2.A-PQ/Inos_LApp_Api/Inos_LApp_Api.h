#ifndef __INOS_LAPP_API_H__
#define __INOS_LAPP_API_H__


#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */


#undef EXT
#ifdef INOS_LAPP_API_C
#define EXT
#else
#define EXT extern
#endif

EXT void *Inos_LApp_Cur_pGVar_Get(void);
#define G (*(S_Global_Var*)(Inos_LApp_Cur_pGVar_Get()))




/*   
#define APPSTATE_STOP           0xDECA
#define APPSTATE_RUN            0x0000

#define INVALID_APPTYPE         0xFFFF
#define INVALID_APPINDEX        0xFFFF

*/


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif //__INOS_LAPP_API_H__