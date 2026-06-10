#ifndef TEST_LITTLE_H
#define TEST_LITTLE_H





#undef  EXT
#ifndef TEST_LITTLE_C
#define EXT extern
#else
#define EXT
#endif

#define TEST_lfs_test_TIME   50000                   //每次测试时长1000ms
extern S_Test_Flow_Info Test_lfs_test_Info;          //流程测试全局变量


EXT void Test_lfs_test_Init(void);

EXT void Test_lfs_test(void);

EXT void Test_lfs_test_Exit(void);

EXT void Test_lfs(void);

#endif    /*LITTLE_TEST_H*/