/* Map known import contracts before resolving the target provider or app DLL. */
static const char *api_set_target1411(const char *dll,const char *name){
 /* Match the contract AND the exported spelling. A provider with an
  * unrelated symbol of the same name is not a fallback. */
 if(name){
  if(equal8(name,"OpenProcessToken")&&
     (!case8(dll,"api-ms-win-core-processthreads-l1-1-0.dll")||
      !case8(dll,"api-ms-win-core-processthreads-l1-1-1.dll")))
   return "advapi32.dll";
  if(!case8(dll,"api-ms-win-security-base-l1-1-0.dll")&&
     (equal8(name,"CreateWellKnownSid")||equal8(name,"GetTokenInformation")||
      equal8(name,"InitializeAcl")||equal8(name,"AddAccessAllowedAce")||
      equal8(name,"InitializeSecurityDescriptor")||equal8(name,"SetSecurityDescriptorDacl")||
      equal8(name,"SetSecurityDescriptorGroup")||equal8(name,"SetSecurityDescriptorOwner")))
   return "advapi32.dll";
  if((!case8(dll,"api-ms-win-core-psapi-l1-1-0.dll")&&equal8(name,"K32EnumProcessModules"))||
     (!case8(dll,"api-ms-win-core-realtime-l1-1-0.dll")&&equal8(name,"QueryUnbiasedInterruptTime"))||
     (!case8(dll,"api-ms-win-core-realtime-l1-1-1.dll")&&(equal8(name,"QueryUnbiasedInterruptTimePrecise")||equal8(name,"QueryInterruptTime"))))
   return "kernel32.dll";
  if((!case8(dll,"api-ms-win-core-version-l1-1-0.dll")&&equal8(name,"VerQueryValueW"))||
     (!case8(dll,"api-ms-win-core-version-l1-1-1.dll")&&
      (equal8(name,"GetFileVersionInfoSizeW")||equal8(name,"GetFileVersionInfoW"))))
   return "version.dll";
  if((!case8(dll,"api-ms-win-core-heap-l2-1-0.dll")&&equal8(name,"LocalFree"))||
     (!case8(dll,"api-ms-win-core-errorhandling-l1-1-1.dll")&&
      (equal8(name,"AddVectoredExceptionHandler")||equal8(name,"RemoveVectoredExceptionHandler"))))
   return "kernel32.dll";
  if((!case8(dll,"api-ms-win-crt-heap-l1-1-0.dll")&&
      (equal8(name,"malloc")||equal8(name,"calloc")||equal8(name,"free")||
       equal8(name,"realloc")||equal8(name,"_callnewh")))||
     (!case8(dll,"api-ms-win-crt-string-l1-1-0.dll")&&
      (equal8(name,"strcpy_s")||equal8(name,"strncmp")||equal8(name,"tolower")||
       equal8(name,"isupper")||equal8(name,"islower")||equal8(name,"strcspn")))||
     (!case8(dll,"api-ms-win-crt-runtime-l1-1-0.dll")&&
      (equal8(name,"abort")||equal8(name,"_errno")||equal8(name,"_beginthreadex")||
       equal8(name,"_endthreadex")||equal8(name,"_initterm")||equal8(name,"_initterm_e")||
       equal8(name,"_cexit"))))
   return "msvcrt.dll";
 }
 /* Admit only the implemented exports of these additional contracts. */
 if(name&&((!case8(dll,"api-ms-win-core-string-obsolete-l1-1-0.dll")&&equal8(name,"lstrlenA"))||
           (!case8(dll,"api-ms-win-core-kernel32-legacy-l1-1-0.dll")&&equal8(name,"CreateFileMappingA"))||
           (!case8(dll,"api-ms-win-core-file-l1-2-2.dll")&&(equal8(name,"SetFileApisToOEM")||equal8(name,"SetFileApisToANSI")))))
  return "kernel32.dll";
 static const char *const crt[]={
  "api-ms-win-crt-conio-l1-1-0.dll",
  "api-ms-win-crt-convert-l1-1-0.dll",
  "api-ms-win-crt-environment-l1-1-0.dll",
  "api-ms-win-crt-filesystem-l1-1-0.dll",
  "api-ms-win-crt-heap-l1-1-0.dll",
  "api-ms-win-crt-locale-l1-1-0.dll",
  "api-ms-win-crt-math-l1-1-0.dll",
  "api-ms-win-crt-multibyte-l1-1-0.dll",
  "api-ms-win-crt-private-l1-1-0.dll",
  "api-ms-win-crt-process-l1-1-0.dll",
  "api-ms-win-crt-runtime-l1-1-0.dll",
  "api-ms-win-crt-stdio-l1-1-0.dll",
  "api-ms-win-crt-string-l1-1-0.dll",
  "api-ms-win-crt-time-l1-1-0.dll",
  "api-ms-win-crt-utility-l1-1-0.dll",
 };
 static const char *const core[]={
  "api-ms-win-core-console-l1-1-0.dll",
  "api-ms-win-core-datetime-l1-1-0.dll",
  "api-ms-win-core-debug-l1-1-0.dll",
  "api-ms-win-core-errorhandling-l1-1-0.dll",
  "api-ms-win-core-fibers-l1-1-0.dll",
  "api-ms-win-core-fibers-l1-1-1.dll",
  "api-ms-win-core-file-l1-1-0.dll",
  "api-ms-win-core-file-l1-2-0.dll",
  "api-ms-win-core-file-l2-1-0.dll",
  "api-ms-win-core-handle-l1-1-0.dll",
  "api-ms-win-core-heap-l1-1-0.dll",
  "api-ms-win-core-interlocked-l1-1-0.dll",
  "api-ms-win-core-io-l1-1-0.dll",
  "api-ms-win-core-kernel32-legacy-l1-1-1.dll",
  "api-ms-win-core-libraryloader-l1-1-0.dll",
  "api-ms-win-core-libraryloader-l1-2-0.dll",
  "api-ms-win-core-libraryloader-l1-2-1.dll",
  "api-ms-win-core-localization-l1-2-0.dll",
  "api-ms-win-core-memory-l1-1-0.dll",
  "api-ms-win-core-namedpipe-l1-1-0.dll",
  "api-ms-win-core-processenvironment-l1-1-0.dll",
  "api-ms-win-core-processthreads-l1-1-0.dll",
  "api-ms-win-core-processthreads-l1-1-1.dll",
  "api-ms-win-core-profile-l1-1-0.dll",
  "api-ms-win-core-string-l1-1-0.dll",
  "api-ms-win-core-synch-l1-1-0.dll",
  "api-ms-win-core-synch-l1-2-0.dll",
  "api-ms-win-core-sysinfo-l1-1-0.dll",
  "api-ms-win-core-sysinfo-l1-2-0.dll",
  "api-ms-win-core-timezone-l1-1-0.dll",
  "api-ms-win-core-util-l1-1-0.dll",
 };
 for(unsigned i=0;i<sizeof(crt)/sizeof(*crt);++i)
  if(!case8(dll,crt[i]))return "ucrtbase.dll";
 for(unsigned i=0;i<sizeof(core)/sizeof(*core);++i)
  if(!case8(dll,core[i]))return "kernel32.dll";
 if(!case8(dll,"api-ms-win-core-registry-l1-1-0.dll"))return "advapi32.dll";
 if(!case8(dll,"api-ms-win-core-com-l1-1-0.dll")||
    !case8(dll,"api-ms-win-core-winrt-l1-1-0.dll")||
    !case8(dll,"api-ms-win-core-winrt-string-l1-1-0.dll"))return "combase.dll";
 if(!case8(dll,"api-ms-win-core-rtlsupport-l1-1-0.dll"))return "ntdll.dll";
 return dll;
}
