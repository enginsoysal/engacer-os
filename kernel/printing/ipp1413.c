/* IPP/1.1 wire encoding, RFC 8010 section 3 and RFC 8011 sections 4.2 and 4.3. */
#include <engine/printing/ipp1413.h>

typedef struct {uint8_t *data;unsigned capacity,used;} ipp_writer;

static void put16(uint8_t *out,unsigned value){out[0]=(uint8_t)(value>>8);out[1]=(uint8_t)value;}
static void put32(uint8_t *out,uint32_t value){put16(out,value>>16);put16(out+2,value&65535);}
static unsigned get16(const uint8_t *in){return (unsigned)in[0]<<8|in[1];}
static uint32_t get32(const uint8_t *in){return (uint32_t)get16(in)<<16|get16(in+2);}

static unsigned text_length(const char *text,unsigned limit){
    if(!text)return 0;
    for(unsigned n=0;n<=limit;++n){
        unsigned c=(uint8_t)text[n];
        if(!c)return n;
        if(c<32||c>=127)return 0;
    }
    return 0;
}

static unsigned attribute(ipp_writer *writer,uint8_t tag,const char *name,
                          const void *value,unsigned size){
    unsigned name_size=text_length(name,255);
    if(!name_size||!size||size>65535||writer->capacity-writer->used<5+name_size+size)return 0;
    uint8_t *out=writer->data+writer->used;
    out[0]=tag;
    put16(out+1,name_size);
    for(unsigned i=0;i<name_size;++i)out[3+i]=(uint8_t)name[i];
    put16(out+3+name_size,size);
    const uint8_t *bytes=value;
    for(unsigned i=0;i<size;++i)out[5+name_size+i]=bytes[i];
    writer->used+=5+name_size+size;
    return 1;
}

unsigned ipp1413_request(uint8_t *out,unsigned capacity,unsigned operation,uint32_t request_id,
                         const char *printer,uint32_t job_id,const char *format,const char *job_name){
    unsigned uri_size=text_length(printer,1023);
    unsigned print=operation==IPP1413_PRINT_JOB;
    if(!out||capacity<10||!request_id||request_id>0x7fffffffu||uri_size<7)return 0;
    if(printer[0]!='i'||printer[1]!='p'||printer[2]!='p')return 0;
    unsigned scheme=printer[3]=='s'?4:3;
    if(printer[scheme]!=':'||printer[scheme+1]!='/'||printer[scheme+2]!='/'||uri_size<=scheme+3)return 0;
    if(!print&&operation!=IPP1413_GET_JOB_ATTRIBUTES&&operation!=IPP1413_CANCEL_JOB)return 0;
    if(print?job_id!=0:(!job_id||job_id>0x7fffffffu||format||job_name))return 0;
    out[0]=out[1]=1;
    put16(out+2,operation);
    put32(out+4,request_id);
    out[8]=1;
    ipp_writer writer={out,capacity-1,9};
    if(!attribute(&writer,0x47,"attributes-charset","utf-8",5)||
       !attribute(&writer,0x48,"attributes-natural-language","en",2)||
       !attribute(&writer,0x45,"printer-uri",printer,uri_size))return 0;
    if(print){
        if(job_name&&*job_name){
            unsigned bytes=0;
            while(bytes<256&&job_name[bytes])++bytes;
            if(bytes>255||!attribute(&writer,0x42,"job-name",job_name,bytes))return 0;
        }
        if(!attribute(&writer,0x49,"document-format",format,text_length(format,255)))return 0;
    }else{
        uint8_t integer[4];
        put32(integer,job_id);
        if(!attribute(&writer,0x21,"job-id",integer,sizeof(integer)))return 0;
    }
    out[writer.used]=3;
    return writer.used+1;
}

static unsigned name_is(const uint8_t *name,unsigned length,const char *expected){
    unsigned size=text_length(expected,255);
    if(size!=length)return 0;
    for(unsigned i=0;i<length;++i)if(name[i]!=(uint8_t)expected[i])return 0;
    return 1;
}

unsigned ipp1413_response(const uint8_t *data,unsigned length,uint32_t request_id,ipp1413_reply *reply){
    if(!data||!reply||length<10||length>65536||!request_id||get32(data+4)!=request_id)return 0;
    if((data[0]!=1&&data[0]!=2)||data[8]!=1)return 0;
    ipp1413_reply parsed={0,0,(uint16_t)get16(data+2)};
    unsigned group=1,previous_name=0;
    for(unsigned at=9;at<length;){
        unsigned tag=data[at++];
        if(tag==3){
            if(at!=length)return 0;
            *reply=parsed;
            return 1;
        }
        if(tag<0x10){
            if(!tag)return 0;
            group=tag;
            previous_name=0;
            continue;
        }
        if(tag==0x7f||length-at<2)return 0;
        unsigned name_size=get16(data+at);
        at+=2;
        if(name_size>length-at||(!name_size&&!previous_name))return 0;
        const uint8_t *name=data+at;
        previous_name|=name_size;
        at+=name_size;
        if(length-at<2)return 0;
        unsigned value_size=get16(data+at);
        at+=2;
        if(value_size>length-at)return 0;
        if(group==2&&name_is(name,name_size,"job-id")){
            if(tag!=0x21||value_size!=4||parsed.job_id)return 0;
            parsed.job_id=get32(data+at);
            if(!parsed.job_id||parsed.job_id>0x7fffffffu)return 0;
        }else if(group==2&&name_is(name,name_size,"job-state")){
            if(tag!=0x23||value_size!=4||parsed.job_state)return 0;
            parsed.job_state=get32(data+at);
            if(parsed.job_state<3||parsed.job_state>9)return 0;
        }
        at+=value_size;
    }
    return 0;
}
