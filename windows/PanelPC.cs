namespace EC11 {
using System;
using System.Runtime.InteropServices;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
[ComImport,Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class Devices {}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("A95664D2-9614-4F35-A746-DE8DB63617E6")]
interface Enumerator {void Render(int flow,uint state,out DeviceList collection); void Default(int flow,int role,out Device dev);}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("D666063F-1587-4E43-81F1-B948E807363F")]
interface Device {void Activate(ref Guid id,int ctx,IntPtr p,out Manager mgr);void Store();void Id([MarshalAs(UnmanagedType.LPWStr)]out string id);}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("0BD7A1BE-7A1A-44DB-8397-CC5392387B5E")]
interface DeviceList {void Count(out uint count);void Item(uint index,out Device d);}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("C02216F6-8C67-4B5B-9D00-D008E73E0064")]
interface Meter {void Peak(out float peak);}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F")]
interface Manager {void A();void B();void Sessions(out Sessions list);}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8")]
interface Sessions {void Count(out int n);void Get(int i,[MarshalAs(UnmanagedType.IUnknown)]out object session);}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("BFB7FF88-7239-4FC9-8FA2-07C950BE9C6D")]
interface Session {void State(out int state);void B();void C();void D();void E();void F();void G();void H();void I();void J();void K();void PID(out int pid);}
[ComImport,InterfaceType(ComInterfaceType.InterfaceIsIUnknown),Guid("87CE5498-68D6-44E5-9215-6DA47EF883D8")]
interface Volume {void Set(float level,IntPtr ctx);void Get(out float level);void Mute(int mute,IntPtr ctx);void Muted(out int mute);}
public static class PanelPC {
 public static string LastAudio="No session";
 // Re-discover the route for every poll and every gesture. Do not retain device COM objects.
 static void Drop(object o){if(o!=null && Marshal.IsComObject(o))Marshal.ReleaseComObject(o);}
 static string Id(Device d){string s; d.Id(out s);return s;}
 static int Rate(int state, bool preferred, float peak){
   return (state==1?100:0) + (peak>0.00001f && state==1?20:0) + (preferred?4:0);
 }
 public static string Mixer(int delta,bool toggle){
  Enumerator e=null;DeviceList list=null;object selected=null;
  string preferred="",route="";int best=-1;
  try{
   e=(Enumerator)new Devices();
   Device def=null;
   try{e.Default(0,1,out def);preferred=Id(def);}catch(COMException){}finally{Drop(def);}
   e.Render(0,1,out list);
   uint count;list.Count(out count);
   for(uint k=0;k<count;k++){
    Device d=null; Manager mgr=null;Sessions sessions=null;
    try{
     list.Item(k,out d);string id=Id(d);
     Guid iid=typeof(Manager).GUID;
     d.Activate(ref iid,23,IntPtr.Zero,out mgr);mgr.Sessions(out sessions);
     int n;sessions.Count(out n);
     for(int i=0;i<n;i++){
      object o=null;
      try{
       sessions.Get(i,out o);Session s=(Session)o;
       int pid,state;s.State(out state);if(state!=0 && state!=1)continue;
       s.PID(out pid);if(pid<=0)continue;
       using(Process proc=Process.GetProcessById(pid))
         if(!String.Equals(proc.ProcessName,"Spotify",StringComparison.OrdinalIgnoreCase))continue;
       float peak=0;
       try{Meter meter=o as Meter; if(meter!=null)meter.Peak(out peak);}catch(COMException){}
       int score=Rate(state,id==preferred,peak);
       if(score<=best)continue;
       Volume vol=(Volume)o;float check;vol.Get(out check);
       Drop(selected);selected=o;o=null;best=score;
       route="Spotify.exe / PID "+pid+" / "+(id==preferred?"default":"other output")+(state==0?" / paused":"");
      }catch(COMException){}catch(InvalidCastException){}catch(ArgumentException){}
       catch(InvalidOperationException){}catch(System.ComponentModel.Win32Exception){}
       finally{Drop(o);}
     }
    }catch(COMException){}finally{Drop(sessions);Drop(mgr);Drop(d);}
   }
   if(selected==null){LastAudio="No local Spotify session";return "V-1|0";}
   Volume v=(Volume)selected;
   float level;int mute;v.Get(out level);v.Muted(out mute);
   if(toggle)v.Mute(mute==0?1:0,IntPtr.Zero);
   if(delta!=0)v.Set(Math.Max(0f,Math.Min(1f,level+delta*.02f)),IntPtr.Zero);
   v.Get(out level);v.Muted(out mute);
   int percent=(int)Math.Round(level*100,MidpointRounding.AwayFromZero);
   LastAudio=route+" / "+percent+"%"+(mute==0?"":" MUTE");
   return "V"+percent+"|"+(mute==0?"0":"1");
  }catch(COMException ex){LastAudio="Audio "+ex.ErrorCode.ToString("X8");return "V-1|0";}
   finally{Drop(selected);Drop(list);Drop(e);}
 }
 [DllImport("shcore.dll",ExactSpelling=true)]
 static extern int CreateStreamOverRandomAccessStream(
  [MarshalAs(UnmanagedType.IUnknown)] object source, ref Guid iid,
  [MarshalAs(UnmanagedType.Interface)] out System.Runtime.InteropServices.ComTypes.IStream result);

