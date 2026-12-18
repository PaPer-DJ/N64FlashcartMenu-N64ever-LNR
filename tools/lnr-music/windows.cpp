// N64ever-LNR music converter. One portable Win64 binary.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <thread>
#include <memory>
#include <vector>
#include "engine.hpp"

using namespace lnr;
using std::wstring;
static HWND root,title,folder,status,progress,logbox,buttons[4];
static HFONT mainfont,brand;
static fs::path destination;
static bool busy=false;
enum { F_FILES=21,F_TREE,F_DEST,F_OPEN, REPORT=WM_APP+10, FINISHED };
struct Message { int pct; wstring line,now; };
static wstring wide(const std::string& str) {
    if(str.empty()) return {};
    int n=MultiByteToWideChar(CP_UTF8,0,str.data(),int(str.size()),nullptr,0);
    wstring s(n,L' '); MultiByteToWideChar(CP_UTF8,0,str.data(),int(str.size()),s.data(),n); return s;
}
static void notify(size_t i,size_t n,const fs::path& file,const std::string& text) {
    wstring name=file.filename().wstring();
    wstring line=text=="..."?L"":wide(text)+L"    "+name;
    auto msg=new Message{int(n?i*100/n:0),line,L"Convirtiendo   "+name};
    if(!PostMessageW(root,REPORT,0,(LPARAM)msg)) delete msg;
}
static void lock_ui(bool value) {
    busy=value;
    for(int i=0;i<3;i++) EnableWindow(buttons[i],!busy);
}
static void start(Paths files) {
    if(busy||files.empty()) return;
    lock_ui(true); SetWindowTextW(status,L"Buscando archivos de música…");
    SendMessageW(progress,PBM_SETPOS,0,0);
    SendMessageW(logbox,LB_RESETCONTENT,0,0);
    std::thread([files=std::move(files),dest=destination]{
        Report rep;
        try { rep=convert(files,dest,notify); }
        catch(...) {rep.failed++;notify(0,0,{},"No se pudo completar el lote.");}
        PostMessageW(root,FINISHED,rep.ok,rep.failed);
    }).detach();
}
static fs::path choose_dir(const wchar_t* caption) {
    BROWSEINFOW bi{}; bi.hwndOwner=root; bi.lpszTitle=caption;
    bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
    auto pidl=SHBrowseForFolderW(&bi);
    if(!pidl)return {};
    wchar_t result[MAX_PATH]={};
    BOOL ok=SHGetPathFromIDListW(pidl,result);
    CoTaskMemFree(pidl);return ok?fs::path(result):fs::path();
}
static Paths choose_songs() {
    std::vector<wchar_t> b(65536);
    OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=root;
    dialog.lpstrFilter=L"Música MP3 o WAV\0*.mp3;*.wav\0\0";
    dialog.lpstrFile=b.data(); dialog.nMaxFile=DWORD(b.size());
    dialog.Flags=OFN_EXPLORER|OFN_FILEMUSTEXIST|OFN_ALLOWMULTISELECT|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&dialog))return {};
    fs::path first(b.data());wchar_t *p=b.data()+wcslen(b.data())+1;
    if(!*p)return {first};
    Paths files;
    while(*p){files.push_back(first/p);p+=wcslen(p)+1;}
    return files;
}
static HWND child(const wchar_t *cls,const wchar_t *text,DWORD style,int x,int y,int w,int h,int id=0) {
    HWND c=CreateWindowExW(0,cls,text,style|WS_CHILD|WS_VISIBLE,x,y,w,h,root,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    SendMessageW(c,WM_SETFONT,(WPARAM)mainfont,TRUE); return c;
}
static LRESULT CALLBACK handle(HWND hwnd,UINT m,WPARAM wp,LPARAM lp) {
    switch(m) {
    case WM_CREATE: {
        root=hwnd;
        mainfont=CreateFontW(-17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        brand=CreateFontW(-26,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        title=child(L"STATIC",L"N64ever-LNR    /    Música para el menú",SS_LEFT,22,17,628,40);
        SendMessageW(title,WM_SETFONT,(WPARAM)brand,TRUE);
        child(L"STATIC",L"Arrastra aquí canciones MP3, WAV o carpetas completas.",SS_LEFT,22,64,620,26);
        child(L"STATIC",L"Salida WAV64   ·   22.050 Hz   ·   Estéreo   ·   VADPCM para Jumper y Expansion Pak",SS_LEFT,22,92,629,26);
        buttons[0]=child(L"BUTTON",L"Elegir canciones…",WS_TABSTOP|BS_DEFPUSHBUTTON,22,133,156,38,F_FILES);
        buttons[1]=child(L"BUTTON",L"Elegir carpeta…",WS_TABSTOP,188,133,144,38,F_TREE);
        buttons[2]=child(L"BUTTON",L"Cambiar destino…",WS_TABSTOP,342,133,153,38,F_DEST);
        buttons[3]=child(L"BUTTON",L"Abrir destino",WS_TABSTOP,505,133,134,38,F_OPEN);
        folder=child(L"STATIC",destination.c_str(),SS_PATHELLIPSIS|SS_NOPREFIX,22,189,617,25);
        logbox=child(L"LISTBOX",L"",LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_BORDER|WS_TABSTOP,22,222,617,164);
        progress=child(PROGRESS_CLASSW,L"",PBS_SMOOTH,22,400,617,12);
        status=child(L"STATIC",L"Copia los WAV64 a /menu/n64ever/music/ en tu microSD.",SS_PATHELLIPSIS|SS_NOPREFIX,22,425,617,28);
        DragAcceptFiles(root,TRUE);
        return 0;
    }
    case WM_COMMAND:
        if(HIWORD(wp)!=BN_CLICKED) break;
        switch(LOWORD(wp)) {
        case F_FILES:start(choose_songs());break;
        case F_TREE:{auto f=choose_dir(L"Convertir la carpeta y sus subcarpetas");if(!f.empty()) start({f});break;}
        case F_DEST:{auto f=choose_dir(L"Carpeta donde se guardarán los WAV64");
            if(!f.empty()){destination=f;SetWindowTextW(folder,f.c_str());}break;}
        case F_OPEN:{std::error_code ec;fs::create_directories(destination,ec);
            if(ec || (INT_PTR)ShellExecuteW(hwnd,L"open",destination.c_str(),nullptr,nullptr,SW_SHOW)<=32)
                MessageBoxW(hwnd,L"Elige una carpeta donde puedas escribir.",L"Destino",MB_ICONWARNING);
            break;}
        } return 0;
    case WM_DROPFILES: {
        Paths files; HDROP drop=(HDROP)wp;UINT count=DragQueryFileW(drop,0xffffffff,nullptr,0);
        if(!busy)for(UINT j=0;j<count;j++){
            std::vector<wchar_t>b(DragQueryFileW(drop,j,nullptr,0)+1);
            DragQueryFileW(drop,j,b.data(),UINT(b.size()));files.emplace_back(b.data());
        }
        DragFinish(drop);start(std::move(files));return 0;
    }
    case REPORT:{
        std::unique_ptr<Message> ev((Message*)lp);
        SendMessageW(progress,PBM_SETPOS,ev->pct,0);SetWindowTextW(status,ev->now.c_str());
        if(!ev->line.empty()){
            LRESULT row=SendMessageW(logbox,LB_ADDSTRING,0,(LPARAM)ev->line.c_str());
            SendMessageW(logbox,LB_SETTOPINDEX,row,0);
        }return 0;}
    case FINISHED:{
        wstring s=L"Convertidas   "+std::to_wstring(wp)+L"       Errores   "+std::to_wstring(lp)+L"       Copia los WAV64 a /menu/n64ever/music/";
        SetWindowTextW(status,s.c_str());lock_ui(false);return 0;}
    case WM_CLOSE:
        if(busy){MessageBeep(MB_ICONINFORMATION);return 0;}break;
    case WM_DESTROY:DeleteObject(mainfont);DeleteObject(brand);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,m,wp,lp);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    int argc; wchar_t **args=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!args)return 1;
    Paths input;
    for(int j=1;j<argc;++j)input.emplace_back(args[j]);
    LocalFree(args);
    if(input.size()>=3 && input[0]==L"--out") {
        auto out=input[1];input.erase(input.begin(),input.begin()+2);
        try{return convert(input,out,[](auto,auto,const auto&,const auto&){}).failed?1:0;}catch(...){return 1;}
    }
    wchar_t self[32768]{}; GetModuleFileNameW(nullptr,self,32768);
    destination=fs::path(self).parent_path()/L"music";
    OleInitialize(nullptr);
    INITCOMMONCONTROLSEX init{sizeof(init),ICC_PROGRESS_CLASS};InitCommonControlsEx(&init);
    WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=handle;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);wc.lpszClassName=L"N64everLNRMusic";wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    if(!RegisterClassW(&wc)) return 1;
    DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT rect{0,0,662,466};AdjustWindowRect(&rect,style,FALSE);
    auto h=CreateWindowW(wc.lpszClassName,L"LaNaveRETRO   ·   Conversor WAV64   ·   1.2.0 beta 3",style,
        CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
    if(!h)return 1;
    ShowWindow(h,show);UpdateWindow(h);start(std::move(input));
    MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0) {
        if(!IsDialogMessageW(h,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    OleUninitialize();return 0;
}
