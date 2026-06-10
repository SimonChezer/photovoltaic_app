#ifndef __INOS_API_H__
#define __INOS_API_H__

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include ".\Inos_App_Api\Inos_App_Define.h"
#include ".\Inos_Lib_Api\Inos_Lib_Api.h"
#include ".\Inos_Drv_Api\Inos_Drv_Api.h" 
#include ".\Inos_Comp_Api\Inos_Comp_Api.h"
#include ".\Inos_App_Api\Inos_App_Api.h"
#include ".\Inos_Kernel_Api\Inos_Kernel_Api.h"
#include ".\Inos_App_Info\Inos_App_Info.h"
#include ".\Inos_Para_Api\Inos_Para_Api.h"
#include ".\Inos_Mem_Api\Inos_Mem_Api.h"
#include ".\Inos_LApp_Api\Inos_LApp_Api.h"
#include ".\Inos_Dlt698_Api\Inos_Dlt698_Api.h"
#include ".\Inos_FileSystem\LittleFS\lfs.h"


typedef uint32 (*Inos_Syscall_t)(uint16 id,...);



#ifdef __cplusplus
}
#endif /* __cplusplus */



#endif


