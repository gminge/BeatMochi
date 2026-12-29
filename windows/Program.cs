using System.Drawing.Drawing2D;
using System.Reflection;
using Windows.Media.Control;
using Windows.ApplicationModel;

namespace BeatMochi;

sealed class Pet : Form {
    static readonly string[] Labels=["正在播放","频谱","波形","音量","主频音名"];
    readonly Settings cfg;
    readonly Sound sound=new();
    readonly System.Windows.Forms.Timer ticks=new(){Interval=33};
    readonly ContextMenuStrip menu=new(){ImageScalingSize=new(30,30)};
    readonly NotifyIcon tray=new();
    readonly Dictionary<string,string> names=[];
    readonly Dictionary<string,(Color accent,Color ink)> colors=[];
    readonly Frost style=new();
    readonly Dictionary<string,Bitmap> previews=[];
    readonly Font small=new("Microsoft YaHei UI",12,FontStyle.Bold,GraphicsUnit.Pixel),
        normal=new("Microsoft YaHei UI",14,FontStyle.Bold,GraphicsUnit.Pixel),
        large=new("Segoe UI",25,FontStyle.Bold,GraphicsUnit.Pixel);
    readonly StringFormat format=new(){Trimming=StringTrimming.EllipsisCharacter,FormatFlags=StringFormatFlags.NoWrap};
    Bitmap picture;
    Surface? surface;
    int space;
    float centerOffset;
    float zoom=1;
    Point? anchor;
    long nextPlayer;
    string title="",player="";
    bool fetching,closing;
    GlobalSystemMediaTransportControlsSessionManager? manager;
    protected override CreateParams CreateParams {
        get {var cp=base.CreateParams;cp.ExStyle|=0x80000|0x80;return cp;}
    }
    protected override bool ShowWithoutActivation=>true;
    static Stream Resource(string file)=>typeof(Pet).Assembly.GetManifestResourceStream(file)??throw new IOException(file);
    static Bitmap LoadPic(string id){
        using var stream=Path.IsPathRooted(id)?File.OpenRead(id):Resource(id+"_Mascot_Preview.png");
        using var image=Image.FromStream(stream);
        return new Bitmap(image);
    }
    public Pet(bool test){
        cfg=test?new Settings():Settings.Read();
        Text="BeatMochi 音乐桌宠";FormBorderStyle=FormBorderStyle.None;TopMost=true;
        ShowInTaskbar=false;StartPosition=FormStartPosition.Manual;AutoScaleMode=AutoScaleMode.None;
        Font=new Font("Microsoft YaHei UI",10);
        using var reader=new StreamReader(Resource("presets.txt"));
        while(reader.ReadLine() is string line){
            var pair=line.Split(' ');names.Add(pair[0],pair[1]);
            colors.Add(pair[0],(ColorTranslator.FromHtml(pair[2]),ColorTranslator.FromHtml(pair[3])));
            using var raw=LoadPic(pair[0]);
            previews[pair[0]]=new Bitmap(raw,30,30);
        }
        if(!Path.IsPathRooted(cfg.Avatar) && !names.ContainsKey(cfg.Avatar))cfg.Avatar="Sheep";
        try{picture=LoadPic(cfg.Avatar);}catch{picture=LoadPic("Sheep");cfg.Avatar="Sheep";}
        if(!cfg.PaletteSet && colors.TryGetValue(cfg.Avatar,out var palette))cfg.Accent=palette.accent.ToArgb();
        cfg.PaletteSet=true;
        menu.Renderer=style;
        menu.Font=Font;
        menu.Opening+=(_,_)=>BuildMenu();
        BuildMenu();ContextMenuStrip=menu;
        if(test)return;
        tray.Text=Text;tray.Icon=Icon.ExtractAssociatedIcon(Environment.ProcessPath!)??SystemIcons.Application;
        tray.ContextMenuStrip=menu;tray.DoubleClick+=(_,_)=>ResetPosition();tray.Visible=true;
        ResizePet(true);
        ticks.Tick+=(_,_)=>{
            sound.Connect();sound.Tick();
            ticks.Interval=sound.Level==0 && Math.Abs(sound.Bounce)<.001?80:33;
            if(Environment.TickCount64>=nextPlayer && !fetching){
                nextPlayer=Environment.TickCount64+1600;PollPlayer();
            }
            Draw();surface!.Present(Handle,Location);
        };
        Shown+=(_,_)=>ticks.Start();
        FormClosed+=(_,_)=>{
            closing=true;ticks.Stop();tray.Visible=false;tray.Dispose();
            sound.Dispose();surface?.Dispose();picture.Dispose();
            foreach(var img in previews.Values)img.Dispose();
        };
    }
    async void PollPlayer(){
        fetching=true;
        try{
            manager??=await GlobalSystemMediaTransportControlsSessionManager.RequestAsync();
            var session=manager.GetCurrentSession();
            if(session==null){title=player="";return;}
            bool playing=session.GetPlaybackInfo()?.PlaybackStatus==GlobalSystemMediaTransportControlsSessionPlaybackStatus.Playing;
            if(!playing){
                foreach(var candidate in manager.GetSessions()){
                    if(candidate.GetPlaybackInfo()?.PlaybackStatus!=GlobalSystemMediaTransportControlsSessionPlaybackStatus.Playing)continue;
                    session=candidate;playing=true;break;
                }
            }
            var meta=await session.TryGetMediaPropertiesAsync();
            string app=session.SourceAppUserModelId;
            try{app=AppInfo.GetFromAppUserModelId(app).DisplayInfo.DisplayName;}catch{}
            if(closing)return;
            if(app.EndsWith(".exe",StringComparison.OrdinalIgnoreCase))app=Path.GetFileNameWithoutExtension(app);
            player=(playing?"▶  ":"Ⅱ  ")+app;
            title=meta.Title+(string.IsNullOrWhiteSpace(meta.Artist)?"":" · "+meta.Artist);
        }catch{player=title="";manager=null;}
        finally{fetching=false;}
    }
    void ResetPosition(){cfg.X=cfg.Y=null;ResizePet(true);Save();}
    void Save(){cfg.X=Left;cfg.Y=Top;cfg.Save();}
    void ResizePet(bool initial=false){
        var region=initial&&cfg.X.HasValue?Screen.FromPoint(new Point(cfg.X.Value,cfg.Y??0)).WorkingArea:
            initial?Screen.PrimaryScreen!.WorkingArea:Screen.FromControl(this).WorkingArea;
        int oldCenter=Left+(int)centerOffset;
        int oldBottom=Bottom;
        var w=(int)Math.Ceiling(cfg.Size*Math.Min(2.25,1+.00912*cfg.Power));
        var h=Math.Max((int)Math.Ceiling(cfg.Size*(1+.0128*cfg.Power)),cfg.Visible.Count(x=>x)*65);
        int cards=cfg.Visible.Any(x=>x)?206:0;
        zoom=Math.Min(1f,Math.Min((float)region.Width/(w+cards+12),(float)region.Height/(h+12)));
        space=w;
        var size=new Size((int)Math.Ceiling((w+cards+12)*zoom),(int)Math.Ceiling((h+12)*zoom));
        centerOffset=(6+w*.5f+(cfg.Left?cards:0))*zoom;
        int x=initial?cfg.X??region.Right-size.Width-24:oldCenter-(int)centerOffset;
        int y=initial?cfg.Y??region.Bottom-size.Height-24:oldBottom-size.Height;
        Bounds=new Rectangle(Math.Clamp(x,region.Left,Math.Max(region.Left,region.Right-size.Width)),
            Math.Clamp(y,region.Top,Math.Max(region.Top,region.Bottom-size.Height)),size.Width,size.Height);
        surface?.Dispose();surface=new Surface(size);
    }
    void SelectPet(string id){
        try{
            var next=LoadPic(id);picture.Dispose();picture=next;cfg.Avatar=id;
            if(colors.TryGetValue(id,out var palette))cfg.Accent=palette.accent.ToArgb();
        }catch{MessageBox.Show(this,"无法读取图片，请选择 PNG、JPEG、BMP 或 GIF 文件。","BeatMochi");}
    }
    void BuildMenu(){
        style.Set(cfg.Meadow,colors.GetValueOrDefault(cfg.Avatar,colors["Sheep"]).ink,picture);
        while(menu.Items.Count>0)menu.Items[0].Dispose();
        menu.Items.Add(new ToolStripLabel("桌宠设置   /   BEATMOCHI"){AutoSize=false,Size=new Size(202,cfg.Meadow?60:46),Margin=Padding.Empty});
        ToolStripMenuItem Item(string text,Action? action=null,bool check=false,ToolStripMenuItem? parent=null){
            var item=new ToolStripMenuItem(text){Checked=check,Padding=new Padding(0,5,0,5)};
            if(action!=null)item.Click+=(_,_)=>{action();if(!closing){ResizePet();Save();}};
            if(parent!=null)parent.DropDown.Renderer=style;
            (parent?.DropDownItems??menu.Items).Add(item);
            return item;
        }
        void Sep()=>menu.Items.Add(new ToolStripSeparator());
        var gallery=Item("预设形象");
        foreach(var (id,label) in names){
            var option=Item((cfg.Avatar==id?"✓   ":"")+label,()=>SelectPet(id),false,gallery);
            option.Tag=colors[id];option.Image=previews[id];option.ImageScaling=ToolStripItemImageScaling.None;
        }
        gallery.DropDown.ImageScalingSize=new Size(30,30);
        Item("选择本地图片…",()=>{
            using var picker=new OpenFileDialog{Filter="图片|*.png;*.jpg;*.jpeg;*.bmp;*.gif|全部文件|*.*"};
            if(picker.ShowDialog(this)==DialogResult.OK)SelectPet(picker.FileName);
        });
        var themes=Item("界面主题");
        Item("Luma",()=>cfg.Meadow=true,cfg.Meadow,themes);
        Item("Echo",()=>cfg.Meadow=false,!cfg.Meadow,themes);
        Sep();
        var sizes=Item($"桌宠大小（{cfg.Size} px）");
        foreach(int px in new[]{80,120,180,240,320,400,500})Item(px+" px",()=>cfg.Size=px,cfg.Size==px,sizes);
        Item("自定义大小…",()=>cfg.Size=style.Number(this,"桌宠大小",cfg.Size,80,500,"px"),false,sizes);
        Item($"伸缩幅度（{cfg.Power}%）",()=>cfg.Power=style.Number(this,"伸缩幅度",cfg.Power,0,160,"%"));
        Item("允许左键拖动",()=>cfg.Drag=!cfg.Drag,cfg.Drag);
        Item("恢复默认位置",ResetPosition);
        Sep();
        foreach(int i in cfg.Order)Item(Labels[i],()=>cfg.Visible[i]=!cfg.Visible[i],cfg.Visible[i]);
        Sep();
        var order=Item("将组件移到顶部");
        foreach(int i in cfg.Order.Where(i=>cfg.Visible[i]))Item(Labels[i],()=>cfg.Order=[i,..cfg.Order.Where(j=>j!=i)],false,order);
        order.Enabled=order.HasDropDownItems;
        Item(cfg.Left?"组件移到右侧":"组件移到左侧",()=>cfg.Left=!cfg.Left);
        Item("组件配色…",()=>{
            using var picker=new ColorDialog{Color=Color.FromArgb(cfg.Accent),FullOpen=true};
            if(picker.ShowDialog(this)==DialogResult.OK)cfg.Accent=picker.Color.ToArgb();
        });
        Item("重新连接音频输出",()=>sound.Connect(true));
        Sep();Item("退出",Close);
    }
    protected override void OnMouseDown(MouseEventArgs e){
        base.OnMouseDown(e);if(cfg.Drag&&e.Button==MouseButtons.Left)anchor=e.Location;
    }
    protected override void OnMouseMove(MouseEventArgs e){
        base.OnMouseMove(e);
        if(anchor is Point a && e.Button==MouseButtons.Left)Location=new Point(Left+e.X-a.X,Top+e.Y-a.Y);
    }
    protected override void OnMouseUp(MouseEventArgs e){
        base.OnMouseUp(e);if(anchor!=null){anchor=null;Save();}
    }
    void Draw(){
        var g=surface!.G;
        g.ResetTransform();g.Clear(Color.Transparent);g.ScaleTransform(zoom,zoom);
        float bottom=Height/zoom-6;
        float t=(float)(cfg.Power*.01*sound.Bounce);
        float sy=Math.Max(.24f,1+t*(t<0?1.6f:1.28f));
        float sx=t<0 ? Math.Min(2.25f,1-2.4f*t) : 1/(1+1.15f*t);
        float unit=(float)cfg.Size/Math.Max(picture.Width,picture.Height);
        float w=picture.Width*unit*sx,h=picture.Height*unit*sy;
        int count=cfg.Visible.Count(x=>x);
        float mid=6+space*.5f+(cfg.Left&&count>0?206:0);
        g.DrawImage(picture,mid-w/2,bottom-h,w,h);
        g.TranslateTransform(cfg.Left?6:space+16,(Height/zoom-count*65)/2);
        var accent=Color.FromArgb(cfg.Accent);
        using var edge=new SolidBrush(Color.FromArgb(175,10,11,32));
        using var fill=new SolidBrush(accent);
        void TextAt(string s,int x,int y,int width,Font font,Color color){
            var r=new RectangleF(x,y,width,font.Height+6);
            foreach(var d in new[]{new Point(-1,0),new Point(1,0),new Point(0,-1),new Point(0,1),new Point(0,2)}){
                var b=r;b.Offset(d.X,d.Y);g.DrawString(s,font,edge,b,format);
            }
            using var text=new SolidBrush(color);g.DrawString(s,font,text,r,format);
        }
        foreach(int i in cfg.Order){
            if(!cfg.Visible[i])continue;
            switch(i){
            case 0:
                TextAt(player==""?"系统音频":player,10,5,184,small,accent);
                TextAt(!sound.Online?"等待音频连接":title!=""?title:sound.Level>0?"正在播放":"等待播放",10,25,184,normal,Color.White);break;
            case 1:
                using(var outline=new Pen(edge,6){StartCap=LineCap.Round,EndCap=LineCap.Round})
                using(var bar=new Pen(accent,4){StartCap=LineCap.Round,EndCap=LineCap.Round})
                for(int k=0;k<24;k++){
                    float l=1+sound.Bars[k]*20;int x=15+k*7;
                    g.DrawLine(outline,x,29-l,x,29+l);g.DrawLine(bar,x,29-l,x,29+l);
                }break;
            case 2:
                var path=sound.Wave.Select((v,k)=>new PointF(12+k,29-21*v)).ToArray();
                using(var back=new Pen(edge,4){LineJoin=LineJoin.Round})g.DrawLines(back,path);
                using(var line=new Pen(accent,2){LineJoin=LineJoin.Round})g.DrawLines(line,path);break;
            case 3:
                TextAt("音量",10,5,65,small,Color.White);TextAt($"{sound.Db:F1} dBFS",90,5,104,small,accent);
                for(int k=0;k<28;k++)g.FillRectangle(k<sound.Level*28?fill:edge,14+k*6,31,4,12);
                break;
            case 4:
                TextAt(sound.Note,10,11,90,large,accent);TextAt("主频",102,5,78,small,Color.White);
                TextAt(sound.Hz>0?$"{sound.Hz:F0} Hz":"— Hz",102,24,96,normal,Color.White);break;
            }
            g.TranslateTransform(0,65);
        }
    }
    public void Test(){
        if(names.Count!=14)throw new Exception("catalog");
        foreach(var id in names.Keys){using var img=LoadPic(id);if(img.Width!=1254)throw new Exception(id);}
        cfg.Visible=[true,true,true,true,true];ResizePet(true);
        SelectPet("Sheep");
        var data=new float[4096];
        sound.Analyze(data,48000);if(sound.Level!=0)throw new Exception("silence");
        for(int i=0;i<data.Length;i++)data[i]=(float)(.5*Math.Sin(2*Math.PI*440*i/48000));
        sound.Analyze(data,48000);sound.Analyze(data,48000);
        if(sound.Note!="A4"||Math.Abs(sound.Hz-440)>1||sound.Bounce!=0)throw new Exception("spectrum");
        for(int i=0;i<data.Length;i++)data[i]=(float)(.5*Math.Sin(2*Math.PI*80*i/48000));
        for(int i=0;i<60;i++){
            sound.Analyze(data,48000);
            if((i==2 && sound.Bounce>-.17)||(i==6 && sound.Bounce<.5)||(i>13 && sound.Bounce!=0))
                throw new Exception("rhythm");
        }
        Draw();surface!.Save("preview.png");
        menu.PerformLayout();using var imgMenu=new Bitmap(menu.Width,menu.Height);
        menu.DrawToBitmap(imgMenu,menu.ClientRectangle);imgMenu.Save("menu.png");
    }
    [STAThread]static int Main(string[] args){
        bool test=args.Contains("--test");
        Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
        try{
            Application.SetHighDpiMode(HighDpiMode.SystemAware);Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            using var pet=new Pet(test);
            if(test){pet.Test();File.WriteAllText("check.txt","ok");}
            else Application.Run(pet);
            return 0;
        }catch(Exception e){
            if(test)File.WriteAllText("check.txt",e.ToString());
            else {if(args.Contains("--diagnose"))File.WriteAllText("failure.txt",e.ToString());else MessageBox.Show(e.Message,"BeatMochi");}
            return 1;
        }
    }
}
