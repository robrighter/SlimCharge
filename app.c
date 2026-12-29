#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <commctrl.h>
#include <bcrypt.h>

#define PROTECT 20
#define FULL 21
#define BIOS L"HARDWARE\\DESCRIPTION\\System\\BIOS"
#define DRIVER L"SYSTEM\\CurrentControlSet\\Services\\qcpmicglink"
#define DRIVER_SUFFIX L"\\System32\\DriverStore\\FileRepository\\qcpmicglink8380.inf_arm64_201a62abd5050d1f\\qcpmicglink8380.sys"

static BOOL matches(LPCWSTR key,LPCWSTR name,LPCWSTR expected) {
    WCHAR value[512];
    DWORD n=sizeof(value);
    return RegGetValueW(HKEY_LOCAL_MACHINE,key,name,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ|RRF_NOEXPAND,
        NULL,value,&n)==ERROR_SUCCESS && !lstrcmpiW(value,expected);
}

static BOOL verifiedDriver(void) {
    static const BYTE expected[] = {
        0x7c,0x7f,0xae,0x24,0x26,0xbd,0x1c,0x55,0xdc,0x62,0x22,0x3b,0xe3,0x21,0x45,0x6b,
        0xf8,0xb5,0xaf,0xf7,0xdb,0x17,0x5b,0x96,0x45,0xa0,0xe6,0x9c,0xcd,0x8f,0x74,0x8b};
    WCHAR path[512];
    DWORD len=GetSystemWindowsDirectoryW(path,MAX_PATH);
    if(!len || len>=MAX_PATH || !matches(DRIVER,L"ImagePath",L"\\SystemRoot" DRIVER_SUFFIX)) return FALSE;
    lstrcatW(path,DRIVER_SUFFIX);
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE) return FALSE;
    static BYTE bytes[2*1024*1024];
    BYTE digest[32];
    DWORD n;
    LARGE_INTEGER size;
    BOOL ok=GetFileSizeEx(file,&size) && size.QuadPart>0 && size.QuadPart<=sizeof(bytes)
        && ReadFile(file,bytes,(DWORD)size.QuadPart,&n,NULL) && n==size.QuadPart
        && BCryptHash(BCRYPT_SHA256_ALG_HANDLE,NULL,0,bytes,n,digest,32)==0;
    CloseHandle(file);
    if(!ok) return FALSE;
    for(int i=0;i<32;i++) if(digest[i]!=expected[i]) return FALSE;
    return TRUE;
}

static LPCWSTR incompatible(void) {
    if(!matches(BIOS,L"SystemProductName",L"83ED")) return L"Read only: requires Lenovo 83ED.";
    if(!matches(BIOS,L"BIOSVersion",L"NHCN62WW")) return L"Read only: untested BIOS version.";
    if(!verifiedDriver()) return L"Read only: cannot verify the tested Qualcomm driver.";
    return NULL;
}

static BOOL elevated(void) {
    HANDLE h;
    DWORD n;
    TOKEN_ELEVATION info;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&h)) return FALSE;
    BOOL ok=GetTokenInformation(h,TokenElevation,&info,sizeof(info),&n);
    CloseHandle(h);
    return ok && info.TokenIsElevated;
}

static BOOL ready(SYSTEM_POWER_STATUS *p){
    return p->ACLineStatus==1 && p->BatteryLifePercent<=100 && !(p->BatteryFlag & 128);
}

static BOOL payload(int id,DWORD *args){
    if(id!=PROTECT && id!=FULL) return FALSE;
    args[0]=1; args[1]=id==FULL?100:80; args[2]=5;
    return TRUE;
}

