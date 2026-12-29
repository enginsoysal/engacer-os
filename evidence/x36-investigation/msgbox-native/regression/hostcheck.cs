using System;
using System.IO;
using System.Runtime.InteropServices;
public class HostCheck{
public static void Main(){
var seed=File.ReadAllBytes("challenge.bin");
var ptr=Marshal.StringToHGlobalUni("A\u0301B\U0001F642Z");
for(int i=0;i<7;i++){
var p=IntPtr.Add(ptr,2*i);
Console.WriteLine("{0} {1}",(HostUser32Reference.CharNextW(p).ToInt64()-ptr.ToInt64())/2,(HostUser32Reference.CharPrevW(ptr,p).ToInt64()-ptr.ToInt64())/2);
}
Marshal.FreeHGlobal(ptr);
Console.WriteLine(IntPtr.Size*8);
string fmt="%s|%d|%08X|%06u|%04x|%%|%c|%i|%#x|%I64u|%.3s";
for(int k=0;k<16;k+=8){
var v=new byte[512];
int n=-12345-seed[k],small=0x5ab+seed[k+4],u=457+seed[k+3],ch=65+seed[k+5]%26,neg=-77-seed[k+6];
uint big=0xb08d0000u+(uint)(seed[k+1]*256+seed[k+2]);
ulong wide=0x8123fedc00000000UL|big;
int ret=HostUser32Reference.wsprintfA(v,fmt,"R&D",n,big,u,small,ch,neg,small,wide,"R&D!");
Console.WriteLine("{0} {1}",ret,BitConverter.ToString(v,0,ret+1).Replace("-","").ToLowerInvariant());
ret=HostUser32Reference.wsprintfW(v,fmt,"\u00c5v\u00e9\u6587",n,big,u,small,ch,neg,small,wide,"\u00c5v\u00e9\u6587!");
Console.WriteLine("{0} {1}",ret,BitConverter.ToString(v,0,(ret+1)*2).Replace("-","").ToLowerInvariant());
}}}
