static unsigned hash_file8(const char*path,uint64_t bytes,uint8_t digest[32]){
 const v6_entry*e=find8(path);if(!e||e->kind!=1||e->size!=bytes)return 13;engine_sha256_context hash;engine_sha256_init(&hash);
 for(uint64_t at=0;at<bytes;){unsigned count=bytes-at>sizeof(io8)?sizeof(io8):(unsigned)(bytes-at);if(exact8(path,at,io8,count)||!engine_sha256_update(&hash,io8,count))return 23;at+=count;}
 return engine_sha256_final(&hash,digest)?0:23;
}
