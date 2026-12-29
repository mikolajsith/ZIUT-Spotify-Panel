namespace EC11 {
using System;
using System.IO;
using System.IO.Ports;
using System.Drawing;
using System.Windows.Forms;
using System.Threading;
using System.Text.RegularExpressions;
public static class ECTray{
 public static volatile string Port="COM3",Status="Starting";
 public static volatile bool Done=false;
 public static int Revision=0;
 static readonly string root=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"ZIUT","PanelEC11");
 static readonly string config=Path.Combine(root,"port.txt");

 static string Valid(string raw){
   string s=raw.Trim().ToUpperInvariant();
   if(Regex.IsMatch(s,@"^[1-9][0-9]{0,3}$"))s="COM"+s;
   return Regex.IsMatch(s,@"^COM[1-9][0-9]{0,3}$")?s:null;
 }
 public static void Choose(string raw){
  string name=Valid(raw);
  if(name==null)throw new ArgumentException("Use a name such as COM3 or COM4.");
  Directory.CreateDirectory(root);
  File.WriteAllText(config,name);
  Port=name;Interlocked.Increment(ref Revision);
  Status="Connecting to "+name;
 }
 public static void Log(string msg){
  try{
   Directory.CreateDirectory(root);
   string f=Path.Combine(root,"panel.log");
   if(File.Exists(f)&&new FileInfo(f).Length>262144)File.Delete(f);
   File.AppendAllText(f,DateTime.Now.ToString("s")+" "+msg+Environment.NewLine);
  }catch(Exception){}
 }
 static void Set(string name){
  try{Choose(name);}catch(Exception ex){MessageBox.Show(ex.Message,"Panel EC11");}
 }
 static void Custom(){
  using(Form dialog=new Form()){
   dialog.Text="Panel EC11  /  USB port";dialog.ClientSize=new Size(292,98);
   dialog.StartPosition=FormStartPosition.CenterScreen;
   dialog.FormBorderStyle=FormBorderStyle.FixedDialog;dialog.TopMost=true;
   dialog.MinimizeBox=dialog.MaximizeBox=false;
   var msg=new Label(){Text="Default port, e.g. COM3",Left=16,Top=15,AutoSize=true};
   var edit=new TextBox(){Text=Port,Left=16,Top=46,Width=136};
   var save=new Button(){Text="Save",Left=165,Top=44,Width=110,DialogResult=DialogResult.OK};
   dialog.Controls.AddRange(new Control[]{msg,edit,save});dialog.AcceptButton=save;
   if(dialog.ShowDialog()==DialogResult.OK)Set(edit.Text);
  }
 }
 [System.Runtime.InteropServices.DllImport("user32.dll")]static extern bool DestroyIcon(IntPtr hIcon);
 static Icon Badge(){
  using(var bmp=new Bitmap(32,32)){
   using(Graphics g=Graphics.FromImage(bmp)){
    g.SmoothingMode=System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
    g.FillEllipse(Brushes.MediumSpringGreen,1,1,30,30);
    g.FillEllipse(Brushes.MidnightBlue,6,6,20,20);
    using(Pen p=new Pen(Color.MediumSpringGreen,3))g.DrawLine(p,16,16,22,9);
   }
   IntPtr h=bmp.GetHicon();try{return (Icon)Icon.FromHandle(h).Clone();}finally{DestroyIcon(h);}
  }
 }
 static void Run(){
  try{
   var menu=new ContextMenuStrip();
   var state=menu.Items.Add("Panel EC11");state.Enabled=false;
   var audio=menu.Items.Add("Spotify");audio.Enabled=false;
   var sensor=menu.Items.Add("PC");sensor.Enabled=false;
   menu.Items.Add(new ToolStripSeparator());
   var ports=new ToolStripMenuItem("USB port");menu.Items.Add(ports);
   ports.DropDownItems.Add("COM3");
   ports.DropDownOpening+=delegate{
    ports.DropDownItems.Clear();
    string[] names=new string[0];try{names=SerialPort.GetPortNames();}catch(Exception){}
    Array.Sort(names);
    foreach(string item in names){
     string name=item;
     var option=new ToolStripMenuItem(name);option.Checked=name==Port;
     option.Click+=delegate{Set(name);};ports.DropDownItems.Add(option);
    }
    ports.DropDownItems.Add("Enter port...",null,delegate{Custom();});
   };
   menu.Opening+=delegate{
    state.Text=Port+"  /  "+Status;audio.Text=PanelPC.LastAudio;
    sensor.Text=Readings.Enabled?Readings.Info:"PC view: hold for 5 seconds";
    ports.Text="USB port  /  "+Port;
   };
   menu.Items.Add("Reconnect",null,delegate{Interlocked.Increment(ref Revision);});
   menu.Items.Add("Open log folder",null,delegate{System.Diagnostics.Process.Start("explorer.exe",root);});
   menu.Items.Add(new ToolStripSeparator());
   menu.Items.Add("Exit panel",null,delegate{Done=true;Application.ExitThread();});
   using(Icon badge=Badge())
   using(NotifyIcon icon=new NotifyIcon()){
    icon.Icon=badge;icon.Text="EC11 | "+Port;icon.ContextMenuStrip=menu;
    icon.DoubleClick+=delegate{Custom();};icon.Visible=true;
    using(var tick=new System.Windows.Forms.Timer()){
     tick.Interval=700;
     tick.Tick+=delegate{
      if(Done){Application.ExitThread();return;}
      string text="EC11 | "+Port+" | "+Status;
      text=text.Substring(0,Math.Min(62,text.Length));if(icon.Text!=text)icon.Text=text;
     };
     tick.Start();Application.Run();
    }
    icon.Visible=false;
   }
   menu.Dispose();
  }catch(Exception ex){Log(ex.ToString());}
  finally{Done=true;}
 }
 public static void Launch(string initial){
  Directory.CreateDirectory(root);
  if(File.Exists(config))Port=Valid(File.ReadAllText(config))??"COM3";
  if(!String.IsNullOrEmpty(initial))Choose(initial);
  var t=new Thread(Run);t.IsBackground=true;t.SetApartmentState(ApartmentState.STA);t.Start();
 }
}

}
