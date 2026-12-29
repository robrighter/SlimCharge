$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$check=Start-Process .\out\Check.exe -WindowStyle Hidden -Wait -PassThru
if($check.ExitCode -notin 0,10){throw "Test failed: $($check.ExitCode)"}
"Logic tests passed. Local hardware matched: $($check.ExitCode -eq 0)"
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public class DialogCheck {
 [DllImport("user32.dll")] static extern IntPtr FindWindowEx(IntPtr parent,IntPtr prev,string cls,string title);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w,out uint pid);
 [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr w,int id);
 [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr w);
 [DllImport("user32.dll")] static extern bool PostMessage(IntPtr w,uint m,IntPtr a,IntPtr b);
 public static bool Close(uint pid,bool readOnly){
    IntPtr w=IntPtr.Zero;
    while((w=FindWindowEx(IntPtr.Zero,w,"#32770","SlimCharge   |   Preview 0.1"))!=IntPtr.Zero){
       uint owner;
       GetWindowThreadProcessId(w,out owner);
       if(owner!=pid)continue;
       foreach(int id in new int[]{10,11,12,20,21}){
           IntPtr child=GetDlgItem(w,id);
           if(child==IntPtr.Zero || (readOnly && id>=20 && IsWindowEnabled(child)))throw new Exception("Control check failed");
       }
       return PostMessage(w,16,IntPtr.Zero,IntPtr.Zero);
    }
    return false;
 }
}
"@
$p=Start-Process .\out\SlimCharge.exe -WindowStyle Hidden -PassThru
try {
    if(!$p.WaitForInputIdle(5000)){throw 'Window did not start'}
    if(![DialogCheck]::Close($p.Id,($check.ExitCode -eq 10 -or !([Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent())).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)))){throw 'Window not found'}
    if(!$p.WaitForExit(5000) -or $p.ExitCode){throw 'Window did not close cleanly'}
    'Dialog checks passed'
} finally {if(!$p.HasExited){$p.Kill()}}
