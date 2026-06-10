#define TEST_MISC_C

#include "main.h"

#include "Test_Misc.h"






/** ²âÊÔ³ý0²Ù×÷
  * 
  *
  * @param[in] 
  * @param[in] 
  * 
  * @param[out] 
  * @param[out] 
  * 
  * @retval bool
  */
void Inos_Fault_Test_Div0(void) 
{
    int x, y, z;

    x = 10;
    y = 0;
    z = x / y;
    Inos_Print("_Inos_Fault_Test_Div0:z = %d\n", z);
}







#undef TEST_MISC_C
