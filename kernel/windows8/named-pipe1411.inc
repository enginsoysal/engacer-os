static int64_t named_pipe_open1411(unsigned operation,uint64_t argument){
 wpipe_named1411 request;
 if(user8(argument,&request,sizeof(request),0))return -998;
 unsigned creating=operation==WPIPE_NAMED_CREATE1411;
 if(!request.name[0]||request.name[255]||request.inherit||request.access>3||
    (creating?(!request.instances||request.instances>255||request.first>1||request.overlapped>1||
               (request.mode!=0&&request.mode!=4&&request.mode!=6)):
              (request.instances||request.first||request.mode||request.overlapped)))return -87;
 const char *owner=spaces142[active_space142]->named_owner1410;
 unsigned found=PIPE_OBJECTS147,free_slot=PIPE_OBJECTS147,matching=0;
 for(unsigned i=0;i<PIPE_OBJECTS147;++i){
  const named_pipe1411 *pipe=named_pipes1411[i];
  if(!pipe){if(free_slot==PIPE_OBJECTS147)free_slot=i;continue;}
  if(!pipe->server||!equal8(pipe->owner,owner)||!equal8(pipe->name,request.name))continue;
  ++matching;
  if(creating){
   if(request.first||pipe->max_instances!=request.instances||
      pipe->access!=request.access||pipe->message!=((request.mode&4)!=0))return -5;
  }else if(found==PIPE_OBJECTS147&&!pipe->connected&&!pipe->client)found=i;
 }
 if(creating){
  if(!request.access)return -87;
  if(matching>=request.instances)return -231;
  if(free_slot==PIPE_OBJECTS147)return -8;
  named_pipe1411 *pipe=(void*)(uintptr_t)pipe_page147();
  if(!pipe)return -8;
  copy8(pipe->name,request.name,sizeof(pipe->name));
  copy8(pipe->owner,owner,sizeof(pipe->owner));
  pipe->server_pid36=input8.process_id;
  pipe->access=request.access;
  pipe->max_instances=request.instances;
  pipe->overlapped=request.overlapped;
  pipe->message=(request.mode&4)!=0;
  named_pipes1411[free_slot]=pipe;
  uint64_t handle=pipe_reference147(active_space142,free_slot,3,request.access,0);
  if(handle){
   pipe_find147(active_space142,handle)->message_read=(request.mode&2)!=0;
   return (int64_t)handle;
  }
  named_pipes1411[free_slot]=0;pipe_free147(pipe);pipe_trim147(active_space142);
  return -8;
 }
 if(found==PIPE_OBJECTS147)return matching?-231:-2;
 named_pipe1411 *pipe=named_pipes1411[found];
 if(operation==WPIPE_NAMED_WAIT1411)return 0;
 unsigned allowed=((pipe->access&1)<<1)|((pipe->access&2)>>1);
 if(!request.access||(request.access&~allowed))return -5;
 uint64_t handle=pipe_reference147(active_space142,found,4,request.access,0);
 if(!handle){pipe_trim147(active_space142);return -8;}
 pipe->connected=1;
 pipe_complete_connect1411(pipe,0);
 pipe_refresh147();
 return (int64_t)handle;
}

static int64_t named_pipe_io1411(pipe_cap147 *cap,unsigned operation,
                                 uint64_t buffer,uint64_t bytes,trap_frame *frame){
 named_pipe1411 *pipe=named_pipes1411[cap->object];
 if(operation==WPIPE_NAMED_SERVER_PID36){
  if(buffer||bytes)return -87;
  if(!pipe->server||!pipe->connected)return -233;
  return (int64_t)pipe->server_pid36;
 }
 if(operation==WPIPE_NAMED_MODE1411){
  if(bytes||(buffer!=0&&buffer!=2)||(!pipe->message&&buffer))return -87;
  cap->message_read=buffer!=0;
  return 0;
 }
 if(operation==WPIPE_NAMED_TRANSACTION_CHECK1411){
  if(!pipe->message||!cap->message_read||pipe->access!=3||cap->access!=3)return -87;
  return pipe->connected?0:-233;
 }
 if(operation==WPIPE_NAMED_CANCEL1411){
  if(cap->kind!=3||bytes>1)return -87;
  if(pipe->connect_space!=active_space142||
     (bytes&&pipe->connect_thread36!=thread_token142(current142)))return -1168;
  if(!pipe->connect_request||(buffer&&buffer!=pipe->connect_request))return -1168;
  pipe_complete_connect1411(pipe,995);
  return 0;
 }
 if(operation==WPIPE_NAMED_CONNECT1411){
  if(cap->kind!=3||bytes||(!buffer)!=(!pipe->overlapped))return -87;
  if(buffer){
   if(pipe->connected)return pipe->client?-535:-232;
   if(pipe->connect_request)return -87;
   wpipe_overlapped1411 request;
   if(user8(buffer,&request,sizeof(request),0))return -998;
   uint64_t event=request.event&~UINT64_C(1);
   if(event){
    int64_t status=operate_sync142(event,2,0,0);
    if(status<0)return status;
   }
   uint64_t pending[2]={0x103,0};
   if(user8(buffer,pending,sizeof(pending),1))return -998;
   pipe->connect_space=active_space142;
   pipe->connect_request=buffer;
   pipe->connect_thread36=thread_token142(current142);
   pipe->connect_event=event;
   return -997;
  }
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
 if(pipe->message){
  if(!read){
   if(bytes>capacity-2)return -87;
   if(capacity-ring->count<bytes+2)
    pipe_park147(frame,cap->handle,WPIPE_NAMED_MESSAGE_WRITE1411);
   if(user8(buffer,io8,bytes,0))return -998;
   unsigned at=(ring->head+ring->count)%capacity;
   ring->data[at]=(uint8_t)bytes;
   ring->data[(at+1)%capacity]=(uint8_t)(bytes>>8);
   for(unsigned i=0;i<bytes;++i)ring->data[(at+2+i)%capacity]=io8[i];
   ring->count+=(unsigned)bytes+2;
   ring->payload+=(unsigned)bytes;
   pipe_refresh147();
   return (int64_t)bytes;
  }
  if(!ring->count){
   if(peek)return 0;
   pipe_park147(frame,cap->handle,operation);
  }
  unsigned head=ring->head;
  unsigned message=ring->data[head]|((unsigned)ring->data[(head+1)%capacity]<<8);
  unsigned remaining=ring->count,count=0,left;
  do{
   unsigned limit=!buffer&&peek?0:bytes-count;
   unsigned take=limit<message?limit:message;
   for(unsigned i=0;i<take;++i)io8[count+i]=ring->data[(head+2+i)%capacity];
   count+=take;
   left=message-take;
   head=(head+take)%capacity;
   remaining-=take;
   if(left)break;
   head=(head+2)%capacity;
   remaining-=2;
   if(peek||cap->message_read||!remaining||count==bytes)break;
   message=ring->data[head]|((unsigned)ring->data[(head+1)%capacity]<<8);
  }while(1);
  if(count&&user8(buffer,io8,count,1))return -998;
  if(peek)return (int64_t)(((uint64_t)left<<48)|((uint64_t)ring->payload<<32)|count);
  if(left){
   ring->data[head]=(uint8_t)left;
   ring->data[(head+1)%capacity]=(uint8_t)(left>>8);
  }
  ring->payload-=count;
  ring->count=remaining;
  ring->head=head;
  pipe_refresh147();
  return (int64_t)(((uint64_t)(cap->message_read&&left)<<32)|count);
 }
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
