#include "compatibility.h"
#include <stdio.h>
#include <wchar.h>
int wmain(int argc,wchar_t **argv){
    if(argc==1) {
        if(driver_host_verified()||driver_core_verified(L"nonexistent-driver.exe")) return 1;
        puts("Unknown host and missing file rejected; base compatibility fallback available");
        return 0;
    }
    if(argc!=3) return 2;
    int expected=!wcscmp(argv[2],L"verified");
    int got=driver_core_verified(argv[1]);
    printf("Core verification: %s\n",got?"verified":"fallback");
    return got==expected?0:1;
}