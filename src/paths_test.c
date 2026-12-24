#include "mod_paths.h"
#include <stdio.h>
#include <string.h>
#define C(x) do{if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){
    wchar_t d[MAX_PATH],base[MAX_PATH],out[MAX_PATH],small[4];
    C(mod_exe_dir(d,MAX_PATH));
    C(mod_runtime_dir(base,MAX_PATH));
    C(mod_path(out,MAX_PATH,d,L"\\DriverDualSense"));
    C(!wcscmp(base,out));
    C(mod_path(out,MAX_PATH,base,L"\\DriverDualSense.ini"));
    C(!wcscmp(out+wcslen(out)-20,L"\\DriverDualSense.ini"));
    C(!mod_path(small,4,L"long",L"er"));
    C(!mod_path(small,4,L"",L"x"));
    C(mod_path(out,MAX_PATH,L"C:\\Example \u0418\u0433\u0440\u0430",L"\\DriverDualSense"));
    C(!wcscmp(out,L"C:\\Example \u0418\u0433\u0440\u0430\\DriverDualSense"));
    puts("PASS executable-relative Unicode paths, no dependence on current directory");
    return 0;
}
