#include <stdint.h>

typedef uint64_t H;
int _fltused=0;
typedef struct {
    uint16_t size,version;
    uint32_t flags;
    uint8_t pixel_type,color_bits,reserved[18];
    uint32_t masks[3];
} pixel_format;
_Static_assert(sizeof(pixel_format)==40,"Win64 PIXELFORMATDESCRIPTOR size");

typedef intptr_t (*window_proc)(H,unsigned,H,intptr_t);
typedef struct {
    unsigned style;
    window_proc proc;
    int class_extra,window_extra;
    H instance,icon,cursor,background;
    const uint16_t *menu,*name;
} window_class;
__declspec(dllimport) unsigned RegisterClassW(const window_class *);
__declspec(dllimport) H CreateWindowExW(unsigned,const uint16_t *,const uint16_t *,unsigned,
                                       int,int,int,int,H,H,H,void *);
__declspec(dllimport) int DestroyWindow(H);
__declspec(dllimport) int GetClientRect(H,int *);
__declspec(dllimport) int MoveWindow(H,int,int,int,int,int);
__declspec(dllimport) int UpdateWindow(H);
__declspec(dllimport) intptr_t DefWindowProcW(H,unsigned,H,intptr_t);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) int SwapBuffers(H);
__declspec(dllimport) H GetDC(H);
__declspec(dllimport) int ReleaseDC(H,H);
__declspec(dllimport) int ChoosePixelFormat(H,const pixel_format *);
__declspec(dllimport) int SetPixelFormat(H,int,const pixel_format *);
__declspec(dllimport) H wglCreateContext(H);
__declspec(dllimport) int wglMakeCurrent(H,H);
__declspec(dllimport) int wglDeleteContext(H);
__declspec(dllimport) void glClearColor(float,float,float,float);
__declspec(dllimport) void glClear(unsigned);
__declspec(dllimport) void glScissor(int,int,int,int);
__declspec(dllimport) void glEnable(unsigned);
__declspec(dllimport) void glDisable(unsigned);
__declspec(dllimport) void glReadPixels(int,int,int,int,unsigned,unsigned,void *);
__declspec(dllimport) int EngacerGpuDeleteContext(H);
__declspec(dllimport) unsigned glGetError(void);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
void entry(void);
void *volatile relocation1413=&entry;

static void read_color(uint32_t color){
    uint32_t pixels[16];
    glReadPixels(0,0,4,4,0x1908,0x1401,pixels);
    if(glGetError())ExitProcess(81);
    for(unsigned i=0;i<16;++i)if(pixels[i]!=color)ExitProcess(82);
}

static unsigned paint_calls;
static intptr_t render_window(H window,unsigned message,H param,intptr_t long_param){
    if(message==0x000f)++paint_calls;
    return DefWindowProcW(window,message,param,long_param);
}

static void present_color(void){
    static const uint16_t name[]=L"Wgl1413";
    const window_class cls={.proc=render_window,.name=name};
    const pixel_format format={.size=sizeof(format),.version=1,.flags=0x25,.color_bits=32};
    if(!RegisterClassW(&cls))ExitProcess(91);
    H window=CreateWindowExW(0,name,L"VirGL presentation",0x10cf0000,180,120,360,240,0,0,0,0);
    if(!window||!UpdateWindow(window))ExitProcess(106);
    unsigned paints=paint_calls;
    if(!MoveWindow(window,180,120,350,230,0)||paint_calls!=paints||
       !UpdateWindow(window)||paint_calls!=paints)ExitProcess(107);
    if(!MoveWindow(window,180,120,360,240,1)||paint_calls!=paints+1)ExitProcess(108);
    H dc=GetDC(window);
    int index=dc?ChoosePixelFormat(dc,&format):0;
    if(index!=2||!SetPixelFormat(dc,index,&format))ExitProcess(92);
    H other_dc=GetDC(window);
    if(!other_dc||SetPixelFormat(other_dc,index,&format)||!ReleaseDC(window,dc))
        ExitProcess(109);
    dc=other_dc;
    H context=wglCreateContext(dc);
    int client[4];
    if(!context||!GetClientRect(window,client)||client[2]<300||client[3]<160)ExitProcess(93);
    const pixel_format offscreen={.size=sizeof(offscreen),.version=1,.flags=0x20,.color_bits=32};
    H second_dc=GetDC(0);
    if(!second_dc||!SetPixelFormat(second_dc,1,&offscreen))ExitProcess(98);
    H second=wglCreateContext(second_dc);
    if(!second||!wglMakeCurrent(second_dc,second))ExitProcess(99);
    glClearColor(0,1.0f,0,1.0f);
    glClear(0x4000);
    int enlarged[4];
    if(!wglMakeCurrent(dc,context))ExitProcess(93);
    for(unsigned frame=0;frame<12;++frame){
        if(frame==5&&(!MoveWindow(window,180,120,420,280,1)||!GetClientRect(window,enlarged)))
            ExitProcess(100);
        if(frame==10&&(!MoveWindow(window,180,120,400,260,1)||!GetClientRect(window,client)||
           enlarged[2]<=client[2]||enlarged[3]<=client[3]))ExitProcess(101);
        if(frame==5||frame==10){
            const int *bounds=frame==5?enlarged:client;
            uint32_t initial=0xffffffffu;
            glReadPixels(bounds[2]-1,bounds[3]-1,1,1,0x1908,0x1401,&initial);
            if(glGetError()||initial)ExitProcess(106);
        }
        glClearColor(frame==11?0.5f:0.0f,0.25f,1.0f,1.0f);
        glClear(0x4000);
        if(glGetError()||!SwapBuffers(dc))ExitProcess(94);
        if(frame==5){
            uint32_t far=0;
            glReadPixels(enlarged[2]-1,enlarged[3]-1,1,1,0x1908,0x1401,&far);
            if(glGetError()||far!=0xffff4000u)ExitProcess(102);
        }
    }
    if(!wglMakeCurrent(second_dc,second))ExitProcess(103);
    read_color(0xff00ff00u);
    if(!wglDeleteContext(second)||!ReleaseDC(0,second_dc)||!wglMakeCurrent(dc,context))
        ExitProcess(104);
    uint32_t corner=0;
    glReadPixels(client[2]-1,client[3]-1,1,1,0x1908,0x1401,&corner);
    if(glGetError()||corner!=0xffff4080u)ExitProcess(97);
    glReadPixels(enlarged[2]-1,enlarged[3]-1,1,1,0x1908,0x1401,&corner);
    if(glGetError()!=0x501||corner!=0xffff4080u)ExitProcess(105);
    static const char presented[]="M1413_WGL_FRAME_PRESENTED\n";
    unsigned bytes;
    if(!WriteFile(GetStdHandle((unsigned)-11),presented,sizeof(presented)-1,&bytes,0))ExitProcess(95);
    Sleep(2500);
    if(!wglMakeCurrent(0,0)||!wglDeleteContext(context)||!ReleaseDC(window,dc)||!DestroyWindow(window))
        ExitProcess(96);
}

