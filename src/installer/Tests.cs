using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Collections.Generic;
using System.Diagnostics;
using ThresholdCrawlSetup;
class Tests {
 static int count;static string parent;
 static void Assert(bool pass,string message){if(!pass)throw new Exception(message);count++;Console.WriteLine("PASS "+message);}
 static string Fixture(){string root=Path.Combine(parent,Guid.NewGuid().ToString("N"));Write(root,Engine.Exe,"game sentinel");Write(root,"save.sav","save sentinel");Write(root,"steam_api64.dll","Steam sentinel");return root;}
 static void Write(string root,string path,string data){string p=Path.Combine(root,path);Directory.CreateDirectory(Path.GetDirectoryName(p));File.WriteAllText(p,data,new UTF8Encoding(false));}
 static string Read(string root,string path){return File.ReadAllText(Path.Combine(root,path));}
 static bool Exists(string root,string path){return File.Exists(Path.Combine(root,path));}
 static bool Refuses(Action a){try{a();return false;}catch(IOException){return true;}catch(UnauthorizedAccessException){return true;}catch(InvalidDataException){return true;}}
 static void Main(string[] args){
  if(args.Length==1&&args[0]=="--fixture-process"){Console.WriteLine("fixture-ready");Console.ReadLine();return;}
  if(args.Length==1){Assert(Refuses(()=>Engine.Safe(args[0],Engine.Exe)),"linked ancestor rejected");return;}
  if(args.Length==2&&args[0]=="--running"){
   var engine=Engine.Embedded();bool blocked=false;try{engine.Remove(args[1]);}catch(IOException x){blocked=x.Message.Contains("Close Threshold");}
   Assert(blocked,"running game refused before removal; process left running");return;
  }
  parent=Path.Combine(Environment.CurrentDirectory,".build","installer-fixtures");Directory.CreateDirectory(parent);
  var e=Engine.Embedded();string r=Fixture();e.InstallVerified(r);
  Assert(Read(r,Engine.Mods)=="ThresholdCrawl : 1\r\n","clean install enables only ThresholdCrawl");
  Assert(Exists(r,Engine.Mod+"Scripts\\ThresholdCrawlNative.dll"),"unique native payload installed");
  Assert(e.Status(r).Contains("test files are installed"),"status recognizes current payload and enabled CRLF entry");
  Assert(Read(r,"save.sav")=="save sentinel"&&Read(r,"steam_api64.dll")=="Steam sentinel"&&Read(r,Engine.Exe)=="game sentinel","game, saves and Steam untouched");
  string baseline=e.Load(r).Backup;e.InstallVerified(r);Assert(e.Load(r).Backup==baseline,"update retains removal baseline");
  Assert(Read(r,Engine.Mods).Split(new[]{"ThresholdCrawl : 1"},StringSplitOptions.None).Length==2,"update does not duplicate mod entry");
  e.RemoveVerified(r);Assert(!Exists(r,Engine.Mod+"Scripts\\main.lua")&&!Exists(r,Engine.Mod+"Scripts\\ThresholdCrawlNative.dll"),"own payload removed");
  Assert(!Exists(r,Engine.Bin+"dwmapi.dll")&&!Exists(r,Engine.Bin+"ue4ss\\UE4SS.dll"),"clean install runtime removed when unused");
  Assert(!Exists(r,Engine.Data+"\\state.xml"),"own active record archived on removal");
  e.InstallVerified(r);e.RemoveVerified(r);Assert(!Exists(r,Engine.Mods),"reinstall and second removal work");
  r=Fixture();var priorPayload=new Dictionary<string,byte[]>(e.Payload,StringComparer.OrdinalIgnoreCase);
  priorPayload["ue4ss\\Mods\\ThresholdCrawl\\Scripts\\main.lua"]=Encoding.UTF8.GetBytes("fixture previous Lua");
  priorPayload["ue4ss\\Mods\\ThresholdCrawl\\Scripts\\ThresholdCrawlNative.dll"]=Encoding.UTF8.GetBytes("fixture previous native payload");
  var previous=new Engine(priorPayload);Write(r,Engine.Mods,"ThresholdCap : 1\nThresholdLookDown : 1\n");previous.InstallVerified(r);string priorBaseline=previous.Load(r).Backup;
  e.InstallVerified(r);Assert(e.Load(r).Backup==priorBaseline,"previous-version update retains the independent installer baseline");
  Assert(File.ReadAllBytes(Path.Combine(r,Engine.Mod+"Scripts\\ThresholdCrawlNative.dll")).SequenceEqual(e.Payload["ue4ss\\Mods\\ThresholdCrawl\\Scripts\\ThresholdCrawlNative.dll"]),"recognized previous payload upgrades to current native DLL");
  Assert(Read(r,Engine.Mods).Contains("ThresholdCap : 1")&&Read(r,Engine.Mods).Contains("ThresholdLookDown : 1"),"version update preserves both companion mod entries");
  r=Fixture();string other="; keep this comment\nThresholdCap : 1\nThresholdLookDown : 1\n";
  Write(r,Engine.Mods,other);Write(r,Engine.Bin+"ue4ss\\UE4SS-settings.ini","custom settings");Write(r,"ThresholdCapInstallerData\\state.xml","cap record");Write(r,"ThresholdLookDownInstallerData\\state.xml","look record");
  Write(r,Engine.Bin+"ue4ss\\Mods\\ThresholdCap\\Scripts\\main.lua","cap Lua");Write(r,Engine.Bin+"ue4ss\\Mods\\ThresholdLookDown\\Scripts\\main.lua","look Lua");
  e.InstallVerified(r);
  Assert(Read(r,Engine.Mods)==other+"ThresholdCrawl : 1\r\n","other entries and LF comments preserved exactly");
  Write(r,Engine.Mods,Read(r,Engine.Mods)+"LaterMod : 1\n");e.RemoveVerified(r);
  Assert(Read(r,Engine.Mods)==other+"LaterMod : 1\n","removal preserves later edits and both compatible mods");
  Assert(Read(r,Engine.Bin+"ue4ss\\UE4SS-settings.ini")=="custom settings","shared configuration preserved");
  Assert(Read(r,"ThresholdCapInstallerData\\state.xml")=="cap record"&&Read(r,"ThresholdLookDownInstallerData\\state.xml")=="look record","other installer records untouched");
  Assert(Read(r,Engine.Bin+"ue4ss\\Mods\\ThresholdCap\\Scripts\\main.lua")=="cap Lua"&&Read(r,Engine.Bin+"ue4ss\\Mods\\ThresholdLookDown\\Scripts\\main.lua")=="look Lua","other mod payloads untouched");
  Assert(Exists(r,Engine.Bin+"dwmapi.dll")&&Exists(r,Engine.Bin+"ue4ss\\UE4SS.dll"),"shared loader retained for other mods");
  r=Fixture();e.InstallVerified(r);Write(r,Engine.Mod+"Scripts\\main.lua","user edit");
  Assert(Refuses(()=>e.InstallVerified(r))&&Read(r,Engine.Mod+"Scripts\\main.lua")=="user edit","update refuses edited own files");
  string result=e.RemoveVerified(r);Assert(Read(r,Engine.Mod+"Scripts\\main.lua")=="user edit"&&result.Contains("Edited mod files"),"removal preserves edited payload and reports it");
  Assert(!Exists(r,Engine.Mods),"edited payload remains disabled after removal");
  r=Fixture();Write(r,Engine.Bin+"dwmapi.dll","different loader");Assert(Refuses(()=>e.InstallVerified(r))&&Read(r,Engine.Bin+"dwmapi.dll")=="different loader","different proxy refused unchanged");
  r=Fixture();Write(r,Engine.Bin+"ue4ss\\UE4SS.dll","different runtime");Assert(Refuses(()=>e.InstallVerified(r))&&!Exists(r,Engine.Bin+"dwmapi.dll"),"different UE4SS version refused before writing");
  r=Fixture();Assert(Refuses(()=>e.Install(r))&&!Directory.Exists(Path.Combine(r,Engine.Data)),"unknown game hash refused before writing");
  Assert(Refuses(()=>Engine.Safe(r,"..\\outside.dll"))&&Refuses(()=>Engine.Safe(r,"a:stream")),"traversal and alternate stream paths rejected");
  r=Fixture();e.AfterWrite=key=>{if(key==Engine.Mod+"Scripts\\main.lua")throw new IOException("Injected write failure");};
  Assert(Refuses(()=>e.InstallVerified(r))&&!Exists(r,Engine.Bin+"dwmapi.dll")&&!Exists(r,Engine.Mod+"Scripts\\main.lua")&&!Exists(r,Engine.Data+"\\state.xml"),"partial install rolls back files and active record");e.AfterWrite=null;
  r=Fixture();e.InstallVerified(r);e.AfterWrite=key=>{if(key==Engine.Mod+"Scripts\\main.lua")throw new IOException("Injected removal failure");};
  Assert(Refuses(()=>e.RemoveVerified(r))&&Exists(r,Engine.Bin+"dwmapi.dll")&&Exists(r,Engine.Mod+"Scripts\\main.lua")&&Exists(r,Engine.Data+"\\state.xml"),"partial removal restores payload, runtime and record");e.AfterWrite=null;
  r=Fixture();e.InstallVerified(r);Write(r,Engine.Bin+"ue4ss\\UE4SS-settings.ini","later edit");e.InstallVerified(r);e.RemoveVerified(r);
  Assert(Read(r,Engine.Bin+"ue4ss\\UE4SS-settings.ini")=="later edit","later shared settings edits survive update and removal");
  r=Fixture();Write(r,Engine.Mods,"ThresholdCap : 1\n");e.AfterWrite=key=>{if(key==Engine.Mod+"Scripts\\main.lua")Write(r,Engine.Mods,"ThresholdCap : 1\nConcurrentMod : 1\n");};
  Assert(Refuses(()=>e.InstallVerified(r))&&Read(r,Engine.Mods).Contains("ConcurrentMod")&&!Exists(r,Engine.Mod+"Scripts\\main.lua"),"concurrent mod-list edits preserved while own transaction rolls back");e.AfterWrite=null;
  r=Fixture();e.InstallVerified(r);Write(r,Engine.Data+"\\state.xml",Read(r,Engine.Data+"\\state.xml").Replace(Engine.Mod+"Scripts\\main.lua","ThresholdCapInstallerData\\state.xml"));
  Assert(Refuses(()=>e.RemoveVerified(r))&&Exists(r,Engine.Mod+"Scripts\\main.lua"),"foreign paths in manifest refused without removal");
  r=Fixture();Write(r,Engine.Mods,"\ufeffThresholdCap : 1\r\n  ThresholdCrawl : 0\r\n# a comment\r\n");e.InstallVerified(r);e.RemoveVerified(r);
  Assert(File.ReadAllBytes(Path.Combine(r,Engine.Mods)).SequenceEqual(Encoding.UTF8.GetBytes("\ufeffThresholdCap : 1\r\n# a comment\r\n")),"UTF-8 BOM and unrelated CRLF lines preserved byte for byte");
  r=Fixture();e.InstallVerified(r);string data=Read(r,Engine.Data+"\\state.xml");e.AfterWrite=key=>{if(key==Engine.Mods)throw new IOException("Injected failure after mod list");};
  Assert(Refuses(()=>e.RemoveVerified(r))&&Read(r,Engine.Mods)=="ThresholdCrawl : 1\r\n"&&Read(r,Engine.Data+"\\state.xml")==data,"failure after mod-list removal restores entry and exact record");e.AfterWrite=null;
  r=Fixture();File.Copy(System.Reflection.Assembly.GetExecutingAssembly().Location,Path.Combine(r,Engine.Exe),true);
  using(var child=Process.Start(new ProcessStartInfo(Path.Combine(r,Engine.Exe),"--fixture-process"){UseShellExecute=false,CreateNoWindow=true,RedirectStandardInput=true,RedirectStandardOutput=true})){
   try{
    if(child.StandardOutput.ReadLine()!="fixture-ready")throw new Exception("Fixture process failed to start.");
    bool blocked=false;try{e.Remove(r);}catch(IOException x){blocked=x.Message.Contains("Close Threshold");}
    Assert(blocked&&!child.HasExited&&!Directory.Exists(Path.Combine(r,Engine.Data)),"running-process guard refuses mutation and leaves simulated game running");
   }finally{child.StandardInput.WriteLine();if(!child.WaitForExit(5000))throw new Exception("Fixture process did not exit.");}
  }
  Console.WriteLine(count+" assertions passed. Fixtures retained under "+parent);
 }
}
