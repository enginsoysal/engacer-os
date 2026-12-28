typedef W *(__stdcall *Wide)(const W*);
typedef W *(__stdcall *Length)(const void*,U);
typedef U (__stdcall *Size)(W*);
typedef void (__stdcall *Free)(W*);
static void measure(H dll,U *r){
 static const W text[]={0x2665,0xd83d,0xde80,0,0x6f22,0xffff,0};
 static const W empty[]={0};
 static const B bytes[]={0x81,0,0xff,0x24,0x2a};
 Wide wide=(Wide)GetProcAddress(dll,"SysAllocString");
 Length len=(Length)GetProcAddress(dll,"SysAllocStringLen");
 Length blen=(Length)GetProcAddress(dll,"SysAllocStringByteLen");
 Size units=(Size)GetProcAddress(dll,"SysStringLen");
 Size size=(Size)GetProcAddress(dll,"SysStringByteLen");
 Free release=(Free)GetProcAddress(dll,"SysFreeString");
 r[0]=wide&&len&&blen&&units&&size&&release;
 if(!r[0])return;
 r[1]=(H)wide==GetProcAddress(dll,(const char*)2);
 r[2]=(H)len==GetProcAddress(dll,(const char*)4);
 r[3]=(H)blen==GetProcAddress(dll,(const char*)150);
 r[4]=(H)units==GetProcAddress(dll,(const char*)7);
 r[5]=(H)size==GetProcAddress(dll,(const char*)149);
 r[6]=(H)release==GetProcAddress(dll,(const char*)6);
 r[7]=units(0);r[8]=size(0);
 release(0);
 W *p[8];
 p[0]=wide(text);
 p[1]=len(text,6);
 p[2]=blen(bytes,5);
 p[3]=wide(empty);
 p[4]=wide(0);
 p[5]=len(0,0);
 p[6]=blen(0,0);
 p[7]=len(0,7);
 if(p[7])for(U i=0;i<7;i++)p[7][i]=(W)(0x0a51+i);
 for(U i=0;i<8;i++){
   U *s=r+10+12*i;
   if(!p[i])continue;
   s[0]=1;s[1]=units(p[i]);s[2]=size(p[i]);
   B *raw=(B*)p[i];
   for(U j=0;j<4;j++)((B*)(s+3))[j]=raw[(int)j-4];
   U n=s[2];if(n>14)continue;
   for(U j=0;j<n+2;j++)((B*)(s+4))[j]=raw[j];
   for(U j=0;j<i;j++)if(p[i]==p[j])s[8]++;
 }
 for(U i=0;i<8;i++)release(p[i]);
 r[9]=1;
}

