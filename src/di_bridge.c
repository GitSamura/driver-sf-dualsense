/* Per-process DirectInput wrapper. Only hides exact physical Sony controller from this game
   while the native HID XInput bridge has verified a real input report. Other devices untouched. */
#define COBJMACROS
#define DIRECTINPUT_VERSION 0x0800
#define WIN32_LEAN_AND_MEAN
#define INITGUID
#include <windows.h>
#include <dinput.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <string.h>
#include "mod_paths.h"

typedef HRESULT (WINAPI *RealCreate)(HINSTANCE,DWORD,REFIID,LPVOID*,LPUNKNOWN);
typedef BOOL (WINAPI *Ready)(void);
static INIT_ONCE init=INIT_ONCE_STATIC_INIT;
static HMODULE original=NULL;
static RealCreate create_real=NULL;
static Ready ds_ready=NULL;
static volatile LONG log_filtered=0;
static const DWORD sony_product=0x0ce6054c; // actual native DirectInput enumeration from a tested USB DualSense.
static void log_once(const char *msg){
    if(InterlockedExchange(&log_filtered,1))return;
    wchar_t base[MAX_PATH],file[MAX_PATH];if(!mod_runtime_dir(base,MAX_PATH)||!mod_path(file,MAX_PATH,base,L"\\logs\\bridge.log"))return;
    HANDLE h=CreateFileW(file,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(h==INVALID_HANDLE_VALUE)return;
    SYSTEMTIME t;GetLocalTime(&t);char line[400];int n=snprintf(line,sizeof(line),"%02u:%02u:%02u %s\r\n",t.wHour,t.wMinute,t.wSecond,msg);
    if(n>0&&n<(int)sizeof(line)){DWORD out;WriteFile(h,line,(DWORD)n,&out,0);}
    CloseHandle(h);
}
static BOOL CALLBACK initialize(PINIT_ONCE once,PVOID arg,PVOID *context){
    (void)once;(void)arg;(void)context; wchar_t path[MAX_PATH];UINT n=GetSystemDirectoryW(path,MAX_PATH);
    if(n&&n<MAX_PATH-20){wcscat(path,L"\\dinput8.dll");original=LoadLibraryW(path);}
    if(original)create_real=(RealCreate)GetProcAddress(original,"DirectInput8Create");
    return TRUE;
}
static int native_available(){
    if(!ds_ready){HMODULE x=GetModuleHandleW(L"xinput1_3.dll");if(x)ds_ready=(Ready)GetProcAddress(x,"DriverDualSensePhysicalActive");}
    return ds_ready&&ds_ready();
}
static int is_sony(REFGUID product){return product&&product->Data1==sony_product&&product->Data2==0&&product->Data3==0;}
#define MAKE_WRAPPER(S,STRING_T) \
typedef struct Wrap##S { IDirectInput8##S iface; IDirectInput8##S *real; LONG refs; GUID sony[8]; unsigned count; } Wrap##S; \
typedef struct Ctx##S {Wrap##S *self;LPDIENUMDEVICESCALLBACK##S user;LPVOID data;int filter;} Ctx##S; \
typedef struct SemCtx##S {Wrap##S *self;LPDIENUMDEVICESBYSEMANTICSCB##S user;LPVOID data;int filter;} SemCtx##S; \
static HRESULT WINAPI qi##S(IDirectInput8##S *p,REFIID iid,void **out); \
static Wrap##S *make##S(IDirectInput8##S *p); \
static void remember##S(Wrap##S *w,REFGUID id){for(unsigned n=0;n<w->count;n++)if(IsEqualGUID(id,&w->sony[n]))return;if(w->count<8)w->sony[w->count++]=*id;} \
static BOOL CALLBACK discover##S(const DIDEVICEINSTANCE##S *i,void *arg){Wrap##S *w=arg;if(i&&is_sony(&i->guidProduct))remember##S(w,&i->guidInstance);return DIENUM_CONTINUE;} \
static int reject##S(Wrap##S *w,REFGUID id){if(!native_available())return 0;for(unsigned i=0;i<w->count;i++)if(IsEqualGUID(id,&w->sony[i]))return 1;w->real->lpVtbl->EnumDevices(w->real,DI8DEVCLASS_GAMECTRL,discover##S,w,DIEDFL_ATTACHEDONLY);for(unsigned i=0;i<w->count;i++)if(IsEqualGUID(id,&w->sony[i]))return 1;return 0;} \
static HRESULT WINAPI qi##S(IDirectInput8##S *p,REFIID iid,void **out){if(!out)return E_POINTER;Wrap##S *w=(Wrap##S*)p;if(IsEqualGUID(iid,&IID_IUnknown)||IsEqualGUID(iid,&IID_IDirectInput8##S)){*out=p;InterlockedIncrement(&w->refs);return S_OK;}return w->real->lpVtbl->QueryInterface(w->real,iid,out);} \
static ULONG WINAPI add##S(IDirectInput8##S *p){Wrap##S *w=(Wrap##S*)p;return (ULONG)InterlockedIncrement(&w->refs);} \
static ULONG WINAPI rel##S(IDirectInput8##S *p){Wrap##S *w=(Wrap##S*)p;LONG r=InterlockedDecrement(&w->refs);if(!r){w->real->lpVtbl->Release(w->real);free(w);}return (ULONG)r;} \
static HRESULT WINAPI create##S(IDirectInput8##S *p,REFGUID id,LPDIRECTINPUTDEVICE8##S *out,LPUNKNOWN outer){Wrap##S *w=(Wrap##S*)p;if(reject##S(w,id)){if(out)*out=NULL;log_once("DirectInput: physical Sony controller reserved for native USB/XInput path");return DIERR_DEVICENOTREG;}return w->real->lpVtbl->CreateDevice(w->real,id,out,outer);} \
static BOOL CALLBACK enum_cb##S(const DIDEVICEINSTANCE##S *i,void *arg){Ctx##S *c=arg;if(c->filter&&i&&is_sony(&i->guidProduct)){remember##S(c->self,&i->guidInstance);log_once("DirectInput: filtered physical Sony wheel-profile duplicate, other devices untouched");return DIENUM_CONTINUE;}return c->user(i,c->data);} \
static HRESULT WINAPI enum##S(IDirectInput8##S *p,DWORD t,LPDIENUMDEVICESCALLBACK##S cb,void *arg,DWORD flags){Wrap##S *w=(Wrap##S*)p;if(!cb)return w->real->lpVtbl->EnumDevices(w->real,t,cb,arg,flags);Ctx##S c={w,cb,arg,native_available()};return w->real->lpVtbl->EnumDevices(w->real,t,enum_cb##S,&c,flags);} \
static HRESULT WINAPI status##S(IDirectInput8##S *p,REFGUID id){Wrap##S *w=(Wrap##S*)p;if(reject##S(w,id))return DIERR_DEVICENOTREG;return w->real->lpVtbl->GetDeviceStatus(w->real,id);} \
static HRESULT WINAPI panel##S(IDirectInput8##S *p,HWND win,DWORD f){Wrap##S *w=(Wrap##S*)p;return w->real->lpVtbl->RunControlPanel(w->real,win,f);} \
static HRESULT WINAPI init##S(IDirectInput8##S *p,HINSTANCE h,DWORD v){Wrap##S *w=(Wrap##S*)p;return w->real->lpVtbl->Initialize(w->real,h,v);} \
static HRESULT WINAPI find##S(IDirectInput8##S *p,REFGUID id,STRING_T name,LPGUID result){Wrap##S *w=(Wrap##S*)p;HRESULT hr=w->real->lpVtbl->FindDevice(w->real,id,name,result);if(SUCCEEDED(hr)&&result&&reject##S(w,result))return DIERR_DEVICENOTREG;return hr;} \
static BOOL CALLBACK sem_cb##S(const DIDEVICEINSTANCE##S *i,LPDIRECTINPUTDEVICE8##S d,DWORD f,DWORD r,void *arg){SemCtx##S *c=arg;if(c->filter&&i&&is_sony(&i->guidProduct)){remember##S(c->self,&i->guidInstance);log_once("DirectInput: filtered native Sony semantic duplicate");return DIENUM_CONTINUE;}return c->user(i,d,f,r,c->data);} \
static HRESULT WINAPI sem##S(IDirectInput8##S *p,STRING_T name,LPDIACTIONFORMAT##S fmt,LPDIENUMDEVICESBYSEMANTICSCB##S cb,void *arg,DWORD f){Wrap##S *w=(Wrap##S*)p;if(!cb)return w->real->lpVtbl->EnumDevicesBySemantics(w->real,name,fmt,cb,arg,f);SemCtx##S c={w,cb,arg,native_available()};return w->real->lpVtbl->EnumDevicesBySemantics(w->real,name,fmt,sem_cb##S,&c,f);} \
static HRESULT WINAPI cfg##S(IDirectInput8##S *p,LPDICONFIGUREDEVICESCALLBACK cb,LPDICONFIGUREDEVICESPARAMS##S params,DWORD f,void *arg){Wrap##S *w=(Wrap##S*)p;return w->real->lpVtbl->ConfigureDevices(w->real,cb,params,f,arg);} \
static IDirectInput8##S##Vtbl table##S={qi##S,add##S,rel##S,create##S,enum##S,status##S,panel##S,init##S,find##S,sem##S,cfg##S}; \
static Wrap##S *make##S(IDirectInput8##S *p){Wrap##S *w=calloc(1,sizeof(*w));if(w){w->iface.lpVtbl=&table##S;w->real=p;w->refs=1;}return w;}

MAKE_WRAPPER(A,LPCSTR)
MAKE_WRAPPER(W,LPCWSTR)
HRESULT WINAPI proxy_directinput(HINSTANCE inst,DWORD version,REFIID iid,LPVOID *out,LPUNKNOWN outer){
    InitOnceExecuteOnce(&init,initialize,NULL,NULL);if(!create_real)return E_FAIL;
    HRESULT hr=create_real(inst,version,iid,out,outer);
    if(FAILED(hr)||!out||!*out||outer)return hr;
    if(IsEqualGUID(iid,&IID_IDirectInput8A)){IDirectInput8A *real=*out;WrapA *w=makeA(real);if(w)*out=&w->iface;}
    else if(IsEqualGUID(iid,&IID_IDirectInput8W)){IDirectInput8W *real=*out;WrapW *w=makeW(real);if(w)*out=&w->iface;}
    return hr;
}


