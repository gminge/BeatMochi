package app.beatpet.mobile;

import android.app.*;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.*;
import static android.Manifest.permission.*;

public class Main extends Activity {
    int INK,RED,PAPER;
    boolean meadow;
    final java.util.Map<String,String[]> presets=new java.util.LinkedHashMap<>();
    GradientDrawable shape(int fill,int radius){
        GradientDrawable d=new GradientDrawable();d.setColor(fill);
        d.setCornerRadius(meadow?dp(radius):0);return d;
    }
    class Pasture extends FrameLayout{
        Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
        Pasture(){super(Main.this);setWillNotDraw(false);setBackground(shape(0xffd2ece6,20));setClipToOutline(true);}
        @Override protected void onDraw(Canvas c){
            super.onDraw(c);
            int w=getWidth(),h=getHeight();
            paint.setColor(0xffffd468);c.drawCircle(w-dp(38),dp(25),dp(15),paint);
            paint.setColor(0xffaccc83);c.drawOval(w*.23f,h*.64f,w*1.25f,h*1.4f,paint);
            paint.setColor(0xff719f65);c.drawOval(-w*.25f,h*.76f,w*.8f,h*1.45f,paint);
            paint.setColor(0xfffff1c4);
            for(int i=0;i<6;i++)c.drawCircle(w*(.32f+i*.1f),h-dp(4+i%3*3),dp(2),paint);
        }
    }
    SharedPreferences prefs;
    LinearLayout page;
    ScrollView scroll;
    TextView summary;
    int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
    TextView text(String s,int size,int color){
        TextView t=new TextView(this);
        t.setText(s);t.setTextSize(size);t.setTextColor(color);
        t.setPadding(dp(8),dp(8),dp(8),dp(8));
        return t;
    }
    void heading(String s){
        TextView h=text((meadow?"✿   ":"◆   ")+s,17,INK);h.setTypeface(Typeface.SERIF,Typeface.BOLD);
        h.setPadding(dp(8),dp(18),0,dp(8));page.addView(h);
    }
    Button button(String s,View.OnClickListener action){
        Button b=new Button(this);b.setText(s);b.setTextSize(15);b.setAllCaps(false);
        b.setBackground(shape(INK,16));b.setTextColor(Color.WHITE);b.setOnClickListener(action);
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,dp(48));lp.bottomMargin=dp(6);
        page.addView(b,lp);return b;
    }
    void toggle(String key,String label,boolean initial){
        CheckBox box=new CheckBox(this);box.setText(label);box.setTextColor(INK);
        box.setButtonTintList(android.content.res.ColorStateList.valueOf(INK));box.setChecked(prefs.getBoolean(key,initial));
        box.setOnCheckedChangeListener((v,on)->prefs.edit().putBoolean(key,on).apply());
        page.addView(box);
    }
    void slider(String key,String label,int min,int max,int initial,String unit){
        int current=prefs.getInt(key,initial);
        TextView title=text(label+"    "+current+unit,15,INK);page.addView(title);
        SeekBar bar=new SeekBar(this);bar.setProgressTintList(android.content.res.ColorStateList.valueOf(INK));bar.setThumbTintList(android.content.res.ColorStateList.valueOf(INK));bar.setMin(min);bar.setMax(max);bar.setProgress(current);
        bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            public void onProgressChanged(SeekBar b,int n,boolean user){title.setText(label+"    "+n+unit);}
            public void onStartTrackingTouch(SeekBar b){}
            public void onStopTrackingTouch(SeekBar b){prefs.edit().putInt(key,b.getProgress()).apply();}
        });
        page.addView(bar,-1,dp(42));
    }
    void message(String s){Toast.makeText(this,s,Toast.LENGTH_LONG).show();}
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        prefs=getSharedPreferences("pet",MODE_PRIVATE);
        try(BufferedReader reader=new BufferedReader(new InputStreamReader(getAssets().open("presets.txt")))){
            String line;
            while((line=reader.readLine())!=null){
                String[] pair=line.split(" ");presets.put(pair[0],pair);
            }
        }catch(IOException ex){throw new IllegalStateException(ex);}
        String id=prefs.getString("pet","Sheep");
        if(!id.equals("custom")&&!presets.containsKey(id)){
            id="Sheep";prefs.edit().putString("pet",id).remove("color").apply();
        }
        if(!prefs.getBoolean("paletteSet",false)){
            SharedPreferences.Editor edit=prefs.edit().putBoolean("paletteSet",true);
            if(presets.containsKey(id)&&prefs.getInt("color",0xff79efd0)==0xff79efd0)
                edit.putInt("color",Color.parseColor(presets.get(id)[2]));
            edit.apply();
        }
        scroll=new ScrollView(this);
        scroll.setOnApplyWindowInsetsListener((v,i)->{
            v.setPadding(i.getSystemWindowInsetLeft(),i.getSystemWindowInsetTop(),i.getSystemWindowInsetRight(),i.getSystemWindowInsetBottom());return i;
        });
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR|View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
        setContentView(scroll);build();
    }
    void build(){
        int y=scroll.getScrollY();
        scroll.removeAllViews();page=new LinearLayout(this);page.setOrientation(LinearLayout.VERTICAL);
        page.setPadding(dp(16),dp(16),dp(16),dp(28));scroll.addView(page);
        String selected=prefs.getString("pet","Sheep");
        String[] current=presets.getOrDefault(selected,presets.get("Sheep"));
        meadow=prefs.getBoolean("meadow",true);
        INK=meadow?Color.parseColor(current[3]):0xff172750;
        PAPER=meadow?0xfffff9e7:0xffedf3ff;
        RED=meadow?0xffa74b36:0xffb42549;
        scroll.setBackgroundColor(PAPER);
        ImageView hero=new ImageView(this);
        if(meadow){
            Pasture scene=new Pasture();
            scene.addView(hero,new FrameLayout.LayoutParams(dp(88),dp(88),Gravity.BOTTOM|Gravity.LEFT));
            TextView title=text("BeatMochi",22,INK);title.setTypeface(Typeface.DEFAULT_BOLD);
            title.setPadding(dp(92),dp(10),0,0);scene.addView(title);
            TextView sub=text("Luma   /   "+(selected.equals("custom")?"自定义":current[1]),12,0xff38543d);
            sub.setPadding(dp(94),dp(40),0,0);scene.addView(sub);
            page.addView(scene,-1,dp(92));
        }else{
            TextView title=text("  BeatMochi   /   音乐桌宠",22,Color.WHITE);
            title.setTypeface(Typeface.SERIF,Typeface.BOLD);
            title.setBackground(new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,new int[]{INK,0xff384f95}));
            page.addView(title);
        }
        summary=text("",14,INK);page.addView(summary);
        LinearLayout themes=new LinearLayout(this);page.addView(themes);
        for(boolean field:new boolean[]{true,false}){
            TextView t=text(field?"Luma":"Echo",14,field==meadow?Color.WHITE:INK);
            t.setBackground(shape(field==meadow?INK:Color.WHITE,14));t.setGravity(Gravity.CENTER);
            t.setOnClickListener(v->{prefs.edit().putBoolean("meadow",field).apply();build();});
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,dp(40),1);
            lp.setMargins(dp(2),0,dp(2),dp(10));themes.addView(t,lp);
        }
        button("开启桌宠并返回桌面",v->startPet());
        button("关闭桌宠",v->stopService(new Intent(this,Overlay.class))).setBackground(shape(RED,16));
        heading("预设形象");
        try{
            LinearLayout row=null;int i=0;
            for(String[] pair:presets.values()){
                if(i++%4==0){row=new LinearLayout(this);page.addView(row);}
                String id=pair[0];int accent=Color.parseColor(pair[2]);
                LinearLayout tile=new LinearLayout(this);tile.setOrientation(LinearLayout.VERTICAL);
                tile.setBackground(shape(selected.equals(id)?INK:Color.WHITE,14));
                ImageView avatar=new ImageView(this);
                try(InputStream stream=getAssets().open("imgg/"+id+".png")){
                    BitmapFactory.Options thumb=new BitmapFactory.Options();
                    thumb.inSampleSize=4;
                    Bitmap icon=BitmapFactory.decodeStream(stream,null,thumb);
                    avatar.setImageBitmap(icon);
                    if(selected.equals(id))hero.setImageBitmap(icon);
                }
                tile.addView(avatar,-1,dp(78));
                TextView name=text(pair[1],13,selected.equals(id)?Color.WHITE:INK);
                name.setSingleLine(true);name.setAutoSizeTextTypeUniformWithConfiguration(8,13,1,android.util.TypedValue.COMPLEX_UNIT_SP);name.setPadding(0,0,0,dp(7));name.setGravity(Gravity.CENTER);tile.addView(name);
                View stripe=new View(this);stripe.setBackground(shape(accent,2));
                LinearLayout.LayoutParams band=new LinearLayout.LayoutParams(dp(32),dp(4));band.gravity=Gravity.CENTER;band.bottomMargin=dp(6);
                tile.addView(stripe,band);
                tile.setOnClickListener(v->{prefs.edit().putString("pet",id).putInt("color",accent).apply();build();});
                LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-2,1);lp.setMargins(3,3,3,3);
                row.addView(tile,lp);
            }
            while(i%4!=0){row.addView(new Space(this),new LinearLayout.LayoutParams(0,1,1));i++;}
        }catch(IOException e){message("无法加载预设");}
        if(meadow&&selected.equals("custom")){
            BitmapFactory.Options opt=new BitmapFactory.Options();opt.inSampleSize=4;
            hero.setImageBitmap(BitmapFactory.decodeFile(getFileStreamPath("custom.png").getPath(),opt));
        }
        button(selected.equals("custom")?"已选本地图片 · 更换":"从手机选择图片",v->{
            Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("image/*").addCategory(Intent.CATEGORY_OPENABLE);
            try{startActivityForResult(pick,12);}catch(ActivityNotFoundException ex){message("没有可用的文件选择器");}
        });
        heading("外观与律动");
        slider("size","桌宠大小",48,200,110," dp");
        slider("power","伸缩幅度",0,160,100,"%");
        toggle("drag","允许拖动（关闭后触摸穿透）",true);
        button("恢复右侧位置",v->prefs.edit().remove("x").remove("y").apply());
        heading("音乐组件");
        String[] labels={"正在播放","频谱","波形","音量","主频音名"};
        for(int k=0;k<labels.length;k++)toggle("card"+k,labels[k],k==0||k==1||k==4);
        button("将组件移到顶部",v->{
            new AlertDialog.Builder(this).setTitle("置顶并显示组件").setItems(labels,(dialog,index)->{
                String id=String.valueOf(index);
                String order=prefs.getString("order","01234");
                prefs.edit().putString("order",id+order.replace(id,"")).putBoolean("card"+index,true).apply();
                build();
            }).show();
        });
        toggle("left","组件放在左侧",true);
        LinearLayout palette=new LinearLayout(this);page.addView(palette);
        for(int color:new int[]{Color.parseColor(current[2]),0xff79efd0,0xff58cfff,0xffa78bfa,0xffff83ad,0xffffb74b,Color.WHITE}){
            TextView swatch=text(prefs.getInt("color",0xffd1a2ef)==color?"✓":"",18,INK);
            swatch.setGravity(Gravity.CENTER);swatch.setBackgroundColor(color);
            swatch.setOnClickListener(v->{prefs.edit().putInt("color",color).apply();build();});
            palette.addView(swatch,new LinearLayout.LayoutParams(0,dp(44),1));
        }
        heading("权限与隐私");
        page.addView(text("设置页会暂时隐藏桌宠，退出设置后恢复。音频可视化需要系统的录音权限，只分析播放输出，不录制麦克风或保存音频。部分设备不支持全局可视化。",14,INK));
        button("管理悬浮窗",v->overlaySettings());
        button("申请音频权限",v->requestPermissions(new String[]{RECORD_AUDIO},2));
        if(Build.VERSION.SDK_INT>=33)button("允许显示运行通知",v->requestPermissions(new String[]{POST_NOTIFICATIONS},2));
        page.addView(text("可选：开启通知使用权以识别播放器和曲名。该权限范围较广，桌宠仅查询媒体会话，不读取通知正文。",14,INK));
        button("管理播放器识别",v->{
            try{startActivity(new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS));}
            catch(ActivityNotFoundException e){message("请在系统设置中查找通知使用权");}
        });
        status();scroll.post(()->scroll.scrollTo(0,y));
    }
    void status(){
        summary.setText((Settings.canDrawOverlays(this)?"悬浮窗已授权":"请先允许悬浮窗")+"  ·  "+
            (checkSelfPermission(RECORD_AUDIO)==0?"音频已授权":"未授权音频"));
    }
    @Override protected void onStart(){super.onStart();Overlay.settingsOpen=true;}
    @Override protected void onStop(){Overlay.settingsOpen=false;super.onStop();}
    @Override public void onResume(){super.onResume();status();}
    void overlaySettings(){
        try{startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,Uri.parse("package:"+getPackageName())));}
        catch(ActivityNotFoundException e){message("请在设置里允许显示在其他应用上层");}
    }
    void startPet(){
        if(!Settings.canDrawOverlays(this)){message("允许悬浮窗后，请返回再点开启");overlaySettings();return;}
        if(checkSelfPermission(RECORD_AUDIO)!=0){requestPermissions(new String[]{RECORD_AUDIO},1);return;}
        runPet();
    }
    void runPet(){
        try{
            startForegroundService(new Intent(this,Overlay.class));
            moveTaskToBack(true);
        }
        catch(RuntimeException ex){message("无法启动悬浮窗，请检查系统限制");}
    }
    @Override public void onRequestPermissionsResult(int code,String[] names,int[] results){
        super.onRequestPermissionsResult(code,names,results);status();
        if(code==1 && results.length>0)runPet();
    }
    @Override protected void onActivityResult(int req,int result,Intent data){
        super.onActivityResult(req,result,data);
        if(req!=12||result!=RESULT_OK||data==null||data.getData()==null)return;
        Uri uri=data.getData();
        try{
            BitmapFactory.Options opt=new BitmapFactory.Options();opt.inJustDecodeBounds=true;
            try(InputStream in=getContentResolver().openInputStream(uri)){BitmapFactory.decodeStream(in,null,opt);}
            if(opt.outWidth<=0||opt.outHeight<=0)throw new IOException();
            opt.inJustDecodeBounds=false;opt.inSampleSize=1;
            while(Math.max(opt.outWidth,opt.outHeight)/opt.inSampleSize>1500)opt.inSampleSize*=2;
            Bitmap pic;
            try(InputStream in=getContentResolver().openInputStream(uri)){pic=BitmapFactory.decodeStream(in,null,opt);}
            if(pic==null)throw new IOException();
            try(OutputStream out=openFileOutput("custom.png",MODE_PRIVATE)){pic.compress(Bitmap.CompressFormat.PNG,100,out);}
            prefs.edit().putString("pet","custom").putLong("changed",System.currentTimeMillis()).apply();build();
        }catch(Exception e){message("无法读取这张图片");}
    }
}
