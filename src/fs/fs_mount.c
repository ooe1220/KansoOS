#include "../lib/stddef.h"
#include "../lib/stddef.h"
#include "fs_file.h"
#include "fs_ops.h"
#include "fat16.h"
#include "iso9660.h"
#include "../drivers/bootdev.h"
#include "x86/console.h"
#include "../drivers/block.h" 
#include "../drivers/atapi.h" 

extern const fs_ops_t fat16_ops; 
extern const fs_ops_t iso9660_ops; 

/* ---- Root filesystem mount state ---- */
const fs_ops_t    *g_fs_ops = NULL; // const prevents changes to the pointed-to operations table.
block_dev_t *g_fs_blk = NULL;

/* Connect bootdev to the filesystem implementation. Currently called once by kernel_main and fixed to the boot disk. */
void fs_mount_root(void)
{
    block_dev_t *dev = bootdev_get(); // Get the boot device.

    if (!dev) {
        kputs("file system: no boot device / unsupported media\n");
        return;
    }

    switch (bootdev_type()) {
            case BOOTDEV_CD:

            struct atapi_dev dev = atapi_detect();
            if (dev.present) {
                kputs("atapi: optical drive detected: ");
                kputs(dev.model);
                kputs("\n");
                atapi_set_max_speed();
            } else {
                kputs("atapi: no optical drive found\n");
            } 

            iso9660_init();
            g_fs_ops = &iso9660_ops; // ISO 9660 support is in development.
            break;
        default:
            fat16_init();
            g_fs_ops = &fat16_ops;     // HDD = FAT16
            break;
    }

    g_fs_blk = dev; // The boot device has already been selected by the device mount code.

    kputs("file system: mounted via ");
    kputs(bootdev_name());
    kputs("\n");
}