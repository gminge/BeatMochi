using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

namespace BeatMochi;

// UpdateLayeredWindow retains per-pixel alpha without a background color key.
sealed class Surface : IDisposable {
    [StructLayout(LayoutKind.Sequential)]
    struct Blend {public byte Operation,Flags,Alpha,Format;}
    [DllImport("user32.dll",SetLastError=true)]
    static extern bool UpdateLayeredWindow(IntPtr hwnd,IntPtr dest,ref Point pos,ref Size size,
        IntPtr src,ref Point origin,uint key,ref Blend blend,uint flags);
    [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr dc);
    [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc,IntPtr obj);
    [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr dc);
    [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr obj);
    readonly Bitmap layer;
    public readonly Graphics G;
    public Surface(Size size){
        layer=new Bitmap(size.Width,size.Height,PixelFormat.Format32bppPArgb);
        G=Graphics.FromImage(layer);
        G.SmoothingMode=SmoothingMode.AntiAlias;
        G.InterpolationMode=InterpolationMode.HighQualityBilinear;
        G.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
    }
    public void Present(IntPtr window,Point position){
        var dc=CreateCompatibleDC(IntPtr.Zero);
        var bitmap=layer.GetHbitmap(Color.FromArgb(0));
        var prev=SelectObject(dc,bitmap);
        try{
            var blend=new Blend{Alpha=255,Format=1};
            var size=layer.Size;
            var origin=Point.Empty;
            UpdateLayeredWindow(window,IntPtr.Zero,ref position,ref size,dc,ref origin,0,ref blend,2);
        }finally{
            SelectObject(dc,prev);DeleteObject(bitmap);DeleteDC(dc);
        }
    }
    public void Save(string name)=>layer.Save(name,ImageFormat.Png);
    public void Dispose(){G.Dispose();layer.Dispose();}
}

sealed class Settings {
    public string Avatar {get;set;}="Sheep";
    public bool Meadow {get;set;}=true;
    public bool PaletteSet {get;set;}
    public int Size {get;set;}=180;
    public int Power {get;set;}=100;
    public int Accent {get;set;}=Color.FromArgb(121,239,208).ToArgb();
    public bool Drag {get;set;}=true;
    public bool Left {get;set;}
    public int[] Order {get;set;}=[0,1,2,3,4];
    public bool[] Visible {get;set;}=[true,true,false,false,true];
    public int? X {get;set;}
    public int? Y {get;set;}
    public static readonly string Folder=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"BeatPet");
    static string FileName=>Path.Combine(Folder,"settings.json");
    public static Settings Read(){
        try{
            var s=System.Text.Json.JsonSerializer.Deserialize<Settings>(File.ReadAllText(FileName))!;
            if(s.Visible.Length==5 && s.Order.Order().SequenceEqual(Enumerable.Range(0,5))){
                s.Size=Math.Clamp(s.Size,80,500);s.Power=Math.Clamp(s.Power,0,160);
                return s;
            }
        }catch(Exception){}
        return new();
    }
    public void Save(){
        try{
            Directory.CreateDirectory(Folder);
            File.WriteAllText(FileName+".tmp",System.Text.Json.JsonSerializer.Serialize(this));
            File.Move(FileName+".tmp",FileName,true);
        }catch(IOException){}catch(UnauthorizedAccessException){}
    }
}
