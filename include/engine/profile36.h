#ifndef ENGINE_PROFILE36_H
#define ENGINE_PROFILE36_H
/* Local compatibility identifiers are independent of grants. An interactive
 * profile is a member of local groups and has no Windows token privileges.
 * Never turn a recognized name into a grant. */
enum { PROFILE_PRIVILEGE_COUNT36=0 };
static unsigned profile_luid36(const uint16_t *name){
 static const char *const names[]={
  "SeCreateTokenPrivilege","SeAssignPrimaryTokenPrivilege","SeLockMemoryPrivilege",
  "SeIncreaseQuotaPrivilege","SeMachineAccountPrivilege","SeTcbPrivilege",
  "SeSecurityPrivilege","SeTakeOwnershipPrivilege","SeLoadDriverPrivilege",
  "SeSystemProfilePrivilege","SeSystemtimePrivilege","SeProfileSingleProcessPrivilege",
  "SeIncreaseBasePriorityPrivilege","SeCreatePagefilePrivilege","SeCreatePermanentPrivilege",
  "SeBackupPrivilege","SeRestorePrivilege","SeShutdownPrivilege","SeDebugPrivilege",
  "SeAuditPrivilege","SeSystemEnvironmentPrivilege","SeChangeNotifyPrivilege",
  "SeRemoteShutdownPrivilege","SeUndockPrivilege","SeSyncAgentPrivilege",
  "SeEnableDelegationPrivilege","SeManageVolumePrivilege","SeImpersonatePrivilege",
  "SeCreateGlobalPrivilege","SeTrustedCredManAccessPrivilege","SeRelabelPrivilege",
  "SeIncreaseWorkingSetPrivilege","SeTimeZonePrivilege","SeCreateSymbolicLinkPrivilege",
  "SeDelegateSessionUserImpersonatePrivilege"
 };
 for(unsigned i=0;i<sizeof(names)/sizeof(*names);++i){
  for(unsigned j=0;;++j){
   unsigned a=name[j],b=(unsigned char)names[i][j];
   if(a>='A'&&a<='Z')a+=32;
   if(b>='A'&&b<='Z')b+=32;
   if(a!=b)break;
   if(!a)return i+2;
  }
 }
 return 0;
}
/* AdjustTokenPrivileges may only change existing assignments. With no
 * assigned privileges the previous set is empty even for a nonempty
 * request. The caller must receive ERROR_NOT_ALL_ASSIGNED in that case. */
static unsigned profile_adjust36(unsigned access,unsigned previous,unsigned disable,
                                 unsigned count,unsigned capacity,unsigned *changed){
 if(!(access&32)||(previous&&!(access&8)))return 5;
 if(previous&&capacity<4)return 122;
 *changed=0;
 return disable||!count?0:1300;
}
#endif
