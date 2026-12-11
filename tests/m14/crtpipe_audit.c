#include <stdint.h>
typedef void *handle;
typedef struct crt_file crt_file;
__declspec(dllimport) crt_file *__iob_func(void);
__declspec(dllimport) int fgetc(crt_file *);
__declspec(dllimport) int CreatePipe(handle *,handle *,void *,unsigned);
__declspec(dllimport) int WriteFile(handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) int CloseHandle(handle);
__declspec(dllimport) int SetStdHandle(int,handle);
__declspec(dllimport) handle GetStdHandle(int);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
static int (*volatile read_byte)(crt_file *) = fgetc;
void entry(void){
 unsigned char bytes[]={0,255,128,17,93};
 handle reader,writer;
 unsigned done;
 if(!CreatePipe(&reader,&writer,0,4096))ExitProcess(10);
 if(!WriteFile(writer,bytes,sizeof(bytes),&done,0)||done!=sizeof(bytes))ExitProcess(11);
 if(!CloseHandle(writer)||!SetStdHandle(-10,reader))ExitProcess(12);
 crt_file *stream=__iob_func();
 for(unsigned i=0;i<sizeof(bytes);++i)if(read_byte(stream)!=bytes[i])ExitProcess(20+i);
 if(read_byte(stream)!=-1||read_byte(stream)!=-1)ExitProcess(30);
 static const char message[]="CRT_PIPE_BYTES_AND_EOF_OK\n";
 if(!WriteFile(GetStdHandle(-11),message,sizeof(message)-1,&done,0)||done!=sizeof(message)-1)ExitProcess(31);
 ExitProcess(0);
}
