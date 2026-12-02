#include "fs_file.h"
#include "fs_ops.h"
#include "fs_mount.h" 

static struct kfile kfiles[MAX_KFILES]; // Table of currently open files

// Find a free slot and allocate a file descriptor.
static int alloc_fd(void)
{
    int i;

    for (i = 0; i < MAX_KFILES; i++) {
        if (!kfiles[i].used) {
            kfiles[i].used = 1;
            kfiles[i].size = 0;
            kfiles[i].pos = 0;
            return i;
        }
    }

    return -1;
}

// Open a file.
int fs_open(const char *filename)
{
    int fd;

    if (!filename || !g_fs_ops || !g_fs_ops->open)
        return -1;

    fd = alloc_fd(); // Allocate an FD and check for exhaustion.
    if (fd < 0)
        return -1;

    // Have FAT16 open the file and release the FD if it fails.
    if (g_fs_ops->open(&kfiles[fd], filename) != 0) {
        kfiles[fd].used = 0;
        return -1;
    }

    return fd;
}

// Read from a file.
int fs_read(int fd, void *buf, int size)
{
    // Check that the FD is in range and open.
    if (fd < 0 || fd >= MAX_KFILES || !kfiles[fd].used)
        return -1;

    // Check for a buffer, a configured filesystem, and a read callback.
    if (!buf || size < 0 || !g_fs_ops || !g_fs_ops->read)
        return -1;

    return g_fs_ops->read(&kfiles[fd], buf, size);
}

// Close a file descriptor.
int fs_close(int fd)
{
    int result = 0;

    if (fd < 0 || fd >= MAX_KFILES || !kfiles[fd].used)
        return -1;

    if (g_fs_ops && g_fs_ops->close)
        result = g_fs_ops->close(&kfiles[fd]);

    kfiles[fd].used = 0;
    return result;
}

// Return the file size.
int fs_get_file_size(int fd, uint32_t *out_size)
{
    if (fd < 0 || fd >= MAX_KFILES || !kfiles[fd].used || !out_size)
        return -1;

    *out_size = kfiles[fd].size;
    return 0;
}