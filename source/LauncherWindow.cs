using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Diagnostics;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows.Forms;

// Native, keyboard-accessible controls; shared settings and launch path with RecompLauncher.
sealed class LauncherWindow : Form {
 internal static readonly Color Ink=Color.FromArgb(10,15,27), Card=Color.FromArgb(19,29,48),
  Line=Color.FromArgb(43,58,80), TextColor=Color.FromArgb(238,244,255),
  Muted=Color.FromArgb(154,174,201), Blue=Color.FromArgb(79,152,255);
 readonly string root,data;
 readonly ComboBox display,render,window,controller;
 readonly CheckBox fxaa,keyboard;
 readonly Label status;
 readonly Button play;
 readonly Panel options;
 readonly ProgressBar progress;
 readonly Dictionary<string,object> settings;
 bool ready,busy,playing;
 readonly string[] displays={"1920x1080","2560x1440","3840x2160","3440x1440","5120x1440","1280x720"};
 readonly string[] qualities={"720p","1440p","2160p"},windows={"auto","windowed","fullscreen"};
 [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr handle,int attribute,ref int value,int size);
 internal LauncherWindow(string install,string userData) {
  root=install;data=userData;settings=PortableContent.Settings(data);
  Text="Sensible World of Soccer HD Edition";
  ClientSize=new Size(1040,712);AutoScaleDimensions=new SizeF(96,96);AutoScaleMode=AutoScaleMode.Dpi;
  MinimumSize=new Size(1056,751);FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
  StartPosition=FormStartPosition.CenterScreen;BackColor=Ink;ForeColor=TextColor;Font=new Font("Segoe UI",10);
  Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);DoubleBuffered=true;
  var brand=new BrandPanel {AccessibleName="Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix",Location=new Point(0,0),Size=new Size(314,712),Anchor=AnchorStyles.Top|AnchorStyles.Bottom|AnchorStyles.Left};Controls.Add(brand);
  LabelAt(this,"YOUR MATCHDAY, YOUR WAY",346,26,650,23,9,Blue,true);
  LabelAt(this,"Ready for kick-off?",343,52,660,49,27,TextColor,true);
  LabelAt(this,"Set up your game, then take to the pitch.",346,105,650,25,11,Muted,false);
  options=new Panel{Location=new Point(346,151),Size=new Size(660,440),BackColor=Ink};Controls.Add(options);
  var video=new RoundedPanel{Location=new Point(0,0),Size=new Size(660,258),BackColor=Card};options.Controls.Add(video);
  LabelAt(video,"01  /  DISPLAY & GRAPHICS",22,15,610,24,10,Blue,true);
  LabelAt(video,"Display size",22,59,200,25,10,TextColor,false);
  display=Choice(video,229,54,409,new[]{"1920 × 1080   ·   Full HD","2560 × 1440   ·   QHD","3840 × 2160   ·   4K","3440 × 1440   ·   Ultrawide 21:9","5120 × 1440   ·   Super ultrawide 32:9","1280 × 720   ·   HD"},Index(displays,"display","1920x1080"));
  LabelAt(video,"Internal rendering",22,107,200,25,10,TextColor,false);
  render=Choice(video,229,102,409,new[]{"720p   ·   Performance / recommended","1440p   ·   Quality","2160p   ·   Ultra"},Index(qualities,"render","720p"));
  LabelAt(video,"Window mode",22,155,200,25,10,TextColor,false);
  window=Choice(video,229,150,409,new[]{"Automatic","Windowed","Fullscreen"},Index(windows,"window","auto"));
  fxaa=new CheckBox{Text="FXAA edge smoothing",Location=new Point(229,200),Size=new Size(400,29),ForeColor=TextColor,Checked=Bool("fxaa",false),FlatStyle=FlatStyle.Flat};video.Controls.Add(fxaa);
  var input=new RoundedPanel{Location=new Point(0,274),Size=new Size(660,166),BackColor=Card};options.Controls.Add(input);
  LabelAt(input,"02  /  CONTROLS",22,15,610,24,10,Blue,true);
  LabelAt(input,"Controller mode",22,61,200,25,10,TextColor,false);
  controller=Choice(input,229,56,409,new[]{"Any gamepad   ·   Single player","Separate gamepads   ·   Local multiplayer"},Bool("shared_controller",true)?0:1);
  keyboard=new CheckBox{Text="Enable keyboard emulation",Location=new Point(229,106),Size=new Size(400,29),ForeColor=TextColor,Checked=Bool("keyboard",false),FlatStyle=FlatStyle.Flat};input.Controls.Add(keyboard);
  LabelAt(this,"720p lightens GPU load. Ultrawide keeps proportions and side bars.",346,598,660,25,9,Muted,false);
  var guide=ActionButton("Setup guide",346,635,126,42,false);guide.Click+=(s,e)=>Open(Path.Combine(root,"docs","SETUP.html"));
  var saves=ActionButton("Saved games",482,635,138,42,false);saves.Click+=(s,e)=>{var folder=File.Exists(Path.Combine(root,"content.zip"))?Path.Combine(data,"saves"):data;Directory.CreateDirectory(folder);Open(folder);};
  play=ActionButton("PLAY GAME   ›",748,631,258,50,true);AcceptButton=play;play.Click+=async(s,e)=>await Play();
  status=LabelAt(this,"Settings saved automatically",346,684,660,20,8,Muted,false);
  progress=new ProgressBar{Location=new Point(346,680),Size=new Size(660,3),Visible=false,Style=ProgressBarStyle.Marquee};Controls.Add(progress);
  foreach(var combo in new[]{display,render,window,controller})combo.SelectedIndexChanged+=(s,e)=>SaveQuietly();
  fxaa.CheckedChanged+=(s,e)=>SaveQuietly();keyboard.CheckedChanged+=(s,e)=>SaveQuietly();
  FormClosing+=(s,e)=>{if(busy){e.Cancel=true;return;}if(ready)SaveQuietly();};
  ready=true;
 }
 protected override void OnHandleCreated(EventArgs e){base.OnHandleCreated(e);try{int dark=1;DwmSetWindowAttribute(Handle,20,ref dark,4);}catch(DllNotFoundException){}catch(EntryPointNotFoundException){}}
 int Index(string[] values,string key,string fallback){return Math.Max(0,Array.IndexOf(values,PortableContent.Setting(settings,key,fallback)));}
 bool Bool(string key,bool fallback){bool value;return Boolean.TryParse(PortableContent.Setting(settings,key,fallback.ToString()),out value)?value:fallback;}
 static Label LabelAt(Control parent,string text,int x,int y,int width,int height,float size,Color color,bool bold){var label=new Label{Text=text,UseMnemonic=false,Location=new Point(x,y),Size=new Size(width,height),Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular),ForeColor=color,BackColor=Color.Transparent};parent.Controls.Add(label);return label;}
 ComboBox Choice(Control parent,int x,int y,int width,string[] items,int selected){
  var choice=new DarkChoice{Location=new Point(x,y),Size=new Size(width,34),DropDownStyle=ComboBoxStyle.DropDownList,FlatStyle=FlatStyle.Flat,BackColor=Color.FromArgb(28,42,65),ForeColor=TextColor,DrawMode=DrawMode.OwnerDrawFixed,ItemHeight=28};
  choice.Items.AddRange(items);choice.SelectedIndex=selected;
  choice.DrawItem+=(s,e)=>{if(e.Index<0)return;bool active=(e.State&DrawItemState.Selected)!=0;using(var brush=new SolidBrush(active?Color.FromArgb(39,73,118):choice.BackColor))e.Graphics.FillRectangle(brush,e.Bounds);TextRenderer.DrawText(e.Graphics,choice.Items[e.Index].ToString(),choice.Font,new Rectangle(e.Bounds.X+10,e.Bounds.Y,e.Bounds.Width-14,e.Bounds.Height),TextColor,TextFormatFlags.VerticalCenter|TextFormatFlags.EndEllipsis);e.DrawFocusRectangle();};
  parent.Controls.Add(choice);return choice;
 }
 Button ActionButton(string text,int x,int y,int width,int height,bool primary){var button=new RoundedButton(primary){Text=text,Location=new Point(x,y),Size=new Size(width,height),Font=new Font("Segoe UI",primary?12:10,FontStyle.Bold)};Controls.Add(button);return button;}
 void Save(){
  settings["display"]=displays[display.SelectedIndex];settings["render"]=qualities[render.SelectedIndex];settings["window"]=windows[window.SelectedIndex];
  settings["fxaa"]=fxaa.Checked?"true":"false";settings["keyboard"]=keyboard.Checked?"true":"false";settings["shared_controller"]=controller.SelectedIndex==0?"true":"false";
  // Validate through the exact path used for headless RecompLauncher starts.
  Launcher.ConfiguredArguments(root,data,settings,File.Exists(Path.Combine(root,"content.zip")));
  string file=Path.Combine(data,"settings.json"),temp=file+".launcher-next";
  File.WriteAllText(temp,new System.Web.Script.Serialization.JavaScriptSerializer().Serialize(settings),new System.Text.UTF8Encoding(false));
  if(File.Exists(file))File.Replace(temp,file,null);else File.Move(temp,file);
 }
 void SaveQuietly(){if(!ready||busy)return;try{Save();status.Text="Settings saved automatically";status.ForeColor=Muted;}catch(Exception error){status.Text="Could not save settings: "+error.Message;status.ForeColor=Color.Salmon;}}
 void Open(string file){try{Process.Start(new ProcessStartInfo(file){UseShellExecute=true});}catch(Exception error){MessageBox.Show(this,error.Message,"Unable to open",MessageBoxButtons.OK,MessageBoxIcon.Error);}}
 async Task Play(){
  if(busy||playing)return;
  try{
   Save();string original=null;
   if(!File.Exists(Path.Combine(root,"mods","2026-27-menu","game","default.xex"))&&!File.Exists(Path.Combine(data,"build","source.zip"))){
    using(var picker=new OpenFileDialog{Title="Select original SWOS World Xbox 360 LIVE package",Filter="Xbox 360 LIVE package|*.*"}){if(picker.ShowDialog(this)!=DialogResult.OK)return;original=picker.FileName;}
   }
   busy=true;options.Enabled=false;play.Enabled=false;progress.Visible=true;status.Text="Checking game data…";
   if(File.Exists(Path.Combine(root,"content.zip"))){
    await Task.Run(()=>PortableContent.Prepare(root,data,original,message=>{if(!IsDisposed&&IsHandleCreated)BeginInvoke((Action)(()=>status.Text=message.StartsWith("progress 1 ")?"Ready for kick-off": "Preparing HD game data…"));}));
   }else if(!File.Exists(Path.Combine(root,"mods","2026-27-menu","game","default.xex")))throw new Exception("Game data is missing. Use a complete release and select your original Xbox 360 package.");
   var game=Process.Start(Launcher.GameProcess(root,data,Launcher.ConfiguredArguments(root,data,settings,File.Exists(Path.Combine(root,"content.zip")))));
   busy=false;playing=true;play.Text="GAME RUNNING";status.Text="Game running · your settings have been applied";progress.Visible=false;
   await Task.Run(()=>{using(game)game.WaitForExit();});
   playing=false;play.Text="PLAY GAME   ›";status.Text="Ready for another match";
  }catch(Exception error){if(!IsDisposed){status.Text="Unable to start game";MessageBox.Show(this,error.Message,"Unable to start game",MessageBoxButtons.OK,MessageBoxIcon.Error);}}
  finally{busy=false;playing=false;if(!IsDisposed){options.Enabled=true;play.Enabled=true;play.Text="PLAY GAME   ›";progress.Visible=false;}}
 }
 internal static GraphicsPath Round(RectangleF r,float radius){var path=new GraphicsPath();float d=radius*2;path.AddArc(r.X,r.Y,d,d,180,90);path.AddArc(r.Right-d,r.Y,d,d,270,90);path.AddArc(r.Right-d,r.Bottom-d,d,d,0,90);path.AddArc(r.X,r.Bottom-d,d,d,90,90);path.CloseFigure();return path;}
 sealed class DarkChoice:ComboBox{
  protected override void WndProc(ref Message m){base.WndProc(ref m);if(m.Msg==0xF){using(var g=Graphics.FromHwnd(Handle))using(var b=new SolidBrush(BackColor))using(var p=new Pen(Focused?Blue:Line)){
   int arrow=Math.Max(22,Height*3/4);g.FillRectangle(b,Width-arrow,1,arrow-1,Height-2);g.DrawRectangle(p,0,0,Width-1,Height-1);g.SmoothingMode=SmoothingMode.AntiAlias;int cx=Width-arrow/2,cy=Height/2;using(var pen=new Pen(Muted,1.5f)){g.DrawLines(pen,new[]{new Point(cx-4,cy-2),new Point(cx,cy+2),new Point(cx+4,cy-2)});}
  }}}
 }
 sealed class RoundedPanel:Panel{
  internal RoundedPanel(){DoubleBuffered=true;}
  protected override void OnPaintBackground(PaintEventArgs e){e.Graphics.Clear(Ink);e.Graphics.SmoothingMode=SmoothingMode.AntiAlias;using(var p=Round(new RectangleF(0,0,Width-1,Height-1),12))using(var b=new SolidBrush(Card))using(var line=new Pen(Line)){e.Graphics.FillPath(b,p);e.Graphics.DrawPath(line,p);}}
 }
 sealed class RoundedButton:Button{
  readonly bool primary;bool hover;
  internal RoundedButton(bool main){primary=main;FlatStyle=FlatStyle.Flat;FlatAppearance.BorderSize=0;Cursor=Cursors.Hand;SetStyle(ControlStyles.UserPaint|ControlStyles.AllPaintingInWmPaint|ControlStyles.OptimizedDoubleBuffer,true);}
  protected override void OnMouseEnter(EventArgs e){hover=true;Invalidate();base.OnMouseEnter(e);}
  protected override void OnMouseLeave(EventArgs e){hover=false;Invalidate();base.OnMouseLeave(e);}
  protected override void OnPaint(PaintEventArgs e){e.Graphics.Clear(Ink);e.Graphics.SmoothingMode=SmoothingMode.AntiAlias;using(var p=Round(new RectangleF(1,1,Width-3,Height-3),10))using(var b=new SolidBrush(!Enabled?Line:primary?(hover?Color.FromArgb(116,177,255):Blue):(hover?Color.FromArgb(34,49,72):Card)))using(var border=new Pen(Focused?Blue:Line,Focused?2:1)){e.Graphics.FillPath(b,p);if(!primary||Focused)e.Graphics.DrawPath(border,p);}TextRenderer.DrawText(e.Graphics,Text,Font,ClientRectangle,primary?Ink:TextColor,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);}
 }
 sealed class BrandPanel:Panel{
  Image art;
  internal BrandPanel(){DoubleBuffered=true;using(var stream=typeof(LauncherWindow).Assembly.GetManifestResourceStream("swos-brand.png")){if(stream!=null)using(var image=Image.FromStream(stream))art=new Bitmap(image);}}
  protected override void Dispose(bool disposing){if(disposing&&art!=null)art.Dispose();base.Dispose(disposing);}
  protected override void OnPaint(PaintEventArgs e){
   var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
   using(var b=new LinearGradientBrush(ClientRectangle,Color.FromArgb(13,31,57),Color.FromArgb(8,15,29),90))g.FillRectangle(b,ClientRectangle);
   using(var p=new Pen(Color.FromArgb(19,50,82))){for(int y=382;y<Height;y+=44)g.DrawLine(p,0,y,Width,y);g.DrawEllipse(p,-128,393,380,380);g.DrawLine(p,90,380,90,Height);}
   if(art!=null){g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.DrawImage(art,new Rectangle(24,62,266,266));}
   using(var font=new Font("Segoe UI",10,FontStyle.Bold))TextRenderer.DrawText(g,"H D   E D I T I O N",font,new Rectangle(24,348,266,28),Blue,TextFormatFlags.HorizontalCenter);
   using(var font=new Font("Segoe UI",20,FontStyle.Bold))TextRenderer.DrawText(g,"Classic football.\nA sharper edition.",font,new Rectangle(26,405,270,95),TextColor,TextFormatFlags.WordBreak);
   using(var font=new Font("Segoe UI",10))TextRenderer.DrawText(g,"The original spirit.\nHD textures. Modern matchdays.",font,new Rectangle(28,515,262,70),Muted,TextFormatFlags.WordBreak);
   using(var font=new Font("Segoe UI",9))TextRenderer.DrawText(g,"XBOX 360 PC-Port by edremix",font,new Rectangle(28,638,260,26),Muted);
   using(var font=new Font("Segoe UI",8))TextRenderer.DrawText(g,"SWOS HD  ·  Release 1.0.5",font,new Rectangle(28,666,260,22),Muted);
  }
 }
}
