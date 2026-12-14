// Compat: old SCE SDK <sifdev.h> on modern ps2sdk.
// File functions map to POSIX stdio used by ps2sdk on the EE.
#ifndef COMPAT_SIFDEV_H
#define COMPAT_SIFDEV_H
#include <sifrpc.h>
#include <loadfile.h>
#include <fcntl.h>
#include <unistd.h>

void sceSifInitRpc(int mode);
int sceSifLoadModule(const char *path, int arg_len, const char *args);

// SCE file flags, values identical to POSIX on the EE.
#define SCE_RDONLY O_RDONLY
#define SCE_WRONLY O_WRONLY
#define SCE_RDWR O_RDWR
#define SCE_CREAT O_CREAT
#define SCE_TRUNC O_TRUNC
#define SCE_APPEND O_APPEND
#define SCE_SEEK_SET SEEK_SET
#define SCE_SEEK_CUR SEEK_CUR
#define SCE_SEEK_END SEEK_END

#define sceOpen open
#define sceClose close
#define sceRead read
#define sceWrite write
#define sceLseek lseek

#endif
