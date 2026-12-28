using System;
using System.Runtime.InteropServices;
public static class CrtReference {
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr GetModuleHandleW(string name);
 [DllImport("kernel32.dll",ExactSpelling=true)] public static extern IntPtr GetProcAddress(IntPtr m,string name);
 public static void Main(){
  var m=GetModuleHandleW("msvcrt.dll");
  if(m==IntPtr.Zero) throw new Exception("CRT not present");
  Console.Write("{\"bits\":"+8*IntPtr.Size);
  foreach(var n in new[]{"_commode","_fmode","__p__commode","__p__fmode"}){
    var p=GetProcAddress(m,n);
    Console.Write(",\""+n+"\":");
    if(n.StartsWith("__p_"))Console.Write(p==IntPtr.Zero?"false":"true");
    else if(p==IntPtr.Zero)throw new Exception("missing CRT data");
    else Console.Write(Marshal.ReadInt32(p));
  }
  Console.WriteLine("}");
 }
}