 public static string[] ReadCover(object source){
  if(source==null)throw new IOException("Spotify artwork stream missing");
  Guid iid=typeof(System.Runtime.InteropServices.ComTypes.IStream).GUID;
  System.Runtime.InteropServices.ComTypes.IStream input;
  Marshal.ThrowExceptionForHR(CreateStreamOverRandomAccessStream(source,ref iid,out input));
  try{
   input.Seek(0,0,IntPtr.Zero);
   using(var data=new MemoryStream()){
    byte[] block=new byte[32768];
    IntPtr count=Marshal.AllocCoTaskMem(4);
    try{
     while(true){
      Marshal.WriteInt32(count,0);
      input.Read(block,block.Length,count);
      int n=Marshal.ReadInt32(count);
      if(n==0)break;
      if(n<0 || n>block.Length || data.Length+n>16000000)throw new IOException("Invalid artwork size");
      data.Write(block,0,n);
     }
    }finally{Marshal.FreeCoTaskMem(count);}
    if(data.Length==0)throw new IOException("Empty Spotify artwork");
    data.Position=0;
    return Decode(data);
   }
  }finally{Drop(input);}
 }
 public static string[] Decode(Stream stream){
  using(var src=Image.FromStream(stream))
  using(var img=new Bitmap(src,64,64)){
   string[] rows=new string[65];long[,] bins=new long[512,4];int best=0;
   for(int y=0;y<64;y++){
    var line=new StringBuilder("A"+y.ToString("X2"));
    for(int x=0;x<64;x++){
     var c=img.GetPixel(x,y);int r=c.R,g=c.G,b=c.B;
     line.Append(((r>>3)<<11|(g>>2)<<5|(b>>3)).ToString("X4"));
     int k=(r>>5)*64+(g>>5)*8+(b>>5);
     int sat=Math.Max(r,Math.Max(g,b))-Math.Min(r,Math.Min(g,b));
     int w=1+sat*sat/128;
     bins[k,0]+=w;bins[k,1]+=r*w;bins[k,2]+=g*w;bins[k,3]+=b*w;
     if(bins[k,0]>bins[best,0])best=k;
    }
    rows[y+1]=line.ToString();
   }
   double peak=Math.Max(bins[best,1],Math.Max(bins[best,2],bins[best,3]))/(double)bins[best,0];
   double scale=Math.Max(1,155/Math.Max(1,peak));
   rows[0]="";
   for(int j=1;j<=3;j++)rows[0]+=((int)(bins[best,j]*scale/bins[best,0])).ToString("X2");
   if(peak<10)rows[0]="646464";
   return rows;
  }
 }
}

}
