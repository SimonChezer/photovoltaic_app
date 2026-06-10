#define LFS_PORT_C


#include "Inos_Api.h"

#include "lfs_port.h"


#ifdef LFS_NO_MALLOC
uint32 read_buffer[16], prog_buffer[16], lookahead_buffer[16];
#endif



int16 lfs_flash_init(struct lfs_config *cfg)
{
  uint32 StorageSize = 0;
  StorageSize = Inos_Comp_Storage_GetSize(STORA_DEVICE_1);
  if(StorageSize > 0)
  {
    cfg->read  =  lfs_read;
    cfg->prog  =  lfs_prog;
    cfg->erase =  lfs_erase;
    cfg->sync  =  lfs_sync;

    // 最小读取字节数，所有的读取操作字节数必须是它的整数倍
    cfg->read_size = 16;
    // 最小写入字节数，所有的写入操作字节数必须是它的整数倍
    cfg->prog_size = 16;
    // 擦除块操作的字节数，该选项不影响 RAM 消耗，可以比物理擦除尺寸大
    // 但是每个文件至少占用一个块，必须是读取和写入操作字节数的整数倍
    cfg->block_size = STORA_BLOCK_SIZE;
    // 设备上可擦除块的数量，即容量
    cfg->block_count = STORA_BLOCK_NUM;
    // littlefs 系统删除元数据日志并将元数据移动到另一个块之前的擦除周期数。
    // 建议取值范围为 100 ~ 1000，较大数值有较好的性能但是会导致磨损分布不一致
    // 取值 -1 的话，即为禁用块级磨损均衡
    cfg->block_cycles = 500;
    // 块缓存大小，每个缓存都会在 RAM 中缓冲一部分块数据，
    // littlefs 系统需要一个读取缓存、一个写入缓存，每个文件还需要一个额外的缓存。
    // 更大的缓存可以通过存储更多的数据并降低磁盘访问数量等手段来提高性能
    cfg->cache_size = 16;
    // 先行缓冲大小，更大的先行缓冲可以提高分配操作中可被发现的块数量
    // 即分配块时每次步进多少个块，16就表示每次分配16个块
    // 先行缓冲以紧凑的bit位形式来存储，故 RAM 中的一个字节可以对应8个块
    // 该值必须是8的整数倍
    cfg->lookahead_size = 16;
#ifdef LFS_NO_MALLOC
    cfg->read_buffer = &read_buffer;
    cfg->prog_buffer = &prog_buffer;
    cfg->prog_buffer = &lookahead_buffer;
#endif
    
    return LFS_ERR_OK;
  }
  else
    return LFS_ERR_IO;
}

int errno_2lfs(int8 errno)
{
  if(1 == errno)
    return 0;
  return (errno - 1);
}

/*
 * @brief 从指定块内的某区域读数据
 * @param [in] lfs_config格式参数
 * @param [in] block 逻辑块索引号，从0开始
 * @param [in] off 块内偏移，该值需能被read_size整除
 * @param [out] 读出数据的输出缓冲区
 * @param [in] size 要读取的字节数，该值需能被read_size整除，lfs在读取时会确保不会跨块；
 * @retval 0 成功, < 0 错误码
 */
int lfs_read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size)
{
  if(((off % c->read_size) != 0) || ((size % c->read_size) != 0))
    INOS_ASSERT_FAILED();
  int errno = (int)Inos_Comp_Storage_Read(STORA_DEVICE_1, (block * (c->block_size)+ off), buffer, size, size);
  return errno_2lfs(errno);
}

/*
 * @brief 将数据写入指定块内的某区域。该区域必须已经先被擦除过，可以返回 LFS_ERR_CORRUPT 表示该块已损坏
 * @param [in] lfs_config格式参数
 * @param [in] block 逻辑块索引号，从0开始
 * @param [in] off 块内偏移，该值需能被prog_size整除
 * @param [in] 写入数据的缓冲区
 * @param [in] size 要写入的字节数，该值需能被prog_size整除，lfs在读取时会确保不会跨块；
 * @retval 0 成功, < 0 错误码
 */
int lfs_prog(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, const void *buffer, lfs_size_t size)
{
  if(((off % c->prog_size) != 0) || ((size % c->read_size) != 0))
    INOS_ASSERT_FAILED();
  int errno = (int)Inos_Comp_Storage_Write(STORA_DEVICE_1, (block * (c->block_size)+ off), (void*)buffer, size);
  return errno_2lfs(errno);
}
/*
 * @brief 擦除指定块。块在写入之前必须先被擦除过，被擦除块的状态是未定义
 * @param [in] lfs_config格式参数
 * @param [in] block 要擦除的逻辑块索引号，从0开始
 * @retval 0 成功, < 0 错误码
 */
int lfs_erase(const struct lfs_config *c, lfs_block_t block)
{
  if(c->block_count < block)
    INOS_ASSERT_FAILED();
  int errno = Inos_Comp_Storage_Block_Erase(STORA_DEVICE_1, block);
  return errno_2lfs(errno);
}
/*
 * @brief 对底层块设备做同步操作。若底层块设备没有同步这项操作可以直接返回
 * @param [in] lfs_config格式参数;
 * @retval 0 成功, < 0 错误码
 */
int lfs_sync(const struct lfs_config *c)
{
  return LFS_ERR_OK;
}



#if 0
int16 Inos_Comp_lfs_format(lfs_t *lfs, const struct lfs_config *cfg)
{
  return lfs_format(lfs, cfg);
}

int16 Inos_Comp_lfs_mount(lfs_t *lfs, const struct lfs_config *config)
{
  return lfs_mount(lfs, config);
}

int16 Inos_Comp_lfs_unmount(lfs_t *lfs)
{
  return lfs_unmount(lfs);
}

