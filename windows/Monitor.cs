namespace EC11 {
using System;
using System.Collections.Generic;
using System.Management;
using System.Runtime.InteropServices;
using System.Diagnostics;
using System.Threading;
using System.Globalization;
using System.Net;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using System.Collections;
public static class Readings {
 [StructLayout(LayoutKind.Sequential)] struct Memory {
   public uint size,used;
   public ulong total,available,page,freePage,virt,freeVirt,extended;
 }
 [DllImport("kernel32.dll")]static extern bool GlobalMemoryStatusEx(ref Memory m);
 [DllImport("kernel32.dll")]static extern bool GetSystemTimes(out long idle,out long kernel,out long user);
 static long prevTotal,prevIdle;
 static int Cpu(){
  long i,k,u;if(!GetSystemTimes(out i,out k,out u))return -1;
  long diff=k+u-prevTotal,rest=i-prevIdle;bool first=prevTotal==0;
  prevTotal=k+u;prevIdle=i;
  if(first||diff<=0)return -1;
  return Math.Min(100,Math.Max(0,(int)Math.Round(100.0*(diff-rest)/diff)));
 }
 static int Ram(){
  var m=new Memory();m.size=(uint)Marshal.SizeOf(typeof(Memory));
  return GlobalMemoryStatusEx(ref m)?(int)m.used:-1;
 }
 static volatile string sample="M-1|-1|-1|-1|-1|-1|0";
 public static volatile string Info="Waiting for readings";
 static long stamp;
 public static volatile bool Enabled=false,Stop=false;
 public static string Packet(){
   return DateTime.UtcNow.Ticks-Interlocked.Read(ref stamp)<TimeSpan.FromSeconds(6).Ticks ? sample : "M-1|-1|-1|-1|-1|-1|0";
 }
 // Use the same hardware ranking for the old WMI and new HTTP sources.
 static void Pick(string kind,string id,string name,double v,int[] values,int[] ranks,string[] labels){
  if(Double.IsNaN(v)||Double.IsInfinity(v)||v<0||v>99999)return;
     bool gpu=id.Contains("gpu")||name.Contains("gpu");
     bool cpu=id.Contains("cpu")||name.Contains("cpu");
     int slot=-1,score=0;
     if(kind=="Temperature" && v<=200){
      if(gpu){slot=1;score=name.Contains("core")?50:name.Contains("package")?40:10;
       if(id.Contains("nvidia")||id.Contains("amdgpu"))score+=5;}
      else if(cpu){
       slot=0;score=name.Contains("package")?50:name.Contains("tctl")?45:name.Contains("average")?40:name.Contains("core")?30:10;
      }
     }else if(kind=="Fan"){
      if(gpu){slot=3;score=20;}
      else {slot=2;score=cpu?40:10;}
     }
     if(slot<0||ranks[slot]>=score)return;
     values[slot]=(int)Math.Round(v);ranks[slot]=score;labels[slot]=name;
     if(slot==2)values[6]=cpu?1:0;
 }
 static string Field(IDictionary<string,object> node,string key){
  object o;
  return node.TryGetValue(key,out o)&&o!=null?Convert.ToString(o,CultureInfo.InvariantCulture):"";
 }
 static bool Value(IDictionary<string,object> node,string type,out double v){
  v=-1;
  object raw;
  if(node.TryGetValue("RawValue",out raw)){
   if(raw==null)return false;
   if(raw is double || raw is float || raw is int || raw is long || raw is decimal){
    v=Convert.ToDouble(raw,CultureInfo.InvariantCulture);return true;
   }
  }
  string text=Field(node,"Value").Trim();
  // Older releases may return localized formatted readings, including decimal commas.
  var match=Regex.Match(text,@"^([+-]?\d+(?:[.,]\d+)?)\s*(.*)$");
  if(!match.Success || !Double.TryParse(match.Groups[1].Value.Replace(',','.'),NumberStyles.Float,CultureInfo.InvariantCulture,out v))return false;
  string unit=match.Groups[2].Value.Trim().ToUpperInvariant();
  if(type=="Temperature"){
   if(unit.EndsWith("F"))v=(v-32)*5/9;
   else if(unit!="" && !unit.EndsWith("C"))return false;
  }else if(type=="Fan" && unit!="" && unit!="RPM")return false;
  return true;
 }
 static void Walk(object item,int[] values,int[] ranks,string[] labels){
  var node=item as IDictionary<string,object>;
  if(node==null)return;
  string kind=Field(node,"Type"),id=Field(node,"SensorId").ToLowerInvariant();
  if(kind=="" && id.Contains("/temperature/"))kind="Temperature";
  if(kind=="" && id.Contains("/fan/"))kind="Fan";
  double v;
  if(id!="" && (kind=="Temperature"||kind=="Fan") && Value(node,kind,out v))
   Pick(kind,id,Field(node,"Text").ToLowerInvariant(),v,values,ranks,labels);
  object children;
  if(node.TryGetValue("Children",out children)){
   var list=children as IList;
   if(list!=null)foreach(object child in list)Walk(child,values,ranks,labels);
  }
 }
 static bool HasSensors(int[] a){return a[0]>=0||a[1]>=0||a[2]>=0||a[3]>=0;}
 static void ParseJson(string json,int[] values,int[] ranks,string[] labels){
  var parser=new JavaScriptSerializer(){MaxJsonLength=4194304,RecursionLimit=80};
  Walk(parser.DeserializeObject(json),values,ranks,labels);
 }
 static void HttpSensors(int[] values,int[] ranks,string[] labels){
  // Read only from this computer. Do not follow redirects or use a system proxy.
  var req=(HttpWebRequest)WebRequest.Create("http://127.0.0.1:8085/data.json");
  req.Proxy=null;req.AllowAutoRedirect=false;req.Timeout=1500;req.ReadWriteTimeout=1500;
  req.Method="GET";
  using(var res=(HttpWebResponse)req.GetResponse()){
   if(res.StatusCode!=HttpStatusCode.OK)throw new IOException("HTTP "+(int)res.StatusCode);
   using(var stream=res.GetResponseStream())using(var reader=new StreamReader(stream,Encoding.UTF8)){
    char[] buffer=new char[4096];var text=new StringBuilder();int n;
    while((n=reader.Read(buffer,0,buffer.Length))>0){
     if(text.Length+n>4194304)throw new IOException("JSON response is too large");
     text.Append(buffer,0,n);
    }
    ParseJson(text.ToString(),values,ranks,labels);
   }
  }
 }
 public static void CheckParser(){
  int[] a={-1,-1,-1,-1,-1,-1,0},r=new int[4];string[] l=new string[4];
  ParseJson(@"{""Children"":[{""Children"":[
    {""SensorId"":""/intelcpu/0/temperature/1"",""Type"":""Temperature"",""Text"":""CPU Core"",""Value"":""39.4 C""},
    {""SensorId"":""/intelcpu/0/temperature/2"",""Type"":""Temperature"",""Text"":""CPU Package"",""RawValue"":58.5,""Value"":""137 F""},
    {""SensorId"":""/nvidiagpu/0/temperature/0"",""Type"":""Temperature"",""Text"":""GPU Core"",""Value"":""140 F""},
    {""SensorId"":""/lpc/0/fan/0"",""Type"":""Fan"",""Text"":""CPU Fan"",""Value"":""1520,4 RPM""},
    {""SensorId"":""/nvidiagpu/0/fan/0"",""Type"":""Fan"",""Text"":""GPU Fan"",""RawValue"":0,""Value"":""0 RPM""},
    {""SensorId"":""/nvidiagpu/0/fan/1"",""Type"":""Fan"",""Text"":""GPU Fan 2"",""RawValue"":null,""Value"":""-""}
  ]}]}",a,r,l);
  if(a[0]!=58||a[1]!=60||a[2]!=1520||a[3]!=0||a[6]!=1)throw new InvalidOperationException("JSON parser test failed");
 }
 static void Sensors(string ns,int[] values,int[] ranks,string[] labels){
  using(var search=new ManagementObjectSearcher(@"root\"+ns,"SELECT Name, Identifier, SensorType, Value FROM Sensor WHERE SensorType='Temperature' OR SensorType='Fan'")){
   search.Options.Timeout=TimeSpan.FromSeconds(2);
   using(var rows=search.Get()){
    foreach(ManagementObject row in rows)using(row){
     if(row["Value"]==null)continue;
     string id=Convert.ToString(row["Identifier"]).ToLowerInvariant();
     string name=Convert.ToString(row["Name"]).ToLowerInvariant();
     string kind=Convert.ToString(row["SensorType"]);
     double v=Convert.ToDouble(row["Value"],CultureInfo.InvariantCulture);
     Pick(kind,id,name,v,values,ranks,labels);
    }
   }
  }
 }
 static void Work(){
  while(!Stop){
   if(!Enabled){prevTotal=0;Interlocked.Exchange(ref stamp,0);Thread.Sleep(250);continue;}
   int[] a={-1,-1,-1,-1,-1,-1,0},score=new int[4];string[] labels=new string[4];
   string src="No sensors",why="";
   try{a[4]=Cpu();a[5]=Ram();}catch(Exception){}
   try{
    HttpSensors(a,score,labels);
    if(HasSensors(a))src="LHM HTTP 127.0.0.1:8085";
    else why="HTTP: no readings";
   }catch(Exception ex){why="HTTP: "+ex.Message;}
   if(!HasSensors(a)){
    foreach(string ns in new string[]{"LibreHardwareMonitor","OpenHardwareMonitor"}){
     try{Sensors(ns,a,score,labels);}catch(Exception){}
     if(HasSensors(a)){src=ns+" WMI";break;}
    }
   }
   Info=src+" | "+(HasSensors(a)?String.Join(", ",labels):why);

   sample="M"+String.Join("|",a);
   Interlocked.Exchange(ref stamp,DateTime.UtcNow.Ticks);
   Thread.Sleep(1500);
  }
 }
 public static void Start(){var t=new Thread(Work);t.IsBackground=true;t.SetApartmentState(ApartmentState.MTA);t.Start();}
}

}
