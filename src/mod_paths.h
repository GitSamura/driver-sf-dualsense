#ifndef DS_PATHS_H
#define DS_PATHS_H
#include <windows.h>
#include <wchar.h>
/* Never depend on cwd, a developer path, or a hard-coded drive. Use the host
   executable's directory for the DLLs and the settings executable's for its INI. */
static inline int mod_exe_dir(wchar_t *out,size_t cap){
    DWORD n=GetModuleFileNameW(NULL,out,(DWORD)cap);
    if(!n||n>=cap){if(cap)out[0]=0;return 0;}
    wchar_t *slash=wcsrchr(out,L'\\');if(!slash){out[0]=0;return 0;}
    *slash=0;
    return 1;
}
static inline int mod_path(wchar_t *out,size_t cap,const wchar_t *base,const wchar_t *suffix){
    size_t b=wcslen(base),s=wcslen(suffix);
    if(!b||b+s>=cap){if(cap)out[0]=0;return 0;}
    if(out!=base)wmemcpy(out,base,b);
    wmemcpy(out+b,suffix,s+1);
    return 1;
}
static inline int mod_runtime_dir(wchar_t *out,size_t cap){
    if(!mod_exe_dir(out,cap))return 0;
    return mod_path(out,cap,out,L"\\DriverDualSense");
}
#endif
