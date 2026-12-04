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
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
void entry(void);
void *volatile print_relocation1413=&entry;

void entry(void){
    H printer=0;
    const uint16_t *queue=L"ipps://printer.test:631/ipp/print";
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
    if(!WritePrinter(printer,"%PDF-1.4",8,&written)||written!=8)ExitProcess(99);
    if(!ClosePrinter(printer)||ClosePrinter(printer)||GetLastError()!=6)ExitProcess(100);
    static const char message[]="M1413_PRINT_SPOOL_PASS\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(101);
    ExitProcess(0);
}
