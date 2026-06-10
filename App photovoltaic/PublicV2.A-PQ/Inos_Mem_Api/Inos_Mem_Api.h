#ifndef __INOS_MEM_API_H__
#define __INOS_MEM_API_H__


#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#include "Inos_Types.h"
#include ".\Inos_App_Api\Inos_App_Define.h"


#undef EXT
#ifdef INOS_MEM_API_C
#define EXT
#else
#define EXT extern
#endif


#define INOS_MEM_NO_LOCK (int32)(INOS_HANDLE_ERR)

EXT int8 Inos_Mem_Init(void* pvPool, uint32 ulSize,Os_MutexSem_t xMutexSem);
EXT void* Inos_Mem_Alloc(uint32 ulSize);
EXT void* Inos_Mem_Realloc(void* pvOldMem, uint32 ulNewSize);
EXT void* Inos_Mem_Calloc(uint32 ulCount, uint32 ulSize);
EXT int8 Inos_Mem_Free(void* pvMem);
EXT void Inos_Mem_Usage_Get(uint32 *pulFree, uint32 *pulMaxUsage, uint32 *pulInitF, uint32 *pulUsedCount);


EXT void *KOS_Malloc(uint32 xWantedSize );
EXT uint32 KOS_Free(void *pv);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
