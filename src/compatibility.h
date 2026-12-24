#ifndef DS_COMPATIBILITY_H
#define DS_COMPATIBILITY_H
#include <wchar.h>
int driver_core_verified(const wchar_t *path);
int driver_host_verified(void);
#endif