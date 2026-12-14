#ifndef ENGINE_DESKTOP_ACCOUNT_PASSWORD_H
#define ENGINE_DESKTOP_ACCOUNT_PASSWORD_H

#include <bearssl.h>

#define ACCOUNT_PASSWORD_MAX 128u
#define ACCOUNT_PASSWORD_MIN 15u
#define ACCOUNT_PASSWORD_ROUNDS 600000u
#define ACCOUNT_PASSWORD_MAGIC UINT32_C(0x32575045)

typedef struct {
    uint32_t magic, version, rounds;
    uint8_t salt[16];
    uint8_t verifier[32];
} account_password_record;

_Static_assert(sizeof(account_password_record)==60, "stable account password record");

static inline void account_password_wipe(void *data,size_t bytes) {
    volatile uint8_t *p=data;
    while(bytes--) *p++=0;
}

static inline unsigned account_password_equal(const uint8_t *left,const uint8_t *right,unsigned bytes) {
    uint8_t difference=0;
    for(unsigned i=0;i<bytes;++i) difference|=left[i]^right[i];
    return !difference;
}

static inline unsigned account_password_record_valid(const account_password_record *record) {
    return record->magic==ACCOUNT_PASSWORD_MAGIC && record->version==1 &&
           record->rounds==ACCOUNT_PASSWORD_ROUNDS;
}

static inline void account_password_derive(const void *password,unsigned bytes,
                                           const uint8_t salt[16],uint8_t verifier[32]) {
    const uint8_t block[4]={0,0,0,1};
    br_hmac_key_context key;
    br_hmac_context mac;
    uint8_t u[32];
    br_hmac_key_init(&key,&br_sha256_vtable,password,bytes);
    br_hmac_init(&mac,&key,sizeof(u));
    br_hmac_update(&mac,salt,16);
    br_hmac_update(&mac,block,sizeof(block));
    (void)br_hmac_out(&mac,u);
    for(unsigned j=0;j<sizeof(u);++j) verifier[j]=u[j];
    for(unsigned i=1;i<ACCOUNT_PASSWORD_ROUNDS;++i){
        br_hmac_init(&mac,&key,sizeof(u));
        br_hmac_update(&mac,u,sizeof(u));
        (void)br_hmac_out(&mac,u);
        for(unsigned j=0;j<sizeof(u);++j) verifier[j]^=u[j];
    }
    account_password_wipe(u,sizeof(u));
    account_password_wipe(&mac,sizeof(mac));
    account_password_wipe(&key,sizeof(key));
}

static inline unsigned account_password_verify(const account_password_record *record,
                                               const void *password,unsigned bytes) {
    if(!account_password_record_valid(record) || bytes<ACCOUNT_PASSWORD_MIN ||
       bytes>ACCOUNT_PASSWORD_MAX) return 0;
    uint8_t actual[32];
    account_password_derive(password,bytes,record->salt,actual);
    unsigned matched=account_password_equal(actual,record->verifier,sizeof(actual));
    account_password_wipe(actual,sizeof(actual));
    return matched;
}

#endif
