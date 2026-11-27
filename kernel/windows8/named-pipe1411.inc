static int64_t named_pipe_open1411(unsigned operation,uint64_t argument){
 wpipe_named1411 request;
 if(user8(argument,&request,sizeof(request),0))return -998;
 if(!request.name[0]||request.name[255]||request.inherit||request.access>3)return -87;
 const char *owner=spaces142[active_space142]->named_owner1410;
 unsigned found=PIPE_OBJECTS147,free_slot=PIPE_OBJECTS147;
 for(unsigned i=0;i<PIPE_OBJECTS147;++i){
  const named_pipe1411 *pipe=named_pipes1411[i];
  if(!pipe){if(free_slot==PIPE_OBJECTS147)free_slot=i;continue;}
  if(pipe->server&&equal8(pipe->owner,owner)&&equal8(pipe->name,request.name)){found=i;break;}
 }
 if(operation==WPIPE_NAMED_CREATE1411){
  if(!request.access)return -87;
  if(found!=PIPE_OBJECTS147)return -5;
  if(free_slot==PIPE_OBJECTS147)return -8;
  named_pipe1411 *pipe=(void*)(uintptr_t)pipe_page147();
  if(!pipe)return -8;
  copy8(pipe->name,request.name,sizeof(pipe->name));
  copy8(pipe->owner,owner,sizeof(pipe->owner));
  pipe->access=request.access;
  named_pipes1411[free_slot]=pipe;
  uint64_t handle=pipe_reference147(active_space142,free_slot,3,request.access,0);
  if(handle)return (int64_t)handle;
  named_pipes1411[free_slot]=0;pipe_free147(pipe);pipe_trim147(active_space142);
  return -8;
 }
 if(found==PIPE_OBJECTS147)return -2;
 named_pipe1411 *pipe=named_pipes1411[found];
 if(pipe->connected||pipe->client)return -231;
 if(operation==WPIPE_NAMED_WAIT1411)return 0;
 unsigned allowed=((pipe->access&1)<<1)|((pipe->access&2)>>1);
 if(!request.access||(request.access&~allowed))return -5;
 uint64_t handle=pipe_reference147(active_space142,found,4,request.access,0);
 if(!handle){pipe_trim147(active_space142);return -8;}
 pipe->connected=1;
 pipe_refresh147();
 return (int64_t)handle;
}

static int64_t named_pipe_io1411(const pipe_cap147 *cap,unsigned operation,
                                 uint64_t buffer,uint64_t bytes,trap_frame *frame){
 named_pipe1411 *pipe=named_pipes1411[cap->object];
 if(operation==WPIPE_NAMED_CONNECT1411){
  if(cap->kind!=3||buffer||bytes)return -87;
  thread142 *thread=threads142+current142;
  if(!pipe->connected)pipe_park147(frame,cap->handle,operation);
  if(!pipe->client)return -232;
  if(thread->wait_count==operation&&thread->address==cap->handle){
   thread->wait_count=0;thread->address=0;return 0;
  }
  return -535;
 }
 if(operation==WPIPE_NAMED_DISCONNECT1411){
  if(cap->kind!=3||buffer||bytes)return -87;
  if(!pipe->connected)return -233;
  pipe->connected=0;
  memset(pipe->rings,0,sizeof(pipe->rings));
  pipe_refresh147();
  return 0;
 }
 unsigned peek=operation==WPIPE_PEEK1411,read=operation==WPIPE_READ147||peek;
 if(!read&&operation!=WPIPE_WRITE147)return -50;
 if(!(cap->access&(read?1u:2u)))return -5;
 if(!pipe->connected)return -233;
 int peer=cap->kind==3?pipe->client!=0:pipe->server!=0;
 named_ring1411 *ring=pipe->rings+((cap->kind==3)==read);
 unsigned capacity=sizeof(ring->data);
 if(read&&!ring->count&&!peer)return -109;
 if(!read&&!peer)return -109;
 if(!bytes&&!peek)return 0;
 if(!peek&&((read&&!ring->count)||(!read&&ring->count==capacity)))
  pipe_park147(frame,cap->handle,operation);
 unsigned available=read?ring->count:capacity-ring->count;
 unsigned count=!buffer&&peek?0:bytes<available?(unsigned)bytes:available;
 unsigned position=read?ring->head:(ring->head+ring->count)%capacity;
 unsigned first=capacity-position;
 if(first>count)first=count;
 if(count){
  if(!user_range8(buffer,count))return -998;
  if(read){
   if(user8(buffer,ring->data+position,first,1)||
      (count>first&&user8(buffer+first,ring->data,count-first,1)))return -998;
  }else{
   if(user8(buffer,io8,count,0))return -998;
   memcpy(ring->data+position,io8,first);
   if(count>first)memcpy(ring->data,io8+first,count-first);
  }
 }
 if(peek)return (int64_t)(((uint64_t)available<<32)|count);
 if(read){ring->head=(ring->head+count)%capacity;ring->count-=count;}
 else ring->count+=count;
 pipe_refresh147();
 return count;
}
