#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
#include "mod_paths.h"
typedef struct {const wchar_t *key,*label;int def,min,max;HWND control;} Option;
static Option opt[]={
 {L"AllEffectsEnabled",L"\u0412\u0441\u0435 \u044d\u0444\u0444\u0435\u043a\u0442\u044b DualSense",1,0,1,0},
 {L"AdaptiveTriggers",L"\u0410\u0434\u0430\u043f\u0442\u0438\u0432\u043d\u044b\u0435 \u043a\u0443\u0440\u043a\u0438",1,0,1,0},
 {L"DynamicTriggerPulse",L"\u0414\u0438\u043d\u0430\u043c\u0438\u0447\u0435\u0441\u043a\u0438\u0435 \u0438\u043c\u043f\u0443\u043b\u044c\u0441\u044b \u043a\u0443\u0440\u043a\u043e\u0432",1,0,1,0},
 {L"AudioHaptics",L"HD-\u0432\u0438\u0431\u0440\u0430\u0446\u0438\u044f (\u0430\u0443\u0434\u0438\u043e\u043a\u0430\u043d\u0430\u043b)",1,0,1,0},
 {L"RumbleEnabled",L"\u0412\u0438\u0431\u0440\u0430\u0446\u0438\u044f \u0438\u0433\u0440\u044b / \u0434\u0440\u0438\u0444\u0442",1,0,1,0},
 {L"EngineEnabled",L"\u0414\u0432\u0438\u0433\u0430\u0442\u0435\u043b\u044c \u0438 \u043f\u0435\u0440\u0435\u043a\u043b\u044e\u0447\u0435\u043d\u0438\u0435 \u043f\u0435\u0440\u0435\u0434\u0430\u0447",1,0,1,0},
 {L"ImpactEnabled",L"\u0414\u043e\u043f\u043e\u043b\u043d\u0438\u0442\u0435\u043b\u044c\u043d\u0430\u044f \u043e\u0442\u0434\u0430\u0447\u0430 \u0441\u0442\u043e\u043b\u043a\u043d\u043e\u0432\u0435\u043d\u0438\u0439",1,0,1,0},
 {L"TouchpadCamera",L"\u0423\u043f\u0440\u0430\u0432\u043b\u0435\u043d\u0438\u0435 \u043a\u0430\u043c\u0435\u0440\u043e\u0439 \u0441 \u0442\u0430\u0447\u043f\u0430\u0434\u0430",1,0,1,0},
 {L"Lightbar",L"\u0414\u0438\u043d\u0430\u043c\u0438\u0447\u0435\u0441\u043a\u0430\u044f \u043f\u043e\u0434\u0441\u0432\u0435\u0442\u043a\u0430 \u0438 \u0438\u043d\u0434\u0438\u043a\u0430\u0442\u043e\u0440\u044b",1,0,1,0},
 {L"SpeakerEffects",L"\u0414\u0438\u043d\u0430\u043c\u0438\u043a: \u043e\u0440\u0438\u0433\u0438\u043d\u0430\u043b\u044c\u043d\u044b\u0435 \u0437\u0432\u0443\u043a\u0438 \u0438\u0433\u0440\u044b",1,0,1,0},
 {L"RumblePercent",L"\u0421\u0438\u043b\u0430 \u0432\u0438\u0431\u0440\u0430\u0446\u0438\u0438 (%)",60,0,100,0},
 {L"EnginePercent",L"\u0421\u0438\u043b\u0430 \u0434\u0432\u0438\u0433\u0430\u0442\u0435\u043b\u044f (%)",65,0,100,0},
 {L"ImpactPercent",L"\u0421\u0438\u043b\u0430 \u0441\u0442\u043e\u043b\u043a\u043d\u043e\u0432\u0435\u043d\u0438\u0439 (%)",70,0,100,0},
 {L"SpeakerPercent",L"\u0413\u0440\u043e\u043c\u043a\u043e\u0441\u0442\u044c \u0434\u0438\u043d\u0430\u043c\u0438\u043a\u0430 (%)",65,0,100,0},
 {L"TouchpadSensitivity",L"\u0427\u0443\u0432\u0441\u0442\u0432\u0438\u0442\u0435\u043b\u044c\u043d\u043e\u0441\u0442\u044c \u0442\u0430\u0447\u043f\u0430\u0434\u0430",1200,400,3000,0},
 {L"GasStrength",L"\u0421\u0438\u043b\u0430 R2 (0-3)",2,0,3,0},
 {L"BrakeStrength",L"\u0421\u0438\u043b\u0430 L2 (0-3)",2,0,3,0}
};
static const wchar_t* en_labels[]={L"All DualSense effects",L"Adaptive triggers",L"Dynamic trigger pulses",L"HD haptics (audio channel)",L"Game vibration / drifting",L"Engine and gear changes",L"Additional collision feedback",L"Touchpad camera control",L"Dynamic lighting and player LEDs",L"Speaker: original game sounds",L"Vibration strength (%)",L"Engine strength (%)",L"Collision strength (%)",L"Speaker volume (%)",L"Touchpad sensitivity",L"R2 strength (0-3)",L"L2 strength (0-3)"};
static const wchar_t *tr(const wchar_t *ru,const wchar_t *en){return PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_RUSSIAN?ru:en;}