void entry(void){
    H dc=GetDC(0);
    pixel_format format={.size=sizeof(format),.version=1,.flags=0x20,.color_bits=32};
    if(!dc||wglCreateContext(dc)||ChoosePixelFormat(dc,&format)!=1||!SetPixelFormat(dc,1,&format))
        ExitProcess(83);
    H first=wglCreateContext(dc),second=wglCreateContext(dc);
    if(!first||!second||first==second||!wglMakeCurrent(dc,first))ExitProcess(84);
    glClearColor(0.5f,0.25f,1.0f,1.0f);
    glClear(0x4000);
    read_color(0xffff4080u);
    if(!wglMakeCurrent(dc,second))ExitProcess(85);
    glClearColor(1.0f,0.0f,0.0f,1.0f);
    glClear(0x4000);
    read_color(0xff0000ffu);
    if(!wglMakeCurrent(dc,first))ExitProcess(86);
    read_color(0xffff4080u);
    glScissor(-1,1,3,1);
    glEnable(0x0c11);
    glClearColor(0,1.0f,0,1.0f);
    glClear(0x4000);
    uint32_t pixels[16];
    glReadPixels(0,0,4,4,0x1908,0x1401,pixels);
    if(glGetError())ExitProcess(91);
    for(unsigned i=0;i<16;++i){
        uint32_t expected=(i==4||i==5)?0xff00ff00u:0xffff4080u;
        if(pixels[i]!=expected)ExitProcess(92);
    }
    glScissor(0,0,-1,1);
    if(glGetError()!=0x501)ExitProcess(93);
    glDisable(0x0c11);
    glClearColor(0.5f,0.25f,1.0f,1.0f);
    glClear(0x4000);
    read_color(0xffff4080u);
    uint32_t sentinel=0x12345678;
    glReadPixels(3,3,2,1,0x1908,0x1401,&sentinel);
    if(glGetError()!=0x501||glGetError()||sentinel!=0x12345678)ExitProcess(87);
    if(!wglMakeCurrent(0,0)||!wglDeleteContext(first)||wglMakeCurrent(dc,first)||
       !wglMakeCurrent(dc,second))ExitProcess(88);
    read_color(0xff0000ffu);
    if(!wglMakeCurrent(0,0)||!EngacerGpuDeleteContext(second)||
       !wglDeleteContext(second)||wglMakeCurrent(dc,second))ExitProcess(89);
    H recreated=wglCreateContext(dc);
    H peer=wglCreateContext(dc);
    if(!recreated||!peer||recreated==second||!wglMakeCurrent(dc,recreated))ExitProcess(110);
    glClearColor(0,1.0f,0,1.0f);
    glClear(0x4000);
    read_color(0xff00ff00u);
    if(!wglMakeCurrent(0,0)||!wglDeleteContext(recreated)||!wglDeleteContext(peer)||
       !ReleaseDC(0,dc))ExitProcess(111);
    static const char recovery[]="M1413_WGL_RECREATED\n";
    unsigned recovered;
    if(!WriteFile(GetStdHandle((unsigned)-11),recovery,sizeof(recovery)-1,&recovered,0)||
       recovered!=sizeof(recovery)-1)ExitProcess(112);
    present_color();
    static const char message[]="M1413_WGL_COLOR_PASS\n";
    unsigned written=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(90);
    ExitProcess(0);
}
