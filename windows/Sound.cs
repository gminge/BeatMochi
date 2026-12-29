using NAudio.CoreAudioApi;
using NAudio.Wave;
using NAudio.Dsp;

namespace BeatMochi;

sealed class Sound : IDisposable
{
    const int N=4096;
    readonly float[] samples=new float[N], frame=new float[N];
    readonly Complex[] bins=new Complex[N];
    readonly double[] spectrum=new double[N/2];
    public readonly float[] Bars=new float[24], Wave=new float[172];
    WasapiLoopbackCapture? capture;
    int head,rate=48000;
    long last, nextProbe;
    string? endpoint;
    volatile bool failed;
    public bool Online => capture!=null && !failed;
    public double Level,Db=-90,Hz,Bounce;
    // Positive spectral flux followed by a fixed squash/stretch envelope.
    readonly double[] previous=new double[N/2];
    static readonly double[] Curve={-.28,-.38,-.12,.43,.85,1,.84,.52,.23,.04,-.05,-.025};
    int age=12;
    double mean=.12, priorFlux, gain;
    void Step(double step){
        double flux=0;
        for(int k=1;k<previous.Length;k++){
            double hz=k*step;
            if(hz<35 || (hz>260 && hz<3000) || hz>=9000)continue;
            double v=Math.Log(1+100*spectrum[k]);
            double delta=Math.Max(0,v-previous[k]);
            previous[k]=v;
            flux+=delta*(hz<145?.09:hz<300?.035:.0016)*step/11.71875;
        }
        double limit=Math.Max(.085,mean*1.85);
        if(age>=10 && priorFlux>limit && flux<=priorFlux){
            age=0;
            gain=Math.Min(1,.78+.18*(priorFlux/limit-1));
        }
        mean+=.065*(Math.Min(1,flux)-mean);
        priorFlux=flux;
        Bounce=age<12 ? gain*Curve[age++] : 0;
    }
    public string Note {
        get {
            if(Hz<20)return "—";
            int n=(int)Math.Round(69+12*Math.Log2(Hz/440));
            return new[]{"C","C♯","D","D♯","E","F","F♯","G","G♯","A","A♯","B"}[n%12]+(n/12-1);
        }
    }
    public void Connect(bool force=false){
        if(!force && Environment.TickCount64<nextProbe)return;
        nextProbe=Environment.TickCount64+3000;
        try{
            using var devices=new MMDeviceEnumerator();
            using var output=devices.GetDefaultAudioEndpoint(DataFlow.Render,Role.Multimedia);
            if(!force && Online && output.ID==endpoint)return;
            Dispose();
            endpoint=output.ID;
            var input=new WasapiLoopbackCapture(output);
            capture=input;
            failed=false;
            var fmt=input.WaveFormat;
            int stride=fmt.BlockAlign, channels=fmt.Channels;
            bool floating=fmt.Encoding==WaveFormatEncoding.IeeeFloat;
            int bytes=fmt.BitsPerSample/8;
            if(bytes<2||bytes>4)throw new NotSupportedException();
            input.DataAvailable+=(_,e)=>{
                lock(samples){
                    if(input!=capture)return;
                    rate=fmt.SampleRate;
                    for(int i=0;i+stride<=e.BytesRecorded;i+=stride){
                        float s=0;
                        for(int ch=0;ch<channels;ch++){
                            int k=i+ch*bytes;
                            var b=e.Buffer;
                            s+=floating?BitConverter.ToSingle(b,k):bytes switch {
                                2=>BitConverter.ToInt16(b,k)/32768f,
                                3=>((b[k]<<8)|(b[k+1]<<16)|(b[k+2]<<24))/2147483648f,
                                _=>BitConverter.ToInt32(b,k)/2147483648f
                            };
                        }
                        samples[head]=float.IsFinite(s)?s/channels:0;
                        head=(head+1)%N;
                    }
                    last=Environment.TickCount64;
                }
            };
            input.RecordingStopped+=(_,e)=>{if(input==capture)failed=true;};
            input.StartRecording();
        }catch(Exception){Dispose();}
    }
    public void Dispose(){
        var old=capture;capture=null;
        try{old?.Dispose();}catch(Exception){}
        lock(samples){Array.Clear(samples);last=0;}
    }
    public void Tick(){
        int frequency;
        lock(samples){
            frequency=rate;
            if(Environment.TickCount64-last>280)Array.Clear(frame);
            else{
                Array.Copy(samples,head,frame,0,N-head);
                Array.Copy(samples,0,frame,N-head,head);
            }
        }
        Analyze(frame,frequency);
    }
    public void Analyze(float[] data,int frequency){
        double sum=0;
        int count=Math.Min(N,frequency/40);
        for(int i=0;i<N;i++){
            if(i>=N-count)sum+=data[i]*data[i];
            bins[i].X=data[i]*(float)(.5-.5*Math.Cos(2*Math.PI*i/N));
            bins[i].Y=0;
        }
        Db=10*Math.Log10(sum/count+1e-9);
        Level=Math.Clamp((Db+58)/54,0,1);
        for(int i=0;i<Wave.Length;i++)Wave[i]=MathF.Tanh(data[N-1-(Wave.Length-1-i)*6]*4);
        Array.Clear(Bars); Hz=0;
        if(Level==0){Array.Clear(spectrum);Step((double)frequency/N);return;}
        FastFourierTransform.FFT(true,12,bins);
        int peak=0;
        for(int i=1;i<N/2;i++){
            double hz=i*(double)frequency/N;
            double v=spectrum[i]=Math.Sqrt(bins[i].X*bins[i].X+bins[i].Y*bins[i].Y)*4;
            if(hz<35 || hz>14000)continue;
            int k=Math.Clamp((int)(Math.Log(hz/35)/Math.Log(400)*Bars.Length),0,Bars.Length-1);
            Bars[k]=Math.Max(Bars[k],(float)Math.Clamp((20*Math.Log10(v+1e-8)+70)/65,0,1));
            if(hz>=45 && hz<4200 && v>spectrum[peak])peak=i;
        }
        Step((double)frequency/N);
        if(peak==0||peak+1>=spectrum.Length||spectrum[peak]<.001)return;
        double a=Math.Log(spectrum[peak-1]+1e-12),b=Math.Log(spectrum[peak]+1e-12),c=Math.Log(spectrum[peak+1]+1e-12);
        Hz=(peak+(b>a&&b>c?.5*(a-c)/(a-2*b+c):0))*frequency/N;
    }
}
