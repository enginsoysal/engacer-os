#ifndef ENGINE_IPP1413_H
#define ENGINE_IPP1413_H

#include <stdint.h>

enum {
    IPP1413_PRINT_JOB=2,
    IPP1413_CANCEL_JOB=8,
    IPP1413_GET_JOB_ATTRIBUTES=9
};

typedef struct {
    uint32_t job_id,job_state;
    uint16_t status_code;
} ipp1413_reply;

/* Returns the encoded prefix length. Append document bytes only for Print-Job. */
unsigned ipp1413_request(uint8_t *out,unsigned capacity,unsigned operation,uint32_t request_id,
                         const char *printer,uint32_t job_id,const char *format,const char *job_name);
/* Reads a complete IPP response body, independently of HTTP status. */
unsigned ipp1413_response(const uint8_t *data,unsigned length,uint32_t request_id,ipp1413_reply *reply);

#endif
