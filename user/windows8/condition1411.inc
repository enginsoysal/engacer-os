/* Snapshot the generation while the caller holds its lock. A wake between
 * releasing the lock and entering the kernel makes the park request stale. */
static unsigned condition_access1411(const uint64_t *condition){
 return condition&&!((uintptr_t)condition&7u)&&
        !sys8(W8_SYS_ACCESS,(uintptr_t)condition,sizeof(*condition),3,0,0);
}

static void MS f_InitializeConditionVariable(uint64_t *condition){
 if(!condition_access1411(condition))fail8("Invalid condition-variable address.");
 __atomic_store_n(condition,0,__ATOMIC_RELAXED);
}

static void condition_wake1411(uint64_t *condition,unsigned count){
 if(!condition_access1411(condition))fail8("Invalid condition-variable address.");
 __atomic_add_fetch(condition,1,__ATOMIC_RELEASE);
 sys8(W8_SYS_WAKE,(uintptr_t)condition,count,0,0,0);
}

static void MS f_WakeConditionVariable(uint64_t *condition){condition_wake1411(condition,1);}
static void MS f_WakeAllConditionVariable(uint64_t *condition){condition_wake1411(condition,UINT32_MAX);}

static int64_t condition_park1411(uint64_t *condition,uint32_t generation,unsigned timeout){
 if(!timeout)return (uint32_t)__atomic_load_n(condition,__ATOMIC_ACQUIRE)==generation?258:0;
 return (int64_t)sys8(W8_SYS_PARK,(uintptr_t)condition,generation,timeout,0,0);
}

static int condition_result1411(int64_t status){
 if(status==0)return 1;
 last8(status==258?1460:998);
 return 0;
}

static int MS f_SleepConditionVariableCS(uint64_t *condition,critical8 *section,unsigned timeout){
 if(!condition_access1411(condition)||!section||
    sys8(W8_SYS_ACCESS,(uintptr_t)section,sizeof(*section),3,0,0)||
    __atomic_load_n(&section->owner,__ATOMIC_RELAXED)!=tid142()||section->recursion!=1){
  last8(87);return 0;
 }
 uint32_t generation=(uint32_t)__atomic_load_n(condition,__ATOMIC_ACQUIRE);
 f_LeaveCriticalSection(section);
 int64_t status=condition_park1411(condition,generation,timeout);
 f_EnterCriticalSection(section);
 return condition_result1411(status);
}

static int MS f_SleepConditionVariableSRW(uint64_t *condition,uint64_t *lock,
                                          unsigned timeout,unsigned flags){
 if(!condition_access1411(condition)||!condition_access1411(lock)||condition==lock||flags&~1u){
  last8(87);return 0;
 }
 uint32_t generation=(uint32_t)__atomic_load_n(condition,__ATOMIC_ACQUIRE);
 if(flags)f_ReleaseSRWLockShared(lock);else f_ReleaseSRWLockExclusive(lock);
 int64_t status=condition_park1411(condition,generation,timeout);
 if(flags)f_AcquireSRWLockShared(lock);else f_AcquireSRWLockExclusive(lock);
 return condition_result1411(status);
}

/* NT counts signed 100 ns units. Preserve the Win32 last-error slot and
 * round fractional milliseconds up to the kernel timer granularity. */
static int32_t MS rtl_sleep_srw36(uint64_t *condition,uint64_t *lock,
                                  const int64_t *timeout,unsigned flags){
 uint64_t remaining=0;
 if(timeout){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)timeout,8,1,0,0))return (int32_t)0xc0000005u;
  int64_t limit=*timeout;
  if(limit<0)remaining=0-(uint64_t)limit;
  else{
   uint64_t now=0;f_GetSystemTimeAsFileTime(&now);
   if((uint64_t)limit>now)remaining=(uint64_t)limit-now;
  }
  remaining=remaining/10000+(remaining%10000!=0);
 }
 unsigned saved=f_GetLastError();
 for(;;){
  unsigned wait=!timeout?UINT32_MAX:remaining>=UINT32_MAX?UINT32_MAX-1:(unsigned)remaining;
  int ok=f_SleepConditionVariableSRW(condition,lock,wait,flags);
  unsigned error=f_GetLastError();last8(saved);
  if(ok)return 0;
  if(error!=1460)return (int32_t)(error==87?0xc000000du:0xc0000005u);
  if(remaining<=wait)return 258;
  remaining-=wait;
 }
}
