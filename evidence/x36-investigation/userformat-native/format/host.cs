using System;
using System.Runtime.InteropServices;
public static class HostUser32Reference {
[DllImport("user32.dll", ExactSpelling=true)] public static extern IntPtr CharNextW(IntPtr p);
[DllImport("user32.dll", ExactSpelling=true)] public static extern IntPtr CharPrevW(IntPtr start,IntPtr p);
[DllImport("user32.dll", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl, CharSet=CharSet.Ansi)]
public static extern int wsprintfA(byte[] buffer,string format,string prefix,int n,uint big,int u,int small,int ch,int signed,int again,ulong wide,string postfix);
[DllImport("user32.dll", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl, CharSet=CharSet.Unicode)]
public static extern int wsprintfW(byte[] buffer,string format,string prefix,int n,uint big,int u,int small,int ch,int signed,int again,ulong wide,string postfix);
}
