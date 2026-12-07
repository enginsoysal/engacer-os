#ifndef ENGINE_WINDOWS_VERSION_PROFILE148_H
#define ENGINE_WINDOWS_VERSION_PROFILE148_H

/* The Windows compatibility profile exposed to foreign applications and drivers. */
enum {
 windows_major148=6,windows_minor148=1,windows_build148=7601,
 windows_platform148=2,windows_product148=1
};

static void version_profile148(void *data,unsigned bytes,unsigned extended_size){
 uint32_t *fields=data;
 memset((uint8_t*)data+4,0,bytes-4);
 fields[1]=windows_major148;
 fields[2]=windows_minor148;
 fields[3]=windows_build148;
 fields[4]=windows_platform148;
 if(bytes==extended_size)((uint8_t*)data)[extended_size-2]=windows_product148;
}

#endif
