#include <dirent.h>
#define DIR FF_DIR
#include "ff.h"
#include <fnmatch.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

FATFS SDFatFS;
FIL SDFile;
char SDPath[4] = "0:/";

static char fs_root[1024] = ".";
static char fs_cwd[512] = "/";

void lexy_fs_set_root(const char *root)
{
    snprintf(fs_root, sizeof fs_root, "%s", root);
    snprintf(fs_cwd, sizeof fs_cwd, "/");
}

int lexy_fs_has(const char *folder, const char *name)
{
    void *d = opendir(folder);
    if (!d) return 0;
    struct dirent *e;
    int found = 0;
    while (!found && (e = readdir(d)) != NULL) found = strcasecmp(e->d_name, name) == 0;
    closedir(d);
    return found;
}

static char saved_root[1024], saved_cwd[512];

void lexy_fs_push_root(const char *root)
{
    snprintf(saved_root, sizeof saved_root, "%s", fs_root);
    snprintf(saved_cwd, sizeof saved_cwd, "%s", fs_cwd);
    lexy_fs_set_root(root);
}

void lexy_fs_pop_root(void)
{
    snprintf(fs_root, sizeof fs_root, "%s", saved_root);
    snprintf(fs_cwd, sizeof fs_cwd, "%s", saved_cwd);
}

static void join(char *out, size_t n, const char *path)
{
    if (strncmp(path, "0:", 2) == 0) path += 2;
    if (path[0] == '/') snprintf(out, n, "%s%s", fs_root, path);
    else snprintf(out, n, "%s%s%s%s", fs_root, fs_cwd, strcmp(fs_cwd, "/") ? "/" : "", path);
}

FSIZE_t lexy_f_size(FIL *fp)
{
    long cur = ftell(fp->fp);
    fseek(fp->fp, 0, SEEK_END);
    long end = ftell(fp->fp);
    fseek(fp->fp, cur, SEEK_SET);
    return (FSIZE_t)end;
}

FRESULT f_mount(FATFS *fs, const TCHAR *path, BYTE opt) { (void)path; (void)opt; if (fs) fs->mounted = 1; return FR_OK; }
FRESULT f_unmount(const TCHAR *path) { (void)path; return FR_OK; }

FRESULT f_open(FIL *fp, const TCHAR *path, BYTE mode)
{
    char full[1600];
    join(full, sizeof full, path);
    const char *m = "rb";
    if (mode & FA_CREATE_ALWAYS) m = (mode & FA_READ) ? "w+b" : "wb";
    else if (mode & FA_WRITE) {
        m = "r+b";
        if (access(full, F_OK) != 0 && (mode & (FA_OPEN_ALWAYS | FA_CREATE_NEW))) m = "w+b";
    }
    fp->fp = fopen(full, m);
    return fp->fp ? FR_OK : FR_NO_FILE;
}

FRESULT f_close(FIL *fp) { if (fp->fp) fclose(fp->fp); fp->fp = NULL; return FR_OK; }

FRESULT f_read(FIL *fp, void *buff, UINT btr, UINT *br)
{
    if (!fp->fp) return FR_INVALID_OBJECT;
    *br = (UINT)fread(buff, 1, btr, fp->fp);
    return ferror(fp->fp) ? FR_DISK_ERR : FR_OK;
}

FRESULT f_write(FIL *fp, const void *buff, UINT btw, UINT *bw)
{
    if (!fp->fp) return FR_INVALID_OBJECT;
    *bw = (UINT)fwrite(buff, 1, btw, fp->fp);
    return *bw == btw ? FR_OK : FR_DISK_ERR;
}

FRESULT f_lseek(FIL *fp, FSIZE_t ofs) { return fseek(fp->fp, (long)ofs, SEEK_SET) == 0 ? FR_OK : FR_INT_ERR; }
FSIZE_t f_tell(FIL *fp) { return (FSIZE_t)ftell(fp->fp); }

static void fill_info(FILINFO *fno, const char *name, const struct stat *st)
{
    memset(fno, 0, sizeof *fno);
    snprintf(fno->fname, sizeof fno->fname, "%s", name);
    fno->fsize = (FSIZE_t)st->st_size;
    fno->fattrib = S_ISDIR(st->st_mode) ? AM_DIR : AM_ARC;
}

FRESULT f_stat(const TCHAR *path, FILINFO *fno)
{
    char full[1600];
    struct stat st;
    join(full, sizeof full, path);
    if (stat(full, &st) != 0) return FR_NO_FILE;
    const char *slash = strrchr(path, '/');
    if (fno) fill_info(fno, slash ? slash + 1 : path, &st);
    return FR_OK;
}

FRESULT f_mkdir(const TCHAR *path)
{
    char full[1600];
    join(full, sizeof full, path);
    return mkdir(full, 0755) == 0 ? FR_OK : FR_EXIST;
}

FRESULT f_chdir(const TCHAR *path)
{
    if (strncmp(path, "0:", 2) == 0) path += 2;
    char next[512];
    if (path[0] == '/') snprintf(next, sizeof next, "%s", path);
    else if (strcmp(path, "..") == 0) {
        snprintf(next, sizeof next, "%s", fs_cwd);
        char *s = strrchr(next, '/');
        if (s && s != next) *s = 0; else snprintf(next, sizeof next, "/");
    } else snprintf(next, sizeof next, "%s%s%s", fs_cwd, strcmp(fs_cwd, "/") ? "/" : "", path);
    char full[1600];
    struct stat st;
    snprintf(full, sizeof full, "%s%s", fs_root, next);
    if (stat(full, &st) != 0 || !S_ISDIR(st.st_mode)) return FR_NO_PATH;
    snprintf(fs_cwd, sizeof fs_cwd, "%s", next);
    return FR_OK;
}

FRESULT f_unlink(const TCHAR *path)
{
    char full[1600];
    join(full, sizeof full, path);
    return remove(full) == 0 ? FR_OK : FR_NO_FILE;
}

FRESULT f_opendir(DIR *dp, const TCHAR *path)
{
    char full[1600];
    join(full, sizeof full, path);
    dp->handle = opendir(full);
    dp->pattern[0] = 0;
    return dp->handle ? FR_OK : FR_NO_PATH;
}

FRESULT f_closedir(DIR *dp) { if (dp->handle) closedir(dp->handle); dp->handle = NULL; return FR_OK; }

FRESULT f_readdir(DIR *dp, FILINFO *fno)
{
    struct dirent *e;
    while ((e = readdir(dp->handle)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        if (dp->pattern[0] && fnmatch(dp->pattern, e->d_name, FNM_CASEFOLD) != 0) continue;
        memset(fno, 0, sizeof *fno);
        snprintf(fno->fname, sizeof fno->fname, "%s", e->d_name);
        fno->fattrib = e->d_type == DT_DIR ? AM_DIR : AM_ARC;
        return FR_OK;
    }
    fno->fname[0] = 0;
    return FR_OK;
}

FRESULT f_findfirst(DIR *dp, FILINFO *fno, const TCHAR *path, const TCHAR *pattern)
{
    FRESULT r = f_opendir(dp, path);
    if (r != FR_OK) return r;
    snprintf(dp->pattern, sizeof dp->pattern, "%s", pattern);
    return f_readdir(dp, fno);
}

FRESULT f_findnext(DIR *dp, FILINFO *fno) { return f_readdir(dp, fno); }