#ifndef TEST
static LPCWSTR block;
static void refresh(HWND w){
    SYSTEM_POWER_STATUS p;
    WCHAR msg[128];
    BOOL known=GetSystemPowerStatus(&p) && p.BatteryLifePercent<=100;
    if(known){
        LPCWSTR ac=p.ACLineStatus==1?L"Plugged in":p.ACLineStatus==0?L"On battery":L"AC unknown";
        LPCWSTR state=p.BatteryFlag==255?L"Unknown":(p.BatteryFlag&8)?L"Charging":L"Not charging";
        wsprintfW(msg,L"%u%%     /     %s     /     %s",p.BatteryLifePercent,ac,state);
    }
    SetDlgItemTextW(w,10,known?msg:L"Battery unavailable");
    SendDlgItemMessageW(w,11,PBM_SETPOS,known?p.BatteryLifePercent:0,0);
    BOOL online=known && ready(&p);
    SetDlgItemTextW(w,12,block?block:online?L"Compatible configuration. Choose a window to apply.":L"Connect AC power to change the charging window.");
    EnableWindow(GetDlgItem(w,PROTECT),!block && online);
    EnableWindow(GetDlgItem(w,FULL),!block && online);
}

static void apply(HWND w,int id){
    DWORD args[3],out;
    if(block || !payload(id,args)) return;
    LPCWSTR question=id==FULL?
        L"Request 95-100%? This option is unverified on this model and is not a factory reset.":
        L"Request 75-80%? This experimental setting may persist after reboot. Restoring full charging is unverified.";
    if(MessageBoxW(w,question,L"SlimCharge",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES) return;
    SYSTEM_POWER_STATUS p;
    block=incompatible();
    if(block || !elevated() || !GetSystemPowerStatus(&p) || !ready(&p)){
        MessageBoxW(w,L"Checks failed. No request sent.",L"SlimCharge",MB_ICONERROR);
        return;
    }
    HANDLE h=CreateFileW(L"\\\\.\\QCOMBATTMGR",GENERIC_READ,3,NULL,OPEN_EXISTING,0,NULL);
    BOOL ok=h!=INVALID_HANDLE_VALUE && DeviceIoControl(h,0x80092044,args,sizeof(args),NULL,0,&out,NULL);
    DWORD error=GetLastError();
    if(h!=INVALID_HANDLE_VALUE) CloseHandle(h);
    WCHAR msg[160];
    if(ok) wsprintfW(msg,L"Driver accepted %u-%u%%. Watch the battery to verify the result.",args[1]-5,args[1]);
    else wsprintfW(msg,L"Request failed (Windows error %u). Setting unknown.",error);
    MessageBoxW(w,msg,L"SlimCharge",ok?MB_ICONINFORMATION:MB_ICONERROR);
}

static INT_PTR CALLBACK dialog(HWND w,UINT m,WPARAM wp,LPARAM lp){
    (void)lp;
    if(m==WM_INITDIALOG){
        block=incompatible();
        if(!block && !elevated()) block=L"Read only. Right-click SlimCharge and choose Run as administrator to apply changes.";
        SetTimer(w,1,3000,NULL);
        refresh(w);
    } else if(m==WM_TIMER) refresh(w);
    else if(m==WM_CLOSE || (m==WM_COMMAND && LOWORD(wp)==IDCANCEL)) EndDialog(w,0);
    else if(m==WM_COMMAND && HIWORD(wp)==BN_CLICKED) apply(w,LOWORD(wp));
    else return FALSE;
    return TRUE;
}

void mainCRTStartup(void){
    INITCOMMONCONTROLSEX controls={sizeof(controls),ICC_PROGRESS_CLASS};
    SetProcessDPIAware();
    InitCommonControlsEx(&controls);
    ExitProcess(DialogBoxW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(101),NULL,dialog)==-1);
}
#else
// No device command code is compiled into this test program.
void mainCRTStartup(void){
    DWORD a[3];
    SYSTEM_POWER_STATUS p;
    p.BatteryFlag=1; p.BatteryLifePercent=75; p.ACLineStatus=1;
    if(!ready(&p)) ExitProcess(1);
    p.ACLineStatus=0;
    if(ready(&p)) ExitProcess(2);
    if(!payload(PROTECT,a)||a[0]!=1||a[1]!=80||a[2]!=5) ExitProcess(3);
    if(!payload(FULL,a)||a[0]!=1||a[1]!=100||a[2]!=5||payload(0,a)) ExitProcess(4);
    ExitProcess(incompatible()?10:0);
}
#endif

