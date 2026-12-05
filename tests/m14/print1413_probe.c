/* Exercise the native Winspool imports without sending a printer job externally. */
#include <stdint.h>
typedef uint64_t H;
typedef struct {const uint16_t *name,*output,*datatype;} doc_info;
__declspec(dllimport) int OpenPrinterW(const uint16_t *,H *,const void *);
__declspec(dllimport) unsigned StartDocPrinterW(H,unsigned,const doc_info *);
__declspec(dllimport) int WritePrinter(H,const void *,unsigned,unsigned *);
__declspec(dllimport) int EndDocPrinter(H);
__declspec(dllimport) int AbortPrinter(H);
__declspec(dllimport) int ClosePrinter(H);
#ifdef PRINT1413_JOB_CONTROL
__declspec(dllimport) int GetJobW(H,unsigned,unsigned,void *,unsigned,unsigned *);
__declspec(dllimport) int SetJobW(H,unsigned,unsigned,const void *,unsigned);
#endif
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
void entry(void);
void *volatile print_relocation1413=&entry;
#ifdef PRINT1413_CANCEL_ACTIVE
__declspec(dllimport) H CreateThread(void *,uint64_t,unsigned (*)(void *),void *,unsigned,unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) int GetExitCodeThread(H,unsigned *);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) void Sleep(unsigned);
static unsigned end_cancelled(void *printer){
    if(EndDocPrinter((H)(uintptr_t)printer))return 1;
    return GetLastError()==995?0:2;
}
#endif

#if defined(PRINT1413_SUBMIT) || defined(PRINT1413_OBSERVE_SPOOL)
#include "sample1413.inc"
#endif
#ifdef PRINT1413_OBSERVE_SPOOL
__declspec(dllimport) void Sleep(unsigned);
#endif
#ifdef PRINT1413_JOB_CONTROL
static int job_text(const uint64_t *info,unsigned bytes,unsigned field,const uint16_t *expected){
    uintptr_t begin=(uintptr_t)info+96,end=(uintptr_t)info+bytes,at=(uintptr_t)info[field];
    if(at<begin||at>=end||at%2)return 0;
    for(;at+2<=end;at+=2,++expected){
        uint16_t actual=*(const uint16_t *)at;
        if(actual!=*expected)return 0;
        if(!actual)return 1;
    }
    return 0;
}
#endif
void entry(void){
    H printer=0;
#ifdef PRINT1413_SUBMIT
    const uint16_t *queue=L"ipps://printer.engine.test:16313/ipp/print";
#else
    const uint16_t *queue=L"ipps://printer.test:631/ipp/print";
#endif
    const doc_info doc={L"M14.13 print probe",0,L"RAW"};
    if(OpenPrinterW(L"ipp://printer.test/ipp/print",&printer,0)||GetLastError()!=1801)ExitProcess(91);
    if(!OpenPrinterW(queue,&printer,0)||!printer)ExitProcess(92);
    unsigned job=StartDocPrinterW(printer,1,&doc);
    if(!job)ExitProcess(93);
    unsigned written=1;
    if(WritePrinter(printer,"x",65537,&written)||written||GetLastError()!=1816)ExitProcess(94);
    if(!WritePrinter(printer,"not a PDF",9,&written)||written!=9)ExitProcess(95);
    if(EndDocPrinter(printer)||GetLastError()!=1804)ExitProcess(96);
    if(!AbortPrinter(printer))ExitProcess(97);
    unsigned next=StartDocPrinterW(printer,1,&doc);
    if(!next||next==job)ExitProcess(98);
#ifdef PRINT1413_SUBMIT
    if(!WritePrinter(printer,sample1413,sizeof(sample1413),&written)||written!=sizeof(sample1413))ExitProcess(99);
#ifdef PRINT1413_CANCEL_ACTIVE
    H sender=CreateThread(0,0,end_cancelled,(void *)(uintptr_t)printer,0,0);
    if(!sender)ExitProcess(109);
    Sleep(1800);
    unsigned stopped;
    if(!AbortPrinter(printer)||WaitForSingleObject(sender,8000)||
       !GetExitCodeThread(sender,&stopped)||stopped||!CloseHandle(sender))ExitProcess(110);
    if(!StartDocPrinterW(printer,1,&doc)||!WritePrinter(printer,sample1413,sizeof(sample1413),&written)||
       written!=sizeof(sample1413))ExitProcess(111);
#endif
    if(!EndDocPrinter(printer))ExitProcess(102);
#ifdef PRINT1413_JOB_CONTROL
    unsigned needed=0;
    uint64_t info[320];
    if(GetJobW(printer,next,1,0,0,&needed)||needed<=96||needed>sizeof(info)||GetLastError()!=122)ExitProcess(103);
    if(!GetJobW(printer,next,1,info,sizeof(info),&needed)||info[0]!=next||
       (uint32_t)info[7]!=0x1000||!job_text(info,needed,1,queue)||
       !job_text(info,needed,4,doc.name)||!job_text(info,needed,5,L"RAW"))ExitProcess(104);
    if(!SetJobW(printer,next,0,0,5))ExitProcess(105);
    if(GetJobW(printer,next,1,info,sizeof(info),&needed)||GetLastError()!=87)ExitProcess(106);
    const doc_info last_doc={L"Second M14.13 print probe",0,L"RAW"};
    unsigned last=StartDocPrinterW(printer,1,&last_doc);
    if(!last||last==next||!WritePrinter(printer,sample1413,sizeof(sample1413),&written)||
       written!=sizeof(sample1413)||!EndDocPrinter(printer))ExitProcess(107);
    if(!GetJobW(printer,last,1,info,sizeof(info),&needed)||info[0]!=last||
       (uint32_t)info[7]!=0x1080||!job_text(info,needed,4,last_doc.name))ExitProcess(108);
#endif
#elif defined(PRINT1413_OBSERVE_SPOOL)
    if(!WritePrinter(printer,sample1413,sizeof(sample1413),&written)||written!=sizeof(sample1413))ExitProcess(99);
    static const char staged[]="M1413_PRINT_SPOOL_STAGED\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),staged,sizeof(staged)-1,&written,0)
       ||written!=sizeof(staged)-1)ExitProcess(112);
    Sleep(3000);
    if(!AbortPrinter(printer))ExitProcess(113);
#else
    if(!WritePrinter(printer,"%PDF-1.4",8,&written)||written!=8)ExitProcess(99);
#endif
    if(!ClosePrinter(printer)||ClosePrinter(printer)||GetLastError()!=6)ExitProcess(100);
#ifdef PRINT1413_SUBMIT
    static const char message[]="M1413_PRINT_SUBMITTED_PASS\n";
#else
    static const char message[]="M1413_PRINT_SPOOL_PASS\n";
#endif
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(101);
    ExitProcess(0);
}
