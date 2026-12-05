#ifndef ENGINE_IPP_TRANSPORT1413_H
#define ENGINE_IPP_TRANSPORT1413_H

#include <engine/printing/ipp1413.h>

enum {
    IPP1413_IDLE,IPP1413_RESOLVING,IPP1413_CONNECTING,IPP1413_SENDING,
    IPP1413_RECEIVING,IPP1413_COMPLETE,IPP1413_FAILED,IPP1413_CANCELLED
};

typedef unsigned (*ipp1413_read_document)(void *,uint64_t,void *,unsigned);

unsigned ipp1413_start(uint64_t owner,const char *printer,unsigned operation,uint32_t request_id,
                       uint32_t job_id,const char *format,const char *job_name,uint64_t document_bytes,
                       ipp1413_read_document read_document,void *context);
unsigned ipp1413_status(uint64_t owner,ipp1413_reply *reply);
void ipp1413_cancel(uint64_t owner);
void ipp1413_release(uint64_t owner);
void ipp1413_pump(void);

#endif
