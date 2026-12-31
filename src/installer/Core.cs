using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Xml;
using System.Xml.Serialization;
using Microsoft.Win32;

namespace ThresholdCrawlSetup {
 public class Entry {
  public string Path;
  public bool Existed;
  public string InstalledHash;
 }
 public class State {
  public int Format=1;
  public string Root;
  public string Backup;
  public List<Entry> Files=new List<Entry>();
 }
 public class Engine {
  public const string Version="0.3.1";
  public const string Exe="Backrooms_V0\\Binaries\\Win64\\Backrooms_V0-Win64-Shipping.exe";
  public const string Bin="Backrooms_V0\\Binaries\\Win64\\";
  public const string Mod=Bin+"ue4ss\\Mods\\ThresholdCrawl\\";
  public const string Mods=Bin+"ue4ss\\Mods\\mods.txt";
  public const string Data="ThresholdCrawlInstallerData";
  public const string Supported="B47E28BEFA3D7D86973930F2F119925EE8D0697246F28360C970A9772EF4AE20";
  internal Dictionary<string,byte[]> Payload;
  internal static readonly string[] Shared={"dwmapi.dll","ue4ss\\LICENSE","ue4ss\\UE4SS-settings.ini","ue4ss\\UE4SS.dll","ue4ss\\UE4SS_SDK_Backends\\UE4SS.json"};
  static readonly string[] Owned={Mod+"Scripts\\main.lua",Mod+"Scripts\\ThresholdCrawlNative.dll"};
  internal Engine(Dictionary<string,byte[]> payload){Payload=payload;}
  public static Engine Embedded(){
   var files=new Dictionary<string,byte[]>(StringComparer.OrdinalIgnoreCase);
   using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("ThresholdCrawlPayload.zip"))
   using(var zip=new ZipArchive(stream,ZipArchiveMode.Read)) {
    foreach(var e in zip.Entries){if(e.FullName.EndsWith("/"))continue;using(var s=e.Open())using(var ms=new MemoryStream()){s.CopyTo(ms);files.Add(e.FullName.Replace('/','\\'),ms.ToArray());}}
   }
   var required=Shared.Concat(new[]{"ue4ss\\Mods\\ThresholdCrawl\\Scripts\\main.lua","ue4ss\\Mods\\ThresholdCrawl\\Scripts\\ThresholdCrawlNative.dll"});
   foreach(var path in required)if(!files.ContainsKey(path))throw new InvalidDataException("The installer is incomplete. Download it again.");
   return new Engine(files);
  }
  public static string Hash(byte[] bytes){using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(bytes)).Replace("-","");}
  public static string HashFile(string path){using(var f=File.OpenRead(path))using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(f)).Replace("-","");}
  internal static string Safe(string root,string relative){
   if(String.IsNullOrWhiteSpace(relative)||Path.IsPathRooted(relative)||relative.Contains(":")||relative.Split('\\','/').Any(p=>p==".."||p=="."||p.EndsWith(" ")||p.EndsWith(".")))throw new InvalidDataException("An unsafe installation path was rejected.");
   string full=Path.GetFullPath(Path.Combine(root,relative)),prefix=Path.GetFullPath(root).TrimEnd('\\')+"\\";
   if(!full.StartsWith(prefix,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Path is outside the game folder.");
   string cursor=full;
   while(cursor!=null){
    if((File.Exists(cursor)||Directory.Exists(cursor))&&(File.GetAttributes(cursor)&FileAttributes.ReparsePoint)!=0)throw new IOException("A linked folder or file was found. Choose the game's real folder instead.");
    cursor=Path.GetDirectoryName(cursor);
   }
   return full;
  }
  public static string Normalize(string root){
   if(String.IsNullOrWhiteSpace(root))throw new IOException("Choose your Threshold game folder first.");
   root=Path.GetFullPath(root).TrimEnd('\\');
   if(!File.Exists(Safe(root,Exe)))throw new IOException("This is not the Threshold game folder. Select the folder containing Backrooms_V0.exe.");
   return root;
  }
  static void NotRunning(string root){
   foreach(var p in Process.GetProcesses())using(p){
    string n;try{n=p.ProcessName;}catch{continue;}
    if(n!="Backrooms_V0"&&n!="Backrooms_V0-Win64-Shipping")continue;
    string file;try{file=p.MainModule.FileName;}catch{throw new IOException("Close all Threshold instances before changing the mod.");}
    if(file.StartsWith(root+"\\",StringComparison.OrdinalIgnoreCase))throw new IOException("Close Threshold, then try again. Your game will not be stopped automatically.");
   }
  }
  static byte[] ReadOptional(string root,string relative){string p=Safe(root,relative);return File.Exists(p)?File.ReadAllBytes(p):null;}
  static void Put(string root,string relative,byte[] bytes){
   string p=Safe(root,relative);
   if(bytes==null){if(File.Exists(p))File.Delete(p);return;}
   Directory.CreateDirectory(Path.GetDirectoryName(p));File.WriteAllBytes(p,bytes);
  }
  static bool Same(byte[] a,byte[] b){return a==null?b==null:b!=null&&a.SequenceEqual(b);}
#if TESTING
  internal Action<string> AfterWrite;
#endif
  void Commit(string root,Dictionary<string,byte[]> changes,Dictionary<string,byte[]> before,List<string> written){
   // The mod list is last, and is checked under an exclusive file handle.
   foreach(var key in changes.Keys.OrderBy(k=>k.Equals(Mods,StringComparison.OrdinalIgnoreCase)?1:0)){
    if(key.Equals(Mods,StringComparison.OrdinalIgnoreCase)){
     string p=Safe(root,key);Directory.CreateDirectory(Path.GetDirectoryName(p));
     if(changes[key]==null){
      if(!Same(ReadOptional(root,key),before[key]))throw new IOException("The mod list changed during setup. Try again.");
      written.Add(key);Put(root,key,null);
     }else using(var f=new FileStream(p,FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)){
      byte[] current=new byte[f.Length];int n=0;while(n<current.Length){int got=f.Read(current,n,current.Length-n);if(got==0)throw new EndOfStreamException();n+=got;}
      if(!Same(current,before[key]??new byte[0]))throw new IOException("The mod list changed during setup. Try again.");
      written.Add(key);f.Position=0;f.Write(changes[key],0,changes[key].Length);f.SetLength(changes[key].Length);f.Flush(true);
     }
    }else{
     if(!Same(ReadOptional(root,key),before[key]))throw new IOException("A file changed during setup. Try again: "+key);
     written.Add(key);Put(root,key,changes[key]);
    }
#if TESTING
    if(AfterWrite!=null)AfterWrite(key);
#endif
   }
  }
  static void RestoreWritten(string root,Dictionary<string,byte[]> changes,Dictionary<string,byte[]> before,List<string> written){
   foreach(var key in written.AsEnumerable().Reverse())Put(root,key,before[key]);
  }
  static string LinesWithoutMod(byte[] bytes){
   string text=bytes==null?"":new UTF8Encoding(false,true).GetString(bytes);
   bool bom=text.StartsWith("\ufeff",StringComparison.Ordinal);if(bom)text=text.Substring(1);
   text=Regex.Replace(text,@"(?im)^[\t ]*ThresholdCrawl[\t ]*:[^\r\n]*(?:\r?\n|$)","");
   return (bom?"\ufeff":"")+text;
  }
  static bool OtherMods(string root){
   string text=LinesWithoutMod(ReadOptional(root,Mods));
   if(Regex.IsMatch(text,@"(?m)^\s*[^;#\r\n][^:\r\n]*:\s*1\s*(?:[;#].*)?$"))return true;
   string folder=Safe(root,Bin+"ue4ss\\Mods");
   return Directory.Exists(folder)&&Directory.GetDirectories(folder).Any(d=>!Path.GetFileName(d).Equals("ThresholdCrawl",StringComparison.OrdinalIgnoreCase));
  }
  static bool Allowed(string relative){return Owned.Contains(relative,StringComparer.OrdinalIgnoreCase)||relative.Equals(Mods,StringComparison.OrdinalIgnoreCase)||Shared.Any(s=>(Bin+s).Equals(relative,StringComparison.OrdinalIgnoreCase));}
  internal State Load(string root){
   string p=Safe(root,Data+"\\state.xml");if(!File.Exists(p))return null;
   State state;var settings=new XmlReaderSettings {DtdProcessing=DtdProcessing.Prohibit,XmlResolver=null,MaxCharactersInDocument=1048576};
   using(var r=XmlReader.Create(p,settings))state=(State)new XmlSerializer(typeof(State)).Deserialize(r);
   if(state.Format!=1||!String.Equals(state.Root,root,StringComparison.OrdinalIgnoreCase)||!Regex.IsMatch(state.Backup??"",@"^baseline-[a-f0-9]{32}$")||state.Files==null)throw new InvalidDataException("Installer record is invalid. No files were changed.");
   var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
   foreach(var f in state.Files)if(f==null||f.Path==null||!Allowed(f.Path)||!seen.Add(f.Path)||!Regex.IsMatch(f.InstalledHash??"",@"^[A-F0-9]{64}$"))throw new InvalidDataException("Installer record contains unexpected files.");
   return state;
  }
  static void Save(string root,State state){
   using(var ms=new MemoryStream()){new XmlSerializer(typeof(State)).Serialize(ms,state);Put(root,Data+"\\state.xml",ms.ToArray());}
  }
  static string BackupKey(string relative){return Hash(Encoding.UTF8.GetBytes(relative.ToLowerInvariant())).Substring(0,24)+".bin";}
  static string BackupPath(State s,Entry e){return Data+"\\"+s.Backup+"\\"+BackupKey(e.Path);}
  void Capture(string root,State state,string relative){
   if(state.Files.Any(e=>e.Path.Equals(relative,StringComparison.OrdinalIgnoreCase)))return;
   byte[] original=ReadOptional(root,relative);
   // Matching manually installed mod files can be adopted. Unrelated files are refused before this point.
   bool preserve=original!=null&&!Owned.Contains(relative,StringComparer.OrdinalIgnoreCase);
   var captured=new Entry{Path=relative,Existed=preserve};
   if(preserve)Put(root,BackupPath(state,captured),original);
   else if(original!=null)Put(root,Data+"\\"+state.Backup+"\\previous-"+BackupKey(relative),original);
   state.Files.Add(captured);
  }
  internal string InstallVerified(string root){
   var existing=Load(root);var state=existing??new State{Root=root,Backup="baseline-"+Guid.NewGuid().ToString("N")};
   var changes=new Dictionary<string,byte[]>(StringComparer.OrdinalIgnoreCase);
   foreach(string shared in Shared){
    string relative=Bin+shared;var old=ReadOptional(root,relative);
    if(old==null){changes[relative]=Payload[shared];continue;}
    if((shared=="dwmapi.dll"||shared=="ue4ss\\UE4SS.dll")&&Hash(old)!=Hash(Payload[shared]))throw new IOException("A different mod loader or UE4SS version is installed. This test release requires the supplied UE4SS 4.0.0 runtime. Existing files were kept.");
    // Reuse an existing UE4SS installation; do not take ownership of someone else's runtime.
   }
   changes[Owned[0]]=Payload["ue4ss\\Mods\\ThresholdCrawl\\Scripts\\main.lua"];
   changes[Owned[1]]=Payload["ue4ss\\Mods\\ThresholdCrawl\\Scripts\\ThresholdCrawlNative.dll"];
   foreach(var owned in Owned){
    var old=ReadOptional(root,owned);var tracked=existing==null?null:existing.Files.FirstOrDefault(e=>e.Path.Equals(owned,StringComparison.OrdinalIgnoreCase));
    if(old!=null&&Hash(old)!=(tracked==null?Hash(changes[owned]):tracked.InstalledHash))throw new IOException("A ThresholdCrawl file was edited or is unrecognized. Back it up and move it out of the mod folder before updating: "+owned);
   }
   var originalMods=ReadOptional(root,Mods);string lines=LinesWithoutMod(originalMods);
   changes[Mods]=Encoding.UTF8.GetBytes(lines+((lines.Length>0&&!lines.EndsWith("\n")&&lines!="\ufeff")?"\r\n":"")+"ThresholdCrawl : 1\r\n");
   foreach(var key in changes.Keys)if(Directory.Exists(Safe(root,key)))throw new IOException("A directory occupies an expected file path: "+key);
   foreach(var key in changes.Keys)Capture(root,state,key);
   var before=changes.Keys.ToDictionary(k=>k,k=>ReadOptional(root,k),StringComparer.OrdinalIgnoreCase);
   before[Mods]=originalMods;
   var oldState=ReadOptional(root,Data+"\\state.xml");
   var written=new List<string>();
   try{
    Commit(root,changes,before,written);foreach(var change in changes)state.Files.First(e=>e.Path.Equals(change.Key,StringComparison.OrdinalIgnoreCase)).InstalledHash=Hash(change.Value);
    Save(root,state);
   }catch{
    RestoreWritten(root,changes,before,written);
    Put(root,Data+"\\state.xml",oldState);throw;
   }
   return "ThresholdCrawl v"+Version+" is installed. Start the game through Steam. Everyone in your group should install this version.";
  }
  string Locked(string root,bool remove){
   using(var mutex=new Mutex(false,"Local\\ThresholdCrawlSetup-"+Hash(Encoding.UTF8.GetBytes(root.ToUpperInvariant())).Substring(0,24))){
    bool acquired=false;try{try{acquired=mutex.WaitOne(0);}catch(AbandonedMutexException){acquired=true;}
     if(!acquired)throw new IOException("Another ThresholdCrawl installer is already working on this folder.");
     NotRunning(root);if(!remove&&HashFile(Safe(root,Exe))!=Supported)throw new IOException("This game version is not supported yet. No game files were changed.");
     return remove?RemoveVerified(root):InstallVerified(root);
    }finally{if(acquired)mutex.ReleaseMutex();}
   }
  }
  public string Install(string root){return Locked(Normalize(root),false);}
  internal string RemoveVerified(string root){
   var state=Load(root);var changes=new Dictionary<string,byte[]>(StringComparer.OrdinalIgnoreCase);bool keepShared=OtherMods(root);int retained=0;
   if(state!=null){
    foreach(var e in state.Files){
     if(e.Path.Equals(Mods,StringComparison.OrdinalIgnoreCase)||Owned.Contains(e.Path,StringComparer.OrdinalIgnoreCase))continue;
     if(keepShared)continue;
     var current=ReadOptional(root,e.Path);
     if(current!=null&&Hash(current)!=e.InstalledHash)continue; // retain files changed by another installer
     changes[e.Path]=e.Existed?File.ReadAllBytes(Safe(root,BackupPath(state,e))):null;
    }
   }
   foreach(var path in Owned){
    var current=ReadOptional(root,path);var tracked=state==null?null:state.Files.FirstOrDefault(e=>e.Path.Equals(path,StringComparison.OrdinalIgnoreCase));
    string expected=tracked==null?Hash(Payload[path.Substring(Bin.Length)]):tracked.InstalledHash;
    if(current==null||Hash(current)==expected)changes[path]=null;else retained++;
   }
   // Remove only this mod's entry; preserve later changes to the mod list.
   var currentMods=ReadOptional(root,Mods);string text=LinesWithoutMod(currentMods);
   if(currentMods!=null)changes[Mods]=text.Length==0?null:Encoding.UTF8.GetBytes(text);
   var before=changes.Keys.ToDictionary(k=>k,k=>ReadOptional(root,k),StringComparer.OrdinalIgnoreCase);
   var oldState=ReadOptional(root,Data+"\\state.xml");
   var written=new List<string>();
   try{
    Commit(root,changes,before,written);
    if(oldState!=null){Put(root,Data+"\\removed-"+Guid.NewGuid().ToString("N")+".xml",oldState);Put(root,Data+"\\state.xml",null);}
   }catch{RestoreWritten(root,changes,before,written);Put(root,Data+"\\state.xml",oldState);throw;}
   // Delete only known empty directories, never recursive folders or backups.
   var dirs=changes.Keys.Select(k=>Path.GetDirectoryName(Safe(root,k))).Distinct().OrderByDescending(s=>s.Length).ToList();
   foreach(var d in dirs){string cursor=d;while(cursor.StartsWith(root+"\\",StringComparison.OrdinalIgnoreCase)){
    if(!Directory.Exists(cursor)||Directory.EnumerateFileSystemEntries(cursor).Any())break;
    Directory.Delete(cursor,false);cursor=Path.GetDirectoryName(cursor);
   }}
   return "ThresholdCrawl was disabled and its unchanged files removed. "+(keepShared?"The shared mod loader was kept for your other mods.":"Shared files owned by this installer were restored or removed where unchanged.")+(retained>0?" Edited mod files were preserved in the disabled mod folder.":"")+" Your saves and Steam files were not changed.";
  }
  public string Remove(string root){return Locked(Normalize(root),true);}
  public string Status(string root){
   try{
    root=Normalize(root);var lua=ReadOptional(root,Owned[0]);var dll=ReadOptional(root,Owned[1]);if(lua==null&&dll==null)return "Ready to install test release";
    bool match=lua!=null&&dll!=null&&Hash(lua)==Hash(Payload["ue4ss\\Mods\\ThresholdCrawl\\Scripts\\main.lua"])&&Hash(dll)==Hash(Payload["ue4ss\\Mods\\ThresholdCrawl\\Scripts\\ThresholdCrawlNative.dll"]);
    var list=ReadOptional(root,Mods);bool enabled=list!=null&&Regex.IsMatch(Encoding.UTF8.GetString(list).TrimStart('\ufeff'),@"(?im)^[\t ]*ThresholdCrawl[\t ]*:[\t ]*1[\t ]*(?:[;#][^\r\n]*)?\r?$");
    return match&&enabled?"ThresholdCrawl v"+Version+" test files are installed":"ThresholdCrawl files are incomplete, edited, older, or disabled";
   }catch{return "Choose your Threshold Steam game folder";}
  }
  public static List<string> FindGames(){
   var steam=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
   foreach(string key in new[]{@"HKEY_CURRENT_USER\Software\Valve\Steam",@"HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam",@"HKEY_LOCAL_MACHINE\SOFTWARE\Valve\Steam"})foreach(string value in new[]{"SteamPath","InstallPath"}){var p=Registry.GetValue(key,value,null) as string;if(!String.IsNullOrEmpty(p))steam.Add(p.Replace('/','\\'));}
   steam.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),"Steam"));
   var libs=new HashSet<string>(steam,StringComparer.OrdinalIgnoreCase);
   foreach(string folder in steam){string file=Path.Combine(folder,"steamapps\\libraryfolders.vdf");if(!File.Exists(file))continue;try{foreach(Match m in Regex.Matches(File.ReadAllText(file),"\"path\"\\s*\"([^\"]+)\""))libs.Add(m.Groups[1].Value.Replace("\\\\","\\"));}catch{}}
   var games=new List<string>();foreach(string lib in libs){
    string manifest=Path.Combine(lib,"steamapps\\appmanifest_4935330.acf");if(!File.Exists(manifest))continue;
    try{var m=Regex.Match(File.ReadAllText(manifest),"\"installdir\"\\s*\"([^\"]+)\"");if(m.Success){string root=Normalize(Path.Combine(lib,"steamapps\\common",m.Groups[1].Value));if(!games.Contains(root))games.Add(root);}}catch{}
   }return games;
  }
 }
}
