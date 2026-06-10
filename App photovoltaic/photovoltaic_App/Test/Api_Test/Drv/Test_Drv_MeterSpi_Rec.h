#ifndef TEST_DRV_METERSPI_REC_H
#define TEST_DRV_METERSPI_REC_H





#undef  EXT
#ifndef TEST_DRV_METERSPI_REC_C
#define EXT extern
#else
#define EXT
#endif




#define TEST_Drv_MeterSpi_Rec_TIME 100000                         //每次测试时长1000ms



EXT void Test_Api_Drv_MeterSpi_Rec(void);

EXT void Spi_Data_Func(void);
EXT void Spi_Data_Func1(void);











#endif    /*TEST_DRV_METERSPI_REC_H*/


