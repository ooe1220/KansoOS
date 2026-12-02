#ifndef FS_OPS_H
#define FS_OPS_H

#include <stdint.h>

struct kfile;

/* Filesystem operations table, selected per filesystem implementation. */
typedef struct {
    int  (*open)(struct kfile *kf, const char *name);
    int  (*read)(struct kfile *kf, void *buf, int len); 
    int  (*close)(struct kfile *kf); 
    void (*dir)(void); // Lets DIR/LS operate independently of the mounted filesystem.
} fs_ops_t;

/* Currently selected filesystem, set by fs_init_from_boot_sig. */
extern const fs_ops_t *g_fs_ops;

#endif