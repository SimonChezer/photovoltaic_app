#ifndef TEST_COMP_STORAGE_H
#define TEST_COMP_STORAGE_H





#undef  EXT
#ifndef TEST_COMP_STORAGE_C
#define EXT extern
#else
#define EXT
#endif




#define TEST_Comp_Storage_TIME      60000          ///< 每次测试时长1000ms
#define TEST_COMP_STORAGE_BUF_SIZE  512             ///< 每次读写储存的大小



EXT void Test_Api_Comp_Storage(void);










#endif    /*TEST_COMP_STORAGE_H*/





















