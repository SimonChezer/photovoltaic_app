/** 
  * @brief  lfs测试
  * @author  
  * @date   2024-01-18 
  * @version  001 
  * @copyright 
  */

#include "Inos_Api.h"
#include "Pub_Test.h"

#include "lfs_port.h"

S_Test_Flow_Info Test_lfs_test_Info;          //流程测试全局变量

// variables used by the filesystem
lfs_t lfs;
lfs_file_t file;

//lfs_t lfs1;
//lfs_file_t file1;
// configuration of the filesystem is provided by this struct
struct lfs_config cfg;
struct lfs_file_config fcfg;


//定义测试全局变量：S_Test_Flow_Info Test_yyy_Info;
//S_Test_Flow_Info Test_fls_test_Info()
//{
//  
//}

void Test_lfs_test_Init()
{
  lfs_flash_init(&cfg);
  
  //挂载文件系统
  int err = lfs_mount(&lfs, &cfg);
  // 如果不能挂载文件系统，请重新格式化
  // 这应该只在第一次启动时发生
  if (err) 
  {
    lfs_format(&lfs, &cfg);
    err = lfs_mount(&lfs, &cfg);
  } 
}


/** 
  * @brief 测试创建、读写
  */
void Test_lfs_test()
{
  int32 flag = -1;

  // 在根目录下创建了一个名为abc的目录
  lfs_dir_t dir;
  lfs_mkdir(&lfs, "abc");
  lfs_dir_open(&lfs, &dir, "abc");

  //在abc目录下，打开文件test，不存在则创建文件，可读可写
  flag = lfs_file_opencfg(&lfs, &file, "test", LFS_O_RDWR | LFS_O_CREAT,&fcfg);
  if(flag<0){
    TEST_ASSERT(flag>=0);
    Inos_Print("文件打开错误!");
  }
  // LFS_SEEK_SET 用绝对位置设置文件的读写指针（用相对用文件开头的位置设置读写指针）
  // LFS_SEEK_CUR 用相对于当前的位置位置设置读写指针
  // LFS_SEEK_END 用相对用文件末尾的位置设置读写指针
  lfs_file_seek(&lfs, &file, 0, LFS_SEEK_SET); // 文件指针返回到文件开头
  lfs_file_write(&lfs, &file, "1234", 4);  
  lfs_file_sync(&lfs, &file);// 这时会见内存中的缓存数据写入到Flash中，这时文件内容为"abc4"
  lfs_file_close(&lfs, &file);
    
  uint8 c[10] = {0};
  flag = lfs_file_opencfg(&lfs, &file, "test", LFS_O_RDONLY,&fcfg);     if(flag<0)
  if(flag<0){
    TEST_ASSERT(flag>=0);
    Inos_Print("文件打开错误!");
  }  
  lfs_file_read(&lfs, &file, c, 5);
  Inos_Print("*****读取文件内容为：%s ******",(char*)c);
  TEST_ASSERT( (strcmp("1234", (char*)c)==0) );
//    if (strcmp("1234", c))
//      INOS_ASSERT_FAILED();
    
    lfs_file_close(&lfs, &file);
    lfs_remove(&lfs, "test");//删除文件
    lfs_dir_close(&lfs,&dir);
}



void Test_lfs_test_Exit()
{
  lfs_unmount(&lfs);//资源释放
}

/** 
  * @brief 测试目录创建销毁
  */
void Test_lfs_Dir(void)
{
    // 在根目录下创建了一个名为abc的目录
    //struct lfs_info info;
    lfs_dir_t dir;
    
    lfs_mkdir(&lfs, "abc");
    
    lfs_dir_open(&lfs, &dir, "abc");
    
    lfs_dir_close(&lfs, &dir);
    
    lfs_remove(&lfs, "abc");
}


//被TEST_CASE(lfs)调用
void Test_lfs()
{
  Test_lfs_test_Init();
  Test_lfs_test();
  Test_lfs_test_Exit();
}

