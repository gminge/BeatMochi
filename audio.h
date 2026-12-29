#pragma once
#include <QtCore>
#include <complex>
#include <array>
#include <cmath>

struct Spectrum {
    static constexpr int N=2048, rate=24000, count=24;
    using Complex=std::complex<double>;
    std::array<double,N> signal{}, window{};
    std::array<Complex,N> bins{}, roots{};
    std::array<double,count> bars{};
    double level=0, db=-90, hz=0;

    Spectrum(){
        for(int i=0;i<N;i++){
            roots[i]=std::polar(1.,-2*M_PI*i/N);
            window[i]=.5-.5*roots[i].real();
        }
    }
    void analyze(const QByteArray &pcm){
        double energy=0;
        for(int i=0;i<N;i++){
            double x=qFromLittleEndian<qint16>(pcm.constData()+2*i)/32768.;
            signal[i]=x;
            energy+=x*x;
            bins[i]=x*window[i];
        }
        db=10*log10(energy/N+1e-9);
        level=std::clamp((db+58)/54,0.,1.);
        for(int i=1,j=0;i<N;i++){
            int bit=N/2;
            while(j&bit){ j^=bit; bit>>=1; }
            j^=bit;
            if(i<j) std::swap(bins[i],bins[j]);
        }
        for(int n=2;n<=N;n*=2)
            for(int i=0;i<N;i+=n)
                for(int j=0;j<n/2;j++){
                    Complex a=bins[i+j], b=bins[i+j+n/2]*roots[j*N/n];
                    bins[i+j]=a+b;
                    bins[i+j+n/2]=a-b;
                }
        bars.fill(0);
        int peak=4;
        for(int k=3;k<N/2;k++){
            double freq=k*double(rate)/N;
            int idx=std::clamp(int(log(freq/35)/log(12000./35)*count),0,count-1);
            double v=20*log10(abs(bins[k])*4/N+1e-8);
            bars[idx]=std::max(bars[idx],std::clamp((v+70)/65,0.,1.));
            if(k>=4 && freq<4200 && norm(bins[k])>norm(bins[peak])) peak=k;
        }
        auto mag=[&](int i){return log(abs(bins[i])+1e-12);};
        double l=mag(peak-1),m=mag(peak),r=mag(peak+1);
        double delta=m>l && m>r ? .5*(l-r)/(l-2*m+r) : 0;
        hz=db>-55 && abs(bins[peak])>0.8 ? (peak+delta)*rate/N : 0;
    }
    QString note() const {
        if(!hz) return "—";
        static const QStringList notes={"C","C♯","D","D♯","E","F","F♯","G","G♯","A","A♯","B"};
        int midi=qRound(69+12*log2(hz/440));
        return notes[midi%12]+QString::number(midi/12-1);
    }
};
