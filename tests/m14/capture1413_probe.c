/* Run the keyboard fixture after exercising pointer capture across CPL3 processes. */
#define entry chord_entry
#include "chords146_native.c"
#undef entry

__declspec(dllimport) H SetCapture(H);
__declspec(dllimport) H GetCapture(void);
__declspec(dllimport) int ReleaseCapture(void);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) const W *GetCommandLineW(void);
__declspec(dllimport) int CreateProcessW(const W *,W *,void *,void *,int,unsigned,
                                        void *,const W *,void *,void *);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) int GetExitCodeProcess(H,unsigned *);
__declspec(dllimport) int CloseHandle(H);

static I capture_window(H window,unsigned message,H wp,I lp){
    return DefWindowProcW(window,message,wp,lp);
}

void entry(void){
    const W *line=GetCommandLineW();
    unsigned length=0;
    while(line[length])++length;
    if(length&&line[length-1]=='!'){
        check(!GetCapture(),"child read another process capture");
        check(!ReleaseCapture()&&GetLastError()==5,"child released another process capture");
        ExitProcess(0);
    }
    CLASS cls={0};
    cls.proc=capture_window;
    cls.name=L"Capture1413";
    check(RegisterClassW(&cls)!=0,"capture class");
    H window=CreateWindowExW(0,cls.name,L"Pointer capture before child",0x10cf0000,
                             180,100,560,360,0,0,0,0);
    check(window!=0,"capture window");
    SetCapture(window);
    check(GetCapture()==window,"parent capture");

    H startup[13]={104};
    struct {H process,thread;unsigned pid,tid;} child={0};
    W command[]=L"\"C:\\Program Files\\7-Zip\\CaptureChild1413.exe\" !";
    check(CreateProcessW(0,command,0,0,0,0x08000000,0,0,startup,&child),"create capture child");
    check(WaitForSingleObject(child.process,10000)==0,"wait capture child");
    unsigned code=1;
    check(GetExitCodeProcess(child.process,&code)&&!code,"capture child result");
    check(CloseHandle(child.thread)&&CloseHandle(child.process),"close child handles");
    check(GetCapture()==window&&ReleaseCapture()&&!GetCapture(),"parent retained and released capture");
    check(DestroyWindow(window),"destroy capture window");
    say("M1413_CAPTURE_OWNER_PASS\n");
    chord_entry();
}
