#include "lib/string.h"
#include "../x86/console.h"

#include "iso9660.h" 
#include "../x86/console.h"
#include "../lib/stdint.h"
#include "../lib/stddef.h"

#include "drivers/block.h"    /* block_read */
#include "fs/fs_mount.h" 
#include "drivers/bootdev.h"  /* bootdev_get */

#include "fs/fs_file.h" 

#define ISO_PVD_LBA       16u
#define ISO_SECTOR_SIZE   2048u
#define ISO_ROOT_OFFSET   156u // Use an offset because this access does not need a structure.
#define ISO_MAGIC         "CD001"

#define ISO_REC_FLAGS    25u      /* 0x02 marks a directory. */

/* Offsets within a directory record */
#define ISO_REC_EXTENT    2u
#define ISO_REC_SIZE      10u

/* ---- File-scoped state, analogous to FAT16's g_fat_lba and related fields ---- */
static uint32_t g_iso_root_lba  = 0;
static uint32_t g_iso_root_size = 0;



/* Convert a little-endian u32 to host byte order without a library helper. */
static uint32_t le32(const uint8_t *b)
{
    return (uint32_t)b[0]
         | ((uint32_t)b[1] << 8)
         | ((uint32_t)b[2] << 16)
         | ((uint32_t)b[3] << 24);
}

/* The name starts after the fixed portion and any extended attributes. */
static const uint8_t *iso_name_ptr(const iso_dir_rec_t *rec)
{
    return (const uint8_t *)rec + ISO_DIR_REC_FIXED_SZ + rec->ext_attr_len;
}

int iso9660_init(void)
{
    uint8_t pvd[ISO_SECTOR_SIZE]; // Use the PVD to locate the root directory.
    const uint8_t *rec;
    uint32_t extent, size;
    block_dev_t *dev = bootdev_get();

    if (!dev || !dev->read)
        return -1;

    /* Verify that the CD uses 2048-byte sectors. */
    if (dev->block_size != ISO_SECTOR_SIZE) {
        kputs("iso9660: unexpected block size\n");
        return -1;
    }

    /* 1. Read the PVD. */
    if (block_read(dev, ISO_PVD_LBA, 1, pvd) != 0) {
        kputs("iso9660: read PVD(16) failed\n");
        return -1;
    }

    /* 2. Verify type=1 and the "CD001" signature. */
    if (pvd[0] != 0x01 || memcmp(pvd + 1, ISO_MAGIC, 5) != 0) {
        kputs("iso9660: not an ISO9660 volume (no PVD)\n");
        return -1;
    }

    /* 3. Read the extent and size from the root directory record at PVD+156. */
    rec = pvd + ISO_ROOT_OFFSET;

    if (rec[0] < 34) {
        kputs("iso9660: bad root record\n");
        return -1;
    }

    extent = le32(rec + 2);            /* extent_loc (LE) */
    size   = le32(rec + 10);           /* size (LE) */

    if (extent == 0 || size == 0) {
        kputs("iso9660: root extent is empty\n");
        return -1;
    }

    g_iso_root_lba  = extent;
    g_iso_root_size = size;

    kprintf("ISO9660 init ok: root=%u size=%u\n", extent, size);
    return 0;
}

/* Print only the name of one record. Keep ;1 unless stripping is enabled. */
static void iso_print_name(const iso_dir_rec_t *rec)
{
    const uint8_t *name = iso_name_ptr(rec);
    int i;

    for (i = 0; i < rec->id_len; i++) {
#ifdef ISO_STRIP_SEMICOLON
        if (name[i] == ';') break;
#endif
        kputc(name[i]);
    }
}

void iso9660_list_names_only(const void *buf, int bufsz)
{
    const uint8_t *p   = (const uint8_t *)buf;
    const uint8_t *end = p + bufsz;

    while (p < end) {
        const iso_dir_rec_t *rec = (const iso_dir_rec_t *)p;

        if (rec->len == 0)                       /* End marker */
            break;
        if (rec->len < ISO_DIR_REC_FIXED_SZ || p + rec->len > end)
            break;                               /* Guard against malformed records. */

        /* Remove this check to include the current (0x00) and parent (0x01) directory entries. */
        const uint8_t *name = iso_name_ptr(rec);
        if (rec->id_len == 1 && (name[0] == 0x00 || name[0] == 0x01)) {
            p += rec->len;
            continue;
        }

        iso_print_name(rec);
        kputs(rec->flags & ISO_FILE_DIR ? "/\n" : "\n");

        p += rec->len;                           /* Records vary in size, so advance by len bytes. */
    }
}