#define N (sizeof(opt)/sizeof(opt[0]))
#define MASTER 100
#define SAVE 200
#define RESET 201
#define CANCEL 202
static wchar_t cfg[MAX_PATH];
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static void get_values(const wchar_t* file,int *values){for(unsigned i=0;i<N;i++)values[i]=clamp((int)GetPrivateProfileIntW(L"DualSense",opt[i].key,opt[i].def,file),opt[i].min,opt[i].max);}
static int save_values(const wchar_t* file,const int *values){
 wchar_t tmp[MAX_PATH],backup[MAX_PATH],v[20];
 if(swprintf(tmp,MAX_PATH,L"%ls.settings-tmp",file)<0||swprintf(backup,MAX_PATH,L"%ls.settings-backup",file)<0)return 0;
 if(!CopyFileW(file,tmp,FALSE))return 0;
 for(unsigned i=0;i<N;i++){swprintf(v,20,L"%d",clamp(values[i],opt[i].min,opt[i].max));if(!WritePrivateProfileStringW(L"DualSense",opt[i].key,v,tmp)){DeleteFileW(tmp);return 0;}}
 WritePrivateProfileStringW(NULL,NULL,NULL,tmp);
 if(!CopyFileW(file,backup,FALSE)||!MoveFileExW(tmp,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(tmp);return 0;}
 WritePrivateProfileStringW(NULL,NULL,NULL,file);
 return 1;
}
static HFONT font;
static HWND add(HWND parent,const wchar_t *cls,const wchar_t *label,DWORD style,int x,int y,int w,int h,int id){
 HWND ctrl=CreateWindowExW(!wcscmp(cls,L"EDIT")?WS_EX_CLIENTEDGE:0,cls,label,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
 if(ctrl)SendMessageW(ctrl,WM_SETFONT,(WPARAM)font,TRUE);
 return ctrl;
}
static void display(const int *values){wchar_t s[24];for(unsigned i=0;i<N;i++){if(opt[i].max==1)SendMessageW(opt[i].control,BM_SETCHECK,values[i]?BST_CHECKED:BST_UNCHECKED,0);else{swprintf(s,24,L"%d",values[i]);SetWindowTextW(opt[i].control,s);}}}
static void enable_children(){BOOL on=SendMessageW(opt[0].control,BM_GETCHECK,0,0)==BST_CHECKED;for(unsigned i=1;i<N;i++)EnableWindow(opt[i].control,on);}
static LRESULT CALLBACK wnd(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CREATE:{
  font=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
  add(h,L"STATIC",L"Driver San Francisco  /  DualSense",0,16,12,510,24,0);
  add(h,L"STATIC",tr(L"\u0418\u0437\u043c\u0435\u043d\u0435\u043d\u0438\u044f \u0432\u0441\u0442\u0443\u043f\u044f\u0442 \u0432 \u0441\u0438\u043b\u0443 \u043f\u043e\u0441\u043b\u0435 \u043f\u0435\u0440\u0435\u0437\u0430\u043f\u0443\u0441\u043a\u0430 \u0438\u0433\u0440\u044b.",L"Restart the game to apply changes."),0,16,36,510,22,0);
  for(unsigned i=0;i<10;i++)opt[i].control=add(h,L"BUTTON",tr(opt[i].label,en_labels[i]),BS_AUTOCHECKBOX|WS_TABSTOP,16,64+(int)i*25,490,24,MASTER+i);
  for(unsigned i=10;i<N;i++){int y=325+(int)(i-10)*26;add(h,L"STATIC",tr(opt[i].label,en_labels[i]),0,18,y+3,300,23,0);opt[i].control=add(h,L"EDIT",L"",ES_NUMBER|WS_TABSTOP|ES_AUTOHSCROLL,338,y,142,24,MASTER+i);SendMessageW(opt[i].control,EM_SETLIMITTEXT,5,0);}
  add(h,L"STATIC",tr(L"\u041e\u0441\u043d\u043e\u0432\u043d\u043e\u0435 \u0443\u043f\u0440\u0430\u0432\u043b\u0435\u043d\u0438\u0435 \u0433\u0435\u0439\u043c\u043f\u0430\u0434\u043e\u043c \u0441\u043e\u0445\u0440\u0430\u043d\u044f\u0435\u0442\u0441\u044f \u0434\u0430\u0436\u0435 \u0431\u0435\u0437 \u044d\u0444\u0444\u0435\u043a\u0442\u043e\u0432.",L"Basic controller input still works with all effects switched off."),0,16,512,510,22,0);
  add(h,L"BUTTON",tr(L"\u0421\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c",L"Save"),BS_DEFPUSHBUTTON|WS_TABSTOP,16,545,150,32,SAVE);
  add(h,L"BUTTON",tr(L"\u0420\u0435\u043a\u043e\u043c\u0435\u043d\u0434\u043e\u0432\u0430\u043d\u043d\u044b\u0435",L"Recommended"),BS_PUSHBUTTON|WS_TABSTOP,175,545,150,32,RESET);
  add(h,L"BUTTON",tr(L"\u041e\u0442\u043c\u0435\u043d\u0430",L"Cancel"),BS_PUSHBUTTON|WS_TABSTOP,338,545,143,32,CANCEL);
  int values[N];get_values(cfg,values);display(values);enable_children();return 0;
 }
 case WM_COMMAND:{
  unsigned id=LOWORD(wp);
  if(id==MASTER){enable_children();return 0;}
  if(id==RESET){int values[N];for(unsigned i=0;i<N;i++)values[i]=opt[i].def;display(values);enable_children();return 0;}
  if(id==CANCEL){DestroyWindow(h);return 0;}
  if(id==SAVE){int values[N];for(unsigned i=0;i<N;i++){if(opt[i].max==1)values[i]=SendMessageW(opt[i].control,BM_GETCHECK,0,0)==BST_CHECKED;else{wchar_t s[24],*end;GetWindowTextW(opt[i].control,s,24);long v=wcstol(s,&end,10);if(end==s||*end||v<opt[i].min||v>opt[i].max){MessageBoxW(h,tr(L"\u041f\u0440\u043e\u0432\u0435\u0440\u044c\u0442\u0435 \u0447\u0438\u0441\u043b\u043e\u0432\u044b\u0435 \u0437\u043d\u0430\u0447\u0435\u043d\u0438\u044f: \u043e\u043d\u0438 \u0434\u043e\u043b\u0436\u043d\u044b \u0431\u044b\u0442\u044c \u0432 \u0443\u043a\u0430\u0437\u0430\u043d\u043d\u043e\u043c \u0434\u0438\u0430\u043f\u0430\u0437\u043e\u043d\u0435.",L"Check the values: use the indicated range."),L"DualSense",MB_OK|MB_ICONWARNING);SetFocus(opt[i].control);return 0;}values[i]=(int)v;}}
   if(!save_values(cfg,values)){MessageBoxW(h,tr(L"\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u0441\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c INI. \u0421\u0442\u0430\u0440\u044b\u0435 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u0441\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u044b.",L"Could not save INI. Your old settings are preserved."),L"DualSense",MB_OK|MB_ICONERROR);return 0;}
   MessageBoxW(h,tr(L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u0441\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u044b. \u041f\u0435\u0440\u0435\u0437\u0430\u043f\u0443\u0441\u0442\u0438\u0442\u0435 \u0438\u0433\u0440\u0443 \u0434\u043b\u044f \u043f\u0440\u0438\u043c\u0435\u043d\u0435\u043d\u0438\u044f.",L"Settings saved. Restart the game to apply."),L"DualSense",MB_OK|MB_ICONINFORMATION);DestroyWindow(h);return 0;}
  break;
 }
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show){
 (void)previous;(void)show; wchar_t dir[MAX_PATH];if(!mod_exe_dir(dir,MAX_PATH)||!mod_path(cfg,MAX_PATH,dir,L"\\DriverDualSense.ini"))return 6;
 if(!wcscmp(command,L"--self-test")){
  wchar_t test[MAX_PATH],backup[MAX_PATH];if(!GetTempFileNameW(dir,L"DS",0,test))return 7;
  if(!WritePrivateProfileStringW(L"DualSense",L"AllEffectsEnabled",L"1",test))return 1;int old[N],values[N],result[N];get_values(test,old);for(unsigned i=0;i<N;i++)values[i]=opt[i].min;
  if(!save_values(test,values))return 2;get_values(test,result);for(unsigned i=0;i<N;i++)if(result[i]!=values[i])return 3;
  if(!save_values(test,old))return 4;get_values(test,result);for(unsigned i=0;i<N;i++)if(result[i]!=old[i])return 5;if(mod_path(backup,MAX_PATH,test,L".settings-backup"))DeleteFileW(backup);DeleteFileW(test);return 0;
 }
 HANDLE mutex=CreateMutexW(NULL,FALSE,L"Local\\DriverDualSenseSettings");if(!mutex)return 1;if(GetLastError()==ERROR_ALREADY_EXISTS){HWND prev=FindWindowW(L"DriverDualSenseSettings",NULL);if(prev){ShowWindow(prev,SW_RESTORE);SetForegroundWindow(prev);}CloseHandle(mutex);return 0;}
 SetProcessDPIAware();WNDCLASSW c={0};c.lpfnWndProc=wnd;c.hInstance=instance;c.hCursor=LoadCursorW(NULL,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);c.lpszClassName=L"DriverDualSenseSettings";if(!RegisterClassW(&c))return 2;
 RECT r={0,0,520,594};AdjustWindowRectEx(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOPMOST);HWND h=CreateWindowExW(WS_EX_TOPMOST,c.lpszClassName,tr(L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 DualSense",L"DualSense Settings"),WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,instance,NULL);if(!h)return 3;
 ShowWindow(h,SW_SHOW);SetForegroundWindow(h);MSG m;while(GetMessageW(&m,NULL,0,0)>0){if(!IsDialogMessageW(h,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}CloseHandle(mutex);return 0;
}
