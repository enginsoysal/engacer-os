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

__declspec(dllimport) H GetDC(H);
__declspec(dllimport) int ReleaseDC(H,H);
__declspec(dllimport) int ChoosePixelFormat(H,const pixel_format *);
__declspec(dllimport) int SetPixelFormat(H,int,const pixel_format *);
__declspec(dllimport) H wglCreateContext(H);
__declspec(dllimport) int wglMakeCurrent(H,H);
__declspec(dllimport) int wglDeleteContext(H);
__declspec(dllimport) void glClearColor(float,float,float,float);
__declspec(dllimport) void glClear(unsigned);
__declspec(dllimport) void glReadPixels(int,int,int,int,unsigned,unsigned,void *);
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
    uint32_t sentinel=0x12345678;
    glReadPixels(3,3,2,1,0x1908,0x1401,&sentinel);
    if(glGetError()!=0x501||glGetError()||sentinel!=0x12345678)ExitProcess(87);
    if(!wglMakeCurrent(0,0)||!wglDeleteContext(first)||wglMakeCurrent(dc,first)||
       !wglMakeCurrent(dc,second))ExitProcess(88);
    read_color(0xff0000ffu);
    if(!wglMakeCurrent(0,0)||!wglDeleteContext(second)||!ReleaseDC(0,dc))ExitProcess(89);
    static const char message[]="M1413_WGL_COLOR_PASS\n";
    unsigned written=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(90);
    ExitProcess(0);
}
