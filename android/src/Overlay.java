package app.beatpet.mobile;

import android.app.*;
import android.content.*;
import android.content.res.Configuration;
import android.graphics.*;
import android.media.*;
import android.media.audiofx.Visualizer;
import android.media.session.*;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.Toast;
import java.io.*;
import java.util.Arrays;

public class Overlay extends Service implements SharedPreferences.OnSharedPreferenceChangeListener {
    static boolean settingsOpen;
    final Handler handler=new Handler(Looper.getMainLooper());
    WindowManager wm;
    WindowManager.LayoutParams lp;
    Pet view;
    SharedPreferences prefs;
    Visualizer meter;
    AudioManager audio;
    byte[] waveform,fft;
    boolean playing;
    float level,bounce,db=-90;
    int hz;
    String title="",player="";
    long nextInfo;
    int dp(float n){return Math.round(n*getResources().getDisplayMetrics().density);}
    public IBinder onBind(Intent i){return null;}
    @Override public void onCreate(){
        super.onCreate();
        wm=getSystemService(WindowManager.class);audio=getSystemService(AudioManager.class);
        prefs=getSharedPreferences("pet",MODE_PRIVATE);
        NotificationManager nm=getSystemService(NotificationManager.class);
        nm.createNotificationChannel(new NotificationChannel("overlay","桌宠运行状态",NotificationManager.IMPORTANCE_LOW));
        PendingIntent open=PendingIntent.getActivity(this,0,new Intent(this,Main.class),PendingIntent.FLAG_IMMUTABLE);
        PendingIntent close=PendingIntent.getService(this,1,new Intent(this,Overlay.class).setAction("stop"),PendingIntent.FLAG_IMMUTABLE);
        startForeground(5,new Notification.Builder(this,"overlay").setSmallIcon(android.R.drawable.ic_media_play)
            .setContentTitle("BeatMochi 音乐桌宠").setContentText("轻触管理桌宠").setContentIntent(open)
            .setOngoing(true).addAction(android.R.drawable.ic_delete,"关闭桌宠",close).build());
    }
    @Override public int onStartCommand(Intent intent,int flags,int startId){
        if(!Settings.canDrawOverlays(this)||(intent!=null&&"stop".equals(intent.getAction()))){
            stopSelf();return START_NOT_STICKY;
        }
        if(view==null){
            view=new Pet();
            lp=new WindowManager.LayoutParams(1,1,WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,PixelFormat.TRANSLUCENT);
            lp.gravity=Gravity.TOP|Gravity.LEFT;
            prefs.registerOnSharedPreferenceChangeListener(this);
            arrange();
            try{wm.addView(view,lp);}catch(RuntimeException e){
                Toast.makeText(this,"系统拒绝显示悬浮窗",Toast.LENGTH_LONG).show();stopSelf();return START_NOT_STICKY;
            }
        }
        connectAudio();
        handler.removeCallbacks(tick);handler.post(tick);
        return START_NOT_STICKY;
    }
    void arrange(){
        view.configure();
        lp.flags=WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE;
        lp.alpha=1;
        if(!prefs.getBoolean("drag",true)){
            lp.flags|=WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE;
            lp.alpha=Build.VERSION.SDK_INT>=31?Math.min(.79f,getSystemService(android.hardware.input.InputManager.class).getMaximumObscuringOpacityForTouch()):1;
        }
        lp.width=view.width;lp.height=view.height;
        lp.x=prefs.getInt("x",getResources().getDisplayMetrics().widthPixels);
        lp.y=prefs.getInt("y",getResources().getDisplayMetrics().heightPixels/3);
        constrain();
        if(view.isAttachedToWindow())wm.updateViewLayout(view,lp);
        view.invalidate();
    }
    void constrain(){
        lp.x=Math.max(0,Math.min(lp.x,getResources().getDisplayMetrics().widthPixels-lp.width));
        lp.y=Math.max(0,Math.min(lp.y,getResources().getDisplayMetrics().heightPixels-lp.height-dp(50)));
    }
    @Override public void onConfigurationChanged(Configuration c){super.onConfigurationChanged(c);if(view!=null)arrange();}
    @Override public void onSharedPreferenceChanged(SharedPreferences p,String key){
        if((!"x".equals(key)&&!"y".equals(key))||!p.contains(key))arrange();
    }
    void disconnect(){
        if(meter!=null){try{meter.release();}catch(RuntimeException ignored){}meter=null;}
        waveform=fft=null;hz=0;level=0;db=-90;
    }
    void connectAudio(){
        disconnect();
        if(checkSelfPermission(android.Manifest.permission.RECORD_AUDIO)!=0)return;
        try{
            meter=new Visualizer(0);
            int n=Visualizer.getCaptureSizeRange()[1];
            if(meter.setCaptureSize(n)!=Visualizer.SUCCESS)throw new IllegalStateException();
            meter.setScalingMode(Visualizer.SCALING_MODE_AS_PLAYED);
            if(meter.setEnabled(true)!=Visualizer.SUCCESS)throw new IllegalStateException();
            waveform=new byte[n];fft=new byte[n];
        }catch(RuntimeException e){
            disconnect();Toast.makeText(this,"系统未提供全局音频数据，使用播放状态律动",Toast.LENGTH_LONG).show();
        }
    }
    void info(){
        playing=audio.isMusicActive();title="";player="";
        try{
            MediaSessionManager sm=getSystemService(MediaSessionManager.class);
            for(MediaController c:sm.getActiveSessions(new ComponentName(this,Sessions.class))){
                PlaybackState state=c.getPlaybackState();
                if(state==null||state.getState()!=PlaybackState.STATE_PLAYING)continue;
                playing=true;
                player=c.getPackageName();
                try{player=getPackageManager().getApplicationLabel(getPackageManager().getApplicationInfo(player,0)).toString();}
                catch(Exception ignored){}
                MediaMetadata md=c.getMetadata();
                if(md!=null&&md.getDescription().getTitle()!=null)title=md.getDescription().getTitle().toString();
                break;
            }
        }catch(RuntimeException ignored){}
    }
    void analyze(){
        if(meter==null)return;
        try{
            if(meter.getWaveForm(waveform)!=Visualizer.SUCCESS){Arrays.fill(waveform,(byte)128);}
            double sum=0;
            for(byte b:waveform){int v=(b&255)-128;sum+=v*v;}
            db=(float)(10*Math.log10(sum/waveform.length/16384+1e-9));
            level=Math.min(1,Math.max(0,(db+48)/45));
            hz=0;
            if(meter.getFft(fft)!=Visualizer.SUCCESS){Arrays.fill(fft,(byte)0);return;}
            float step=meter.getSamplingRate()/1000f/fft.length;
            binWidth=step;
            int best=1,peak=0;
            for(int i=1;i<fft.length/2&&i*step<4200;i++){
                int power=fft[i*2]*fft[i*2]+fft[i*2+1]*fft[i*2+1];
                if(power>best&&level>0){peak=i;best=power;}
            }
            if(peak>0 && peak+1<fft.length/2){
                double a=peak==1?0:mag(peak-1),b=mag(peak),c=mag(peak+1);
                double offset=b>a&&b>c?.5*(a-c)/(a-2*b+c):0;
                hz=Math.round(step*(float)(peak+offset));
            }
        }catch(RuntimeException e){disconnect();}
    }
    double mag(int i){return Math.log1p(Math.hypot(fft[2*i],fft[2*i+1]));}
    // Positive spectral flux followed by a fixed squash/stretch envelope.
    double[] previous=new double[0];
    static final double[] Curve={-.28,-.38,-.12,.43,.85,1,.84,.52,.23,.04,-.05,-.025};
    int age=12;
    double mean=.12, priorFlux, gain, binWidth;
    void stepRhythm(){
        double step=binWidth;
        if(fft!=null && previous.length!=fft.length/2)previous=new double[fft.length/2];
        double flux=0;
        for(int k=1;k<previous.length;k++){
            double hz=k*step;
            if(hz<35 || (hz>260 && hz<3000) || hz>=9000)continue;
            double v=fft==null || level==0 ? 0 : mag(k);
            double delta=Math.max(0,v-previous[k]);
            previous[k]=v;
            flux+=delta*(hz<145?.09:hz<300?.035:.0016)*step/11.71875;
        }
        double limit=Math.max(.085,mean*1.85);
        if(age>=10 && priorFlux>limit && flux<=priorFlux){
            age=0;
            gain=Math.min(1,.78+.18*(priorFlux/limit-1));
        }
        mean+=.065*(Math.min(1,flux)-mean);
        priorFlux=flux;
        bounce=age<12 ? (float)(gain*Curve[age++]) : 0;
    }
    final Runnable tick=new Runnable(){public void run(){
        if(!Settings.canDrawOverlays(Overlay.this)){stopSelf();return;}
        boolean hidden=settingsOpen||!getSystemService(PowerManager.class).isInteractive();
        view.setVisibility(hidden?View.GONE:View.VISIBLE);
        if(hidden){handler.postDelayed(this,180);return;}
        long now=SystemClock.uptimeMillis();
        if(now>=nextInfo){info();nextInfo=now+1000;}
        analyze();
        stepRhythm();
        view.invalidate();handler.postDelayed(this,33);
    }};
    @Override public void onDestroy(){
        handler.removeCallbacksAndMessages(null);prefs.unregisterOnSharedPreferenceChangeListener(this);
        disconnect();if(view!=null&&view.isAttachedToWindow())wm.removeView(view);
        super.onDestroy();
    }
    final class Pet extends View {
        int width,height,size,space,accent,cards,count;
        float strength;
        Bitmap bitmap;
        String loaded="",order;
        boolean left;
        final boolean[] enabled=new boolean[5];
        final Paint pen=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
        final RectF rect=new RectF();
        final Path path=new Path();
        final String[] notes={"C","C♯","D","D♯","E","F","F♯","G","G♯","A","A♯","B"};
        Pet(){super(Overlay.this);setLayerType(LAYER_TYPE_SOFTWARE,null);}
        void configure(){
            count=0;order=prefs.getString("order","01234");
            for(int i=0;i<5;i++){enabled[i]=prefs.getBoolean("card"+i,i==0||i==1||i==4);if(enabled[i])count++;}
            left=prefs.getBoolean("left",true);accent=prefs.getInt("color",0xffd1a2ef);
            strength=prefs.getInt("power",100)*.01f;
            cards=count==0?0:dp(118);
            float maxWidth=Math.min(2.25f,1+.912f*strength);
            size=Math.min(dp(prefs.getInt("size",110)),(int)((getResources().getDisplayMetrics().widthPixels-cards)/maxWidth));
            size=Math.max(1,Math.min(size,(int)((getResources().getDisplayMetrics().heightPixels-dp(56))/(1+1.28f*strength))));
            space=(int)Math.ceil(size*maxWidth);width=space+cards;
            height=Math.max((int)Math.ceil(size*(1+1.28f*strength)),count*dp(34));
            String id=prefs.getString("pet","Sheep");
            String key=id+prefs.getLong("changed",0);
            if(!key.equals(loaded)){
                BitmapFactory.Options opt=new BitmapFactory.Options();opt.inSampleSize=size<520?2:1;
                try(InputStream input=id.equals("custom")?openFileInput("custom.png"):getAssets().open("imgg/"+id+".png")){
                    Bitmap next=BitmapFactory.decodeStream(input,null,opt);
                    if(next!=null){bitmap=next;loaded=key;}
                }catch(IOException ignored){}
            }
        }
        float touchX,touchY;
        int startX,startY;
        public boolean onTouchEvent(MotionEvent e){
            if(e.getAction()==MotionEvent.ACTION_DOWN){
                touchX=e.getRawX();touchY=e.getRawY();startX=lp.x;startY=lp.y;
            }else if(e.getAction()==MotionEvent.ACTION_MOVE){
                lp.x=startX+Math.round(e.getRawX()-touchX);lp.y=startY+Math.round(e.getRawY()-touchY);
                constrain();wm.updateViewLayout(this,lp);
            }else if(e.getAction()==MotionEvent.ACTION_UP)prefs.edit().putInt("x",lp.x).putInt("y",lp.y).apply();
            return true;
        }
        void label(Canvas c,String s,int y,int color,int px){
            pen.setColor(color);pen.setTextSize(dp(px));pen.setStyle(Paint.Style.FILL);
            int n=pen.breakText(s,true,dp(104),null);
            c.drawText(n==s.length()?s:s.substring(0,Math.max(0,n-1))+"…",dp(5),y,pen);
        }
        @Override protected void onDraw(Canvas c){
            pen.clearShadowLayer();pen.setColor(Color.WHITE);
            if(bitmap!=null){
                float t=strength*bounce;
                float sy=Math.max(.24f,1+t*(t<0?1.6f:1.28f));
                float sx=t<0 ? Math.min(2.25f,1-2.4f*t) : 1/(1+1.15f*t);
                float scale=(float)size/Math.max(bitmap.getWidth(),bitmap.getHeight());
                float mid=(left?cards:0)+space*.5f,half=bitmap.getWidth()*scale*sx*.5f;
                rect.set(mid-half,height-bitmap.getHeight()*scale*sy,mid+half,height);
                c.drawBitmap(bitmap,null,rect,pen);
            }
            if(count==0)return;
            c.save();c.translate(left?0:space,(height-count*dp(34))*.5f);
            pen.setShadowLayer(dp(2),0,dp(1),0xff091631);
            for(int pos=0;pos<5;pos++){
                int i=order.charAt(pos)-'0';
                if(!enabled[i])continue;
                pen.setColor(accent);pen.setStyle(Paint.Style.FILL);
                if(i==0){
                    label(c,player.isEmpty()?(playing?"正在播放":"等待播放"):player,dp(13),accent,11);
                    label(c,title.isEmpty()?(meter==null?"状态律动":"系统音频"):title,dp(28),Color.WHITE,12);
                }else if(i==1){
                    for(int j=0;j<18;j++){
                        double peak=0;
                        if(fft!=null){
                            int first=(int)Math.pow(fft.length/2.,j/18.);
                            int end=Math.min(fft.length/2,Math.max(first+1,(int)Math.pow(fft.length/2.,(j+1)/18.)));
                            for(int k=first;k<end;k++)peak=Math.max(peak,Math.hypot(fft[k*2],fft[k*2+1]));
                        }
                        float h=dp(2)+(float)Math.log1p(peak)*dp(2.4f);
                        c.drawRoundRect(dp(5+j*6),dp(17)-h,dp(9+j*6),dp(17)+h,dp(2),dp(2),pen);
                    }
                }else if(i==2){
                    path.reset();path.moveTo(dp(5),dp(17));
                    for(int j=0;j<106;j++){
                        int v=waveform==null?0:(waveform[j*waveform.length/106]&255)-128;
                        path.lineTo(dp(5+j),dp(17)-dp(13)*(float)Math.tanh(v/32.));
                    }
                    pen.setStrokeWidth(dp(1.5f));pen.setStyle(Paint.Style.STROKE);c.drawPath(path,pen);
                }else if(i==3){
                    label(c,meter==null?"— dB":Math.round(db)+" dB",dp(16),Color.WHITE,12);
                    pen.setColor(accent);c.drawRect(dp(5),dp(21),dp(5)+dp(105)*level,dp(25),pen);
                }else{
                    int midi=(int)Math.round(69+12*Math.log(Math.max(1,hz)/440.)/Math.log(2));
                    label(c,hz<20?"—   Hz":notes[midi%12]+(midi/12-1)+"   "+hz+" Hz",dp(22),accent,14);
                }
                c.translate(0,dp(34));
            }
            c.restore();
        }
    }
}
