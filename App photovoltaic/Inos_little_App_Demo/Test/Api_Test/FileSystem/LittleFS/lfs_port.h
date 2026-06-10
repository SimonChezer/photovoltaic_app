/*
 * lfs utility functions
 *
 * Copyright (c) 2022, The littlefs authors.
 * Copyright (c) 2017, Arm Limited. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef LFS_PORT_H
#define LFS_PORT_H

#undef EXT
#ifdef LFS_PORT_C
#define EXT
#else
#define EXT extern
#endif

#define STORA_BLOCK_SIZE        4096 
#define STORA_BLOCK_NUM         8
   
EXT int16 lfs_flash_init(struct lfs_config *cfg);

EXT int errno_2lfs(int8 errno);
EXT int lfs_read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size);
EXT int lfs_prog(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, const void *buffer, lfs_size_t size);
EXT int lfs_erase(const struct lfs_config *c, lfs_block_t block);
EXT int lfs_sync(const struct lfs_config *c);

#if 0

EXT int16 Inos_Comp_lfs_format(lfs_t *lfs, const struct lfs_config *cfg);
EXT int16 Inos_Comp_lfs_mount(lfs_t *lfs, const struct lfs_config *config);
EXT int16 Inos_Comp_lfs_unmount(lfs_t *lfs);
EXT int16 Inos_Comp_lfs_remove(lfs_t *lfs, const char *path);
EXT int16 Inos_Comp_lfs_rename(lfs_t *lfs, const char *oldpath, const char *newpath);
EXT int16 Inos_Comp_lfs_stat(lfs_t *lfs, const char *path, struct lfs_info *info);
EXT lfs_ssize_t Inos_Comp_lfs_getattr(lfs_t *lfs, const char *path,
        uint8 type, void *buffer, lfs_size_t size);
EXT int16 Inos_Comp_lfs_setattr(lfs_t *lfs, const char *path,
        uint8 type, const void *buffer, lfs_size_t size);
EXT int16 Inos_Comp_lfs_removeattr(lfs_t *lfs, const char *path, uint8 type);

//-----------文件相关操作----------
EXT int16 Inos_Comp_lfs_file_open(lfs_t *lfs, lfs_file_t *file, const char *path, int16 flags);
EXT int16 Inos_Comp_lfs_file_opencfg(lfs_t *lfs, lfs_file_t *file,
        const char *path, int16 flags, const struct lfs_file_config *config);
EXT int16 Inos_Comp_lfs_file_close(lfs_t *lfs, lfs_file_t *file);
EXT int16 Inos_Comp_lfs_file_sync(lfs_t *lfs, lfs_file_t *file);
EXT lfs_ssize_t Inos_Comp_lfs_file_read(lfs_t *lfs, lfs_file_t *file, void *buffer, lfs_size_t size);
EXT lfs_ssize_t Inos_Comp_lfs_file_write(lfs_t *lfs, lfs_file_t *file, const void *buffer, lfs_size_t size);
EXT lfs_soff_t Inos_Comp_lfs_file_seek(lfs_t *lfs, lfs_file_t *file, lfs_soff_t off, int16 whence);
EXT int16 Inos_Comp_lfs_file_truncate(lfs_t *lfs, lfs_file_t *file, lfs_off_t size);
EXT lfs_soff_t Inos_Comp_lfs_file_tell(lfs_t *lfs, lfs_file_t *file);
EXT int16 Inos_Comp_lfs_file_rewind(lfs_t *lfs, lfs_file_t *file);
EXT lfs_soff_t Inos_Comp_lfs_file_size(lfs_t *lfs, lfs_file_t *file);
//-----------目录相关操作--------
EXT int16 Inos_Comp_lfs_mkdir(lfs_t *lfs, const char *path);
EXT int16 Inos_Comp_lfs_dir_open(lfs_t *lfs, lfs_dir_t *dir, const char *path);
EXT int16 Inos_Comp_lfs_dir_close(lfs_t *lfs, lfs_dir_t *dir);
EXT int16 Inos_Comp_lfs_dir_read(lfs_t *lfs, lfs_dir_t *dir, struct lfs_info *info);
EXT int16 Inos_Comp_lfs_dir_seek(lfs_t *lfs, lfs_dir_t *dir, lfs_off_t off);
EXT lfs_soff_t Inos_Comp_lfs_dir_tell(lfs_t *lfs, lfs_dir_t *dir);
EXT int16 Inos_Comp_lfs_dir_rewind(lfs_t *lfs, lfs_dir_t *dir);
EXT int16 Inos_Comp_lfs_fs_stat(lfs_t *lfs, struct lfs_fsinfo *fsinfo);
EXT lfs_ssize_t Inos_Comp_lfs_fs_size(lfs_t *lfs);
EXT int16 Inos_Comp_lfs_fs_traverse(lfs_t *lfs, int (*cb)(void*, lfs_block_t), void *data);
EXT int16 Inos_Comp_lfs_fs_mkconsistent(lfs_t *lfs);
EXT int16 Inos_Comp_lfs_fs_gc(lfs_t *lfs);
EXT int16 Inos_Comp_lfs_fs_grow(lfs_t *lfs, lfs_size_t block_count);
#ifdef LFS_MIGRATE
EXT int16 Inos_Comp_lfs_migrate(lfs_t *lfs, const struct lfs_config *cfg);
#endif

#endif





#endif //LFS_PORT_H