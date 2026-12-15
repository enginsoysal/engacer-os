#ifndef ENGINE_MSI8_DB_H
#define ENGINE_MSI8_DB_H
#include "runtime.h"
typedef struct {uint8_t *data;unsigned size;} msi8_blob;
typedef struct {char name[64];unsigned type;} msi8_column;
typedef struct {char name[64];unsigned columns,rows;msi8_column column[32];msi8_blob data;} msi8_table;
typedef unsigned (*msi8_patch_read1412)(void*);
/* Read patch streams while retaining the open MSI's relational data. */
unsigned msi8_read_patch1412(const void*,unsigned,msi8_patch_read1412,void*);
typedef unsigned (*msi8_read_source)(void *source,uint64_t offset,void *out,unsigned bytes);
void msi8_database_read(msi8_read_source,void *,unsigned);
void msi8_database(const void*,unsigned);
unsigned msi8_read_package(uint64_t offset,void *output,unsigned bytes);
/* Close caller-owned table blobs first; this invalidates borrowed strings. */
void msi8_database_close(void);
typedef struct {
 unsigned *sectors;
 unsigned count,sector_bytes,bytes;
 unsigned mini;
} msi8_stream_reader;
unsigned msi8_open_stream(const char *name,msi8_stream_reader *);
unsigned msi8_read_stream(void *,uint64_t offset,void *,unsigned bytes);
void msi8_close_stream(msi8_stream_reader *);
msi8_blob msi8_stream(const char*,unsigned);
msi8_blob msi8_base_stream1412(const char*);
msi8_blob msi8_substorage_stream1412(const char*,const char*,unsigned);
unsigned msi8_package_machine1412(unsigned *);
unsigned msi8_patch_target1412(const char *product);
unsigned msi8_patch_code1412(char code[39]);
typedef struct {char name[32];} msi8_transform1412;
/* A successful list preserves the authored order. On failure count is zero. */
unsigned msi8_patch_transforms1412(msi8_transform1412*,unsigned,unsigned*);
typedef struct {
 char original_code[39], updated_code[39], upgrade_code[39];
 unsigned original_version[3], updated_version[3];
} msi8_transform_revision1412;
unsigned msi8_read_transform_revision1412(const char*,msi8_transform_revision1412*);
typedef struct {
 const char *product,*upgrade;
 unsigned version[3],language;
} msi8_transform_target1412;
unsigned msi8_match_transform1412(const char*,const msi8_transform_target1412*,unsigned*);
unsigned msi8_patch_pair1412(const msi8_transform1412*,unsigned,const msi8_transform_target1412*,unsigned*);
typedef struct {
 uint32_t present, value[32];
 unsigned mask;
} msi8_transform_row1412;
/* Decode one record using the destination schema and transform string ID width. */
unsigned msi8_transform_row_read1412(const msi8_table*,const msi8_blob*,unsigned,
                                    unsigned*,msi8_transform_row1412*);
typedef struct {const uint8_t *data;unsigned size;} msi8_transform_text1412;
typedef unsigned (*msi8_transform_visit1412)(void*,const msi8_transform_row1412*,
                                           const msi8_transform_text1412[32],unsigned);
/* Text views are in the transform code page and valid only during the callback. */
unsigned msi8_visit_transform_table1412(const char*,const msi8_table*,
                                       msi8_transform_visit1412,void*);
unsigned msi8_transform_new_schema1412(const char*,msi8_table*);
unsigned msi8_merge_transform_row1412(msi8_table*,const msi8_transform_row1412*);
unsigned msi8_merge_transform_text1412(msi8_table*,const msi8_transform_row1412*,
                                       const msi8_transform_text1412[32],unsigned);
msi8_table msi8_table_open(const char*);
const char *msi8_string(unsigned);
const char *msi8_text(const msi8_table*,unsigned,unsigned);
int32_t msi8_integer(const msi8_table*,unsigned,unsigned);
unsigned msi8_update_shape1410(const char *,uint8_t[32]);
unsigned msi8_raw(const msi8_table*,unsigned,unsigned);
#endif