int16 Inos_Comp_lfs_remove(lfs_t *lfs, const char *path)
{
  return lfs_remove(lfs, path);
}

int16 Inos_Comp_lfs_rename(lfs_t *lfs, const char *oldpath, const char *newpath)
{
  return lfs_rename(lfs, oldpath, newpath);
}

int16 Inos_Comp_lfs_stat(lfs_t *lfs, const char *path, struct lfs_info *info)
{
  return lfs_stat(lfs, path, info);
}

lfs_ssize_t Inos_Comp_lfs_getattr(lfs_t *lfs, const char *path,
        uint8 type, void *buffer, lfs_size_t size)
{
  return lfs_getattr(lfs, path, type, buffer, size);
}

int16 Inos_Comp_lfs_setattr(lfs_t *lfs, const char *path,
        uint8 type, const void *buffer, lfs_size_t size)
{
  return lfs_setattr(lfs, path, type, buffer, size);
}

int16 Inos_Comp_lfs_removeattr(lfs_t *lfs, const char *path, uint8 type)
{
  return lfs_removeattr(lfs, path, type);
}

//-----------文件相关操作----------
int16 Inos_Comp_lfs_file_open(lfs_t *lfs, lfs_file_t *file, const char *path, int16 flags)
{
  return lfs_file_open(lfs, file, path, flags);
}

int16 Inos_Comp_lfs_file_opencfg(lfs_t *lfs, lfs_file_t *file,
        const char *path, int16 flags,
        const struct lfs_file_config *config)
{
  return lfs_file_opencfg(lfs, file, path, flags, config);
}

int16 Inos_Comp_lfs_file_close(lfs_t *lfs, lfs_file_t *file)
{
  return lfs_file_close(lfs, file);
}

int16 Inos_Comp_lfs_file_sync(lfs_t *lfs, lfs_file_t *file)
{
  return lfs_file_sync(lfs, file);
}

lfs_ssize_t Inos_Comp_lfs_file_read(lfs_t *lfs, lfs_file_t *file, void *buffer, lfs_size_t size)
{
  return lfs_file_read(lfs, file, buffer, size);
}


lfs_ssize_t Inos_Comp_lfs_file_write(lfs_t *lfs, lfs_file_t *file, const void *buffer, lfs_size_t size)
{
  return lfs_file_write(lfs, file, buffer, size);
}

lfs_soff_t Inos_Comp_lfs_file_seek(lfs_t *lfs, lfs_file_t *file, lfs_soff_t off, int16 whence)
{
  return lfs_file_seek(lfs, file, off, whence);
}

int16 Inos_Comp_lfs_file_truncate(lfs_t *lfs, lfs_file_t *file, lfs_off_t size)
{
  return lfs_file_truncate(lfs, file, size);
}

lfs_soff_t Inos_Comp_lfs_file_tell(lfs_t *lfs, lfs_file_t *file)
{
  return lfs_file_tell(lfs, file);
}

int16 Inos_Comp_lfs_file_rewind(lfs_t *lfs, lfs_file_t *file)
{
  return lfs_file_rewind(lfs, file);
}

lfs_soff_t Inos_Comp_lfs_file_size(lfs_t *lfs, lfs_file_t *file)
{
  return lfs_file_size(lfs, file);
}
//-----------目录相关操作--------
int16 Inos_Comp_lfs_mkdir(lfs_t *lfs, const char *path)
{
  return lfs_mkdir(lfs, path);
}

int16 Inos_Comp_lfs_dir_open(lfs_t *lfs, lfs_dir_t *dir, const char *path)
{
  return lfs_dir_open(lfs, dir, path);
}

int16 Inos_Comp_lfs_dir_close(lfs_t *lfs, lfs_dir_t *dir)
{
  return lfs_dir_close(lfs, dir);
}

int16 Inos_Comp_lfs_dir_read(lfs_t *lfs, lfs_dir_t *dir, struct lfs_info *info)
{
  return lfs_dir_read(lfs, dir, info);
}

int16 Inos_Comp_lfs_dir_seek(lfs_t *lfs, lfs_dir_t *dir, lfs_off_t off)
{
  return lfs_dir_seek(lfs, dir, off);
}

lfs_soff_t Inos_Comp_lfs_dir_tell(lfs_t *lfs, lfs_dir_t *dir)
{
  return lfs_dir_tell(lfs, dir);
}

int16 Inos_Comp_lfs_dir_rewind(lfs_t *lfs, lfs_dir_t *dir)
{
  return lfs_dir_rewind(lfs, dir);
}

int16 Inos_Comp_lfs_fs_stat(lfs_t *lfs, struct lfs_fsinfo *fsinfo)
{
  return lfs_fs_stat(lfs, fsinfo);
}

lfs_ssize_t Inos_Comp_lfs_fs_size(lfs_t *lfs)
{
  return lfs_fs_size(lfs); 
}

int16 Inos_Comp_lfs_fs_traverse(lfs_t *lfs, int (*cb)(void*, lfs_block_t), void *data)
{
  return lfs_fs_traverse(lfs, cb, data);
}

int16 Inos_Comp_lfs_fs_mkconsistent(lfs_t *lfs)
{
  return lfs_fs_mkconsistent(lfs);
}

int16 Inos_Comp_lfs_fs_gc(lfs_t *lfs)
{
  return lfs_fs_gc(lfs);
}

int16 Inos_Comp_lfs_fs_grow(lfs_t *lfs, lfs_size_t block_count)
{
  return lfs_fs_grow(lfs, block_count);
}

#ifdef LFS_MIGRATE
int16 Inos_Comp_lfs_migrate(lfs_t *lfs, const struct lfs_config *cfg)
{
  return lfs_migrate(lfs, cfg);
}
#endif
#endif

#undef LFS_PORT_C