using System.Drawing.Drawing2D;

namespace BeatMochi;

sealed class Frost : ToolStripProfessionalRenderer {
    bool meadow;
    Image? portrait;
    Color tone;
    Color Navy=>meadow?tone:Color.FromArgb(22,37,80);
    Color Red=>meadow?Color.FromArgb(176,74,48):Color.FromArgb(188,36,70);
    Color Ice=>meadow?Color.FromArgb(255,249,231):Color.FromArgb(234,241,255);
    public void Set(bool field,Color ink,Image pet){meadow=field;tone=ink;portrait=pet;}
    public Frost(){RoundedEdges=false;}
    public static void Diamond(Graphics g,Color color,int x,int y,int r){
        using var brush=new SolidBrush(color);
        g.FillPolygon(brush,new Point[]{new(x,y-r),new(x+r,y),new(x,y+r),new(x-r,y)});
    }
    protected override void OnRenderToolStripBackground(ToolStripRenderEventArgs e){
        var r=e.ToolStrip.ClientRectangle;
        if(meadow){
            e.Graphics.Clear(Ice);
            using var dots=new SolidBrush(Color.FromArgb(32,tone));
            for(int x=5;x<r.Width;x+=12)for(int y=5;y<r.Height;y+=12)e.Graphics.FillEllipse(dots,x,y,2,2);
            return;
        }
        using var bg=new LinearGradientBrush(r,Color.White,Color.FromArgb(202,219,246),45);
        e.Graphics.FillRectangle(bg,r);
        using var p=new Pen(Color.FromArgb(20,85,121,195));
        for(int x=-r.Height;x<r.Width;x+=26)e.Graphics.DrawLine(p,x,0,x+r.Height,r.Height);
    }
    protected override void OnRenderImageMargin(ToolStripRenderEventArgs e){}
    protected override void OnRenderToolStripBorder(ToolStripRenderEventArgs e){
        using var p=new Pen(Navy);e.Graphics.DrawRectangle(p,0,0,e.ToolStrip.Width-1,e.ToolStrip.Height-1);
    }
    protected override void OnRenderMenuItemBackground(ToolStripItemRenderEventArgs e){
        if(!e.Item.Selected || !e.Item.Enabled)return;
        if(meadow){
            using var bkg=new SolidBrush(tone);
            var g=e.Graphics;
            g.SmoothingMode=SmoothingMode.AntiAlias;
            int h=e.Item.Height-4,w=e.Item.Width-8;
            g.FillEllipse(bkg,4,2,h,h);g.FillRectangle(bkg,4+h/2,2,w-h+1,h);g.FillEllipse(bkg,4+w-h,2,h,h);
            return;
        }
        using var band=new LinearGradientBrush(e.Item.ContentRectangle,Navy,Color.FromArgb(53,77,149),0f);
        e.Graphics.FillRectangle(band,0,0,e.Item.Width,e.Item.Height);
        using var b=new SolidBrush(Red);e.Graphics.FillRectangle(b,0,0,4,e.Item.Height);
    }
    protected override void OnRenderItemText(ToolStripItemTextRenderEventArgs e){
        if(e.Item is ToolStripLabel){
            var g=e.Graphics;
            if(meadow){
                int width=e.Item.Width,height=e.Item.Height;
                g.SmoothingMode=SmoothingMode.AntiAlias;
                using var sky=new SolidBrush(Color.FromArgb(210,236,230));
                g.FillRectangle(sky,0,0,width,height);
                g.FillEllipse(Brushes.Gold,width-37,7,25,25);
                using var grass=new SolidBrush(Color.FromArgb(174,206,124));
                using var hill=new SolidBrush(Color.FromArgb(118,161,99));
                g.FillEllipse(grass,width/3,height-19,width,52);
                g.FillEllipse(hill,-20,height-14,width,44);
                g.DrawImage(portrait!,new Rectangle(0,0,58,58));
                TextRenderer.DrawText(g,"BeatMochi",e.TextFont,new Point(59,12),tone);
                TextRenderer.DrawText(g,"晴野牧场",e.TextFont,new Point(59,29),Color.FromArgb(61,72,46));
                return;
            }
            using var bg=new LinearGradientBrush(e.Item.ContentRectangle,Navy,Color.FromArgb(65,89,144),0f);
            g.FillRectangle(bg,0,0,e.Item.Width,e.Item.Height);
            int h=e.Item.Height,w=e.Item.Width;
            using var b=new SolidBrush(Color.FromArgb(55,202,221,255));
            g.FillPolygon(b,new Point[]{new(w-99,h),new(w-49,h/2),new(w-39,h*2/3),new(w-12,h/4),new(w,h/2),new(w,h)});
            using var red=new Pen(Red,3);g.DrawLine(red,0,h-2,w,h-2);
            Diamond(g,Red,20,h/2,12);Diamond(g,Navy,20,h/2,8);Diamond(g,Color.Aquamarine,20,h/2,4);
            TextRenderer.DrawText(g,e.Text,e.TextFont,new Point(40,(h-e.TextFont!.Height)/2),Color.White);
            return;
        }
        e.TextColor=!e.Item.Enabled?Color.SlateGray:e.Item.Selected?Color.White:e.Item.Text=="退出"?Red:Navy;
        base.OnRenderItemText(e);
        if(e.Item.Tag is ValueTuple<Color,Color> palette){
            using var light=new SolidBrush(palette.Item1);
            using var dark=new SolidBrush(palette.Item2);
            int x=e.Item.Width-26,y=e.Item.Height/2-5;
            e.Graphics.FillEllipse(dark,x-7,y,11,11);e.Graphics.FillEllipse(light,x,y,11,11);
        }
    }
    protected override void OnRenderArrow(ToolStripArrowRenderEventArgs e){
        e.ArrowColor=e.Item?.Selected==true?Color.White:Navy;base.OnRenderArrow(e);
    }
    protected override void OnRenderItemCheck(ToolStripItemImageRenderEventArgs e){
        var r=e.ImageRectangle;
        if(meadow){
            using var dot=new SolidBrush(e.Item.Selected?Ice:tone);
            e.Graphics.FillEllipse(dot,r.X+r.Width/2-5,r.Y+r.Height/2-5,10,10);
            return;
        }
        Diamond(e.Graphics,e.Item.Selected?Color.Aquamarine:Red,r.X+r.Width/2,r.Y+r.Height/2,7);
    }
    protected override void OnRenderSeparator(ToolStripSeparatorRenderEventArgs e){
        int y=e.Item.Height/2;
        if(meadow){
            using var stitch=new Pen(Color.Tan){DashStyle=DashStyle.Dash};
            e.Graphics.DrawLine(stitch,16,y,e.Item.Width-16,y);
            return;
        }
        e.Graphics.DrawLine(Pens.LightSteelBlue,12,y,e.Item.Width-12,y);
        Diamond(e.Graphics,Red,e.Item.Width/2,y,3);
    }
    public int Number(Form owner,string title,int current,int lo,int hi,string unit){
        using var dialog=new Form{Text=title,StartPosition=FormStartPosition.CenterScreen,BackColor=Ice,
            ForeColor=Navy,ClientSize=new Size(350,172),TopMost=true,ShowInTaskbar=false,
            FormBorderStyle=FormBorderStyle.FixedDialog,MinimizeBox=false,MaximizeBox=false,Font=owner.Font};
        var caption=new Label{Text=title+"   /   "+unit,Bounds=new Rectangle(16,22,180,30)};
        var box=new NumericUpDown{Bounds=new Rectangle(232,17,94,33),Maximum=hi,Minimum=lo,Value=current};
        var slider=new TrackBar{Bounds=new Rectangle(12,57,326,40),Maximum=hi,Minimum=lo,Value=current,TickStyle=TickStyle.None};
        box.ValueChanged+=(_,_)=>slider.Value=(int)box.Value;
        slider.ValueChanged+=(_,_)=>box.Value=slider.Value;
        var ok=new Button{Text="确定",DialogResult=DialogResult.OK,Bounds=new Rectangle(238,115,88,37),BackColor=Navy,ForeColor=Color.White,FlatStyle=FlatStyle.Flat};
        var cancel=new Button{Text="取消",DialogResult=DialogResult.Cancel,Bounds=new Rectangle(140,115,88,37),FlatStyle=FlatStyle.Flat};
        dialog.Controls.AddRange([caption,box,slider,ok,cancel]);dialog.AcceptButton=ok;dialog.CancelButton=cancel;
        return dialog.ShowDialog(owner)==DialogResult.OK?(int)box.Value:current;
    }
}
