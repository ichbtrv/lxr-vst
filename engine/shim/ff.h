/* Desktop stand-in for ChaN FatFs: the subset presetManager.c uses, backed by stdio.
   Paths are resolved against lexy_fs_root (the folder that plays the role of the SD card). */
#pragma once
#include <stdint.h>
#include <stdio.h>

typedef unsigned int UINT;
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef char TCHAR;
typedef DWORD FSIZE_t;

#define _T(x) x
#define _FS_RPATH 2
#define FF_FS_RPATH 2
#define _MAX_LFN 255

typedef enum {
    FR_OK = 0, FR_DISK_ERR, FR_INT_ERR, FR_NOT_READY, FR_NO_FILE, FR_NO_PATH,
    FR_INVALID_NAME, FR_DENIED, FR_EXIST, FR_INVALID_OBJECT, FR_WRITE_PROTECTED,
    FR_INVALID_DRIVE, FR_NOT_ENABLED, FR_NO_FILESYSTEM, FR_MKFS_ABORTED, FR_TIMEOUT,
    FR_LOCKED, FR_NOT_ENOUGH_CORE, FR_TOO_MANY_OPEN_FILES, FR_INVALID_PARAMETER
} FRESULT;

#define FA_READ 0x01
#define FA_WRITE 0x02
#define FA_OPEN_EXISTING 0x00
#define FA_CREATE_NEW 0x04
#define FA_CREATE_ALWAYS 0x08
#define FA_OPEN_ALWAYS 0x10
#define FA_OPEN_APPEND 0x30

#define AM_RDO 0x01
#define AM_HID 0x02
#define AM_SYS 0x04
#define AM_DIR 0x10
#define AM_ARC 0x20

typedef struct { int mounted; } FATFS;
typedef struct { FILE *fp; } FIL;
typedef struct { void *handle; char pattern[64]; } DIR;
typedef struct { FSIZE_t fsize; WORD fdate; WORD ftime; BYTE fattrib; TCHAR altname[13]; TCHAR fname[_MAX_LFN + 1]; } FILINFO;

#define f_size(fp) lexy_f_size(fp)
FSIZE_t lexy_f_size(FIL *fp);

FRESULT f_mount(FATFS *fs, const TCHAR *path, BYTE opt);
FRESULT f_unmount(const TCHAR *path);
FRESULT f_open(FIL *fp, const TCHAR *path, BYTE mode);
FRESULT f_close(FIL *fp);
FRESULT f_read(FIL *fp, void *buff, UINT btr, UINT *br);
FRESULT f_write(FIL *fp, const void *buff, UINT btw, UINT *bw);
FRESULT f_lseek(FIL *fp, FSIZE_t ofs);
FSIZE_t f_tell(FIL *fp);
FRESULT f_stat(const TCHAR *path, FILINFO *fno);
FRESULT f_mkdir(const TCHAR *path);
FRESULT f_chdir(const TCHAR *path);
FRESULT f_unlink(const TCHAR *path);
FRESULT f_opendir(DIR *dp, const TCHAR *path);
FRESULT f_closedir(DIR *dp);
FRESULT f_readdir(DIR *dp, FILINFO *fno);
FRESULT f_findfirst(DIR *dp, FILINFO *fno, const TCHAR *path, const TCHAR *pattern);
FRESULT f_findnext(DIR *dp, FILINFO *fno);

/* Firmware globals normally defined in FATFS/App/fatfs.c. */
extern FATFS SDFatFS;
extern FIL SDFile;
extern char SDPath[4];

/* Host side: set the folder that acts as the SD card. */
void lexy_fs_set_root(const char *root);
/* Points the card at another folder for one load, then back (one level). */
void lexy_fs_push_root(const char *root);
void lexy_fs_pop_root(void);
/* Whether folder holds an entry called name, ignoring case like FAT does. */
int lexy_fs_has(const char *folder, const char *name);
