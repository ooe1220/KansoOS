#ifndef FS_MOUNT_H
#define FS_MOUNT_H

#include "fs_ops.h"
#include "drivers/ata.h"
#include "drivers/block.h"

/* Mount the root filesystem by identifying the boot device and selecting its filesystem. */
void fs_mount_root(void);

/* Expose the mount state owned by fs_mount.c. */
extern block_dev_t *g_fs_blk;

#endif