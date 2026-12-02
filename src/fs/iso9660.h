#ifndef ISO9660_H
#define ISO9660_H

#include "../lib/stdint.h"

/*
 * Fixed portion of an ISO 9660 directory record.
 * Conforms to ECMA-119 / ISO 9660.
 * The file identifier (id_len bytes) immediately follows the fixed 33-byte portion.
 * Rock Ridge extension fields may follow the identifier.
 *   Read only id_len bytes to retrieve the name.
 */
typedef struct __attribute__((packed)) {
    uint8_t  len;           /* Total record length in bytes. Zero marks the end. */
    uint8_t  ext_attr_len;  /* Extended attribute length (usually 0) */
    uint32_t lba_le;        /* Extent start LBA (little-endian) */
    uint32_t lba_be;        /* Extent start LBA (big-endian copy, unused here) */
    uint32_t size_le;       /* Data size (little-endian) */
    uint32_t size_be;       /* Data size (big-endian) */
    uint8_t  date[7];       /* Year, month, day, hour, minute, second, and time zone */
    uint8_t  flags;         /* bit0=1 indicates a directory. */
    uint8_t  unit_size;     /* Interleave unit size (usually 0) */
    uint8_t  gap_size;      /* Interleave gap size (usually 0) */
    uint16_t vol_seq_le;    /* Volume sequence number (little-endian) */
    uint16_t vol_seq_be;    /* Volume sequence number (big-endian) */
    uint8_t  id_len;        /* File identifier length in bytes */
} iso_dir_rec_t;

/* Fixed portion size (33 bytes) */
#define ISO_DIR_REC_FIXED_SZ 33

/* flags */
#define ISO_FILE_DIR  0x01   /* Directory */
#define ISO_FILE_SELF 0x02   /* Marker, unused as an internal flag */

/* Keep the semicolon and version suffix when displaying names. */
/* Define ISO_STRIP_SEMICOLON as 1 to remove ";1". */

int iso9660_init(void);

/* ---- Public API ---- */

/*
 * Callback type for reading one 2048-byte block.
 * Supply this callback externally to keep the filesystem independent of the I/O layer, such as g_fs_blk.
 * Return 0 on success and write 2048 bytes to buf.
 */
typedef int (*iso_blk_read_fn)(uint32_t lba, void *buf);

/*
 * Scan the directory records in buf, bounded by bufsz, and print only names.
 * Performs no storage I/O, so tests and stubs can call it.
 */
void iso9660_list_names_only(const void *buf, int bufsz);

/*
 * Read the PVD at logical block 16 to locate the root directory.
 * Display its contents with iso9660_list_names_only.
 */
void iso9660_list_root(void);

#endif