void iso9660_list_root(void)
{
    uint8_t root[2048];
    block_dev_t *dev = bootdev_get();

    if (block_read(dev, g_iso_root_lba, 1, root) != 0) {
        kputs("iso9660: read root failed\n");
        return;
    }

    iso9660_list_names_only(root, 2048);
}

/* Find the record with a matching name in the root directory, analogous to fat16_find_file. */
static int iso9660_find_file(const char *name, uint32_t *extent, uint32_t *size)
{
    uint8_t root[ISO_SECTOR_SIZE];
    const uint8_t *p, *end;
    int namelen = 0;

    if (g_iso_root_lba == 0) return 0;

    if (block_read(g_fs_blk, g_iso_root_lba, 1, root) != 0) {
        kputs("iso9660: read root failed\n");
        return 0;
    }

    //kprintf(name); // Printed catbim.c during debugging.

    /* Length of "KERNEL.BIN". Ignore the version suffix beginning with ';'. */
    while (name[namelen] && name[namelen] != ';') namelen++;


    p   = root;
    end = root + ISO_SECTOR_SIZE;

    while (p < end) {
        const iso_dir_rec_t *rec = (const iso_dir_rec_t *)p;

        if (rec->len == 0) break;
        if (rec->len < ISO_DIR_REC_FIXED_SZ || p + rec->len > end) break;

        if (!(rec->flags & ISO_FILE_DIR)) {
            const uint8_t *rn = iso_name_ptr(rec);
            int rlen = 0;

            /* An ISO name looks like "KERNEL.BIN;1". Compare up to the ';'. */
            while (rlen < rec->id_len && rn[rlen] != ';') rlen++;

            // Print the candidate name as well.
            //for (int i = 0; i < rlen; i++) kputc(rn[i]);
            //kputs("\n"); 

            if (rlen == namelen && memcmp(name, rn, namelen) == 0) {
                *extent = le32((const uint8_t *)rec + ISO_REC_EXTENT);
                *size   = le32((const uint8_t *)rec + ISO_REC_SIZE);
                return 1;
            }
        }

        p += rec->len;
    }

    kputs("nai ");
    return 0;
}

// Convert the filename to uppercase, ignoring the suffix beginning with ';'.
static void iso_uppername(const char *src, char *dst)
{
    int i = 0;
    while (src[i] && src[i] != ';' && i < 255) {
        char c = src[i];
        if (c >= 'a' && c <= 'z') c -= ('a' - 'A');
        dst[i++] = c;
    }
    dst[i] = '\0';
}

static int iso9660_open_op(struct kfile *file, const char *name)
{
    uint32_t extent, size;
    char upper[256];

    if (!file || !name) return -1;

iso_uppername(name, upper); 
    //if (!iso9660_find_file(name, &extent, &size)) return -1;
if (!iso9660_find_file(upper, &extent, &size)) return -1;

    file->first_unit = extent;   /* ISO 9660 uses this field for the starting LBA. */
    file->size       = size;
    file->pos        = 0;
    return 0;
}


static int iso9660_read(struct kfile *file, void *buf, int size)
{
    uint32_t want, nsec;

    if (!file || !file->used || !g_fs_blk) return -1;

    /* ISO 9660 file data is contiguous, so read directly from starting LBA + pos/2048. */
    if (file->pos >= file->size) return 0;   /* EOF */

    want = (size + ISO_SECTOR_SIZE - 1u) / ISO_SECTOR_SIZE;
    nsec = (want < 8u) ? want : 8u;          /* Cap the transfer size to avoid overflowing the buffer. */

    if (block_read(g_fs_blk, file->first_unit + file->pos / ISO_SECTOR_SIZE,
                   nsec, buf) != 0)
        return -1;

    file->pos += nsec * ISO_SECTOR_SIZE;
    return (int)(nsec * ISO_SECTOR_SIZE);
}

static int iso9660_close_op(struct kfile *file)
{
    (void)file;
    return 0;
}

const fs_ops_t iso9660_ops = {
    .open  = iso9660_open_op,
    .read  = iso9660_read,
    .close = iso9660_close_op,
    .dir   = iso9660_list_root,
};