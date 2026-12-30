#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
enum class Kind : uint8_t { None, Accel, Decel, Idle, Pop, Turbo };
struct Settings {
    float makeup=1.9952623f, idle=1.7782794f, shelf=.2589254f, ceiling=.891251f;
    static Settings db(float gain,float bass,float peak) {
        Settings s;
        gain=std::clamp(gain,0.f,9.f);bass=std::clamp(bass,0.f,4.f);peak=std::clamp(peak,-6.f,-1.f);
        s.makeup=std::pow(10.f,gain/20.f);
        s.idle=std::pow(10.f,std::max(0.f,gain-1.f)/20.f);
        s.shelf=std::pow(10.f,bass/20.f)-1.f;
        s.ceiling=std::pow(10.f,peak/20.f);
        return s;
    }
};
// Use the already available PCM write as lookahead; no delayed samples, no
// per-sample waveshaping. A cap computed over the whole write is held on
// attack and released smoothly. The caller reuses the cap on partial writes.
inline float recover_gain(float gain,float cap,float release) noexcept {
    return gain>=cap ? cap : std::min(cap,gain+release*(1.f-gain));
}
struct Dsp {
    float low=0, env=0, limit=1, ramp=0;
    float run(Kind kind, const int16_t* in, int16_t* out, size_t n, const Settings& cfg=Settings{},float /*planned*/=-1.f) {
        if (kind==Kind::None) { std::copy_n(in,n,out); return 1.f; }
        const float make=kind==Kind::Idle?cfg.idle:cfg.makeup, ceiling=cfg.ceiling;
        for (size_t i=0; i<n; ++i) {
            float x=in[i]/32768.f; low+=.027115f*(x-low);
            float y=x+cfg.shelf*low, a=std::abs(y);
            env+=(a>env?.0026008f:.00034716f)*(a-env);
            float comp=env>.25f?std::sqrt(.25f/env):1.f;
            ramp=std::min(1.f,ramp+.003125f);
            float z=y*(1.f+(make*comp-1)*ramp);
            float needed=std::min(1.f,ceiling/std::max(std::abs(z),.000001f));
            limit=needed<limit?needed:std::min(limit+.0005207f*(1-limit),needed);
            out[i]=static_cast<int16_t>(std::lround(std::clamp(z*limit,-ceiling,ceiling)*32768.f));
        }
        return 1.f;
    }
};

// Separate continuous-only stage. No per-grain fade in: the native granular
// synthesizer already crossfades its grains. The original grain waveform is retained; linear EQ
// and block headroom control replace the older sample-by-sample soft knee.
struct GranularSettings {
    float gain=1, bass=0, brilliance=0, accelBody=0;
    bool fullBody=false;
    static GranularSettings db(float gainDb,float bassDb){
        return {std::pow(10.f,std::clamp(gainDb,0.f,14.f)/20.f),
        std::pow(10.f,std::clamp(bassDb,0.f,5.f)/20.f)-1.f};
    }
};
inline GranularSettings exhaust_timbre() noexcept {
    GranularSettings s;
    s.brilliance=std::pow(10.f,8.f/20.f)-1.f;
    s.accelBody=std::pow(10.f,9.f/20.f)-1.f;
    return s;
}
struct GranularDsp {
    float low=0, mid=0, headroom=1.f;
    // Low-end shelf near 280 Hz and upper harmonics above ~3 kHz. Only confirmed acceleration
    // exhaust grains; never alters motor, deceleration, idle or pop path.
    float addition(float x,float lowAlpha,float highAlpha,float amount,float body,float makeup){
        mid+=highAlpha*(x-mid);
        low+=lowAlpha*(x-low);
        return (makeup-1.f)*x+makeup*(amount*(x-mid)+body*low);
    }
    // Linear EQ and a safe peak bound per PCM write. For acceleration,
    // normalize the full EQ result so a loud peak cannot erase the bass
    // enhancement. Gain-only routes retain the earlier dry-preserving bound.
    float brighten(const int16_t* in,int16_t* out,size_t n,float amount,float body=0.f,
                   float makeup=1.f,unsigned rate=32000,float planned=-1.f,bool fullBody=false){
        const bool tonal=amount>0.f||body>0.f;
        const float lowAlpha=1.f-std::exp(-6.28318530718f*(tonal?(fullBody?430.f:280.f):190.f)/rate);
        const float highAlpha=1.f-std::pow(1.f-.50f,32000.f/rate);
        const float release=1.f-std::exp(-1.f/(.035f*rate));
        // Match the useful loudness of the former soft-knee curve without
        // generating the harmonics that came from its nonlinear transfer.
        amount*=.74f;body*=tonal?.80f:.67f;
        if(fullBody&&tonal){body=body*1.30f+.20f;amount*=.88f;}makeup=1.f+.86f*(makeup-1.f);
        constexpr float upper=32767.f/32768.f;
        float cap=planned;
        if(cap<0.f){
            cap=1.f;
            GranularDsp scan=*this;
            for(size_t i=0;i<n;++i){
                float x=in[i]/32768.f;
                float delta=scan.addition(x,lowAlpha,highAlpha,amount,body,makeup);
                if(tonal){
                    // A peak limits the whole EQ'd signal, not just the bass
                    // delta. Thus the bass/treble balance survives even when
                    // a single original sample reaches full scale.
                    float y=x+delta;
                    if(y>upper)cap=std::min(cap,upper/y);
                    else if(y < -1.f)cap=std::min(cap,-1.f/y);
                }else{
                    if(delta>0.f)cap=std::min(cap,(upper-x)/delta);
                    else if(delta<0.f)cap=std::min(cap,(x+1.f)/(-delta));
                }
            }
            cap=std::clamp(cap,0.f,1.f);
        }
        for(size_t i=0;i<n;++i){
            float x=in[i]/32768.f;
            float delta=addition(x,lowAlpha,highAlpha,amount,body,makeup);
            headroom=recover_gain(headroom,cap,release);
            out[i]=static_cast<int16_t>(std::lround(std::clamp(tonal?headroom*(x+delta):x+headroom*delta,-1.f,upper)*32768.f));
        }
        return cap;
    }
    float bike(Kind k,const int16_t* in,int16_t* out,size_t n,const GranularSettings& c,float makeup,unsigned rate,float planned=-1.f){
        if(k==Kind::None){std::copy_n(in,n,out);return 1.f;}
        return brighten(in,out,n,k==Kind::Accel?c.brilliance:0.f,k==Kind::Accel?c.accelBody:0.f,makeup,rate,planned);
    }
    float run(Kind k,const int16_t* in,int16_t* out,size_t n,const GranularSettings& c,float planned=-1.f){
        if(k==Kind::None){std::copy_n(in,n,out);return 1.f;}
        if(c.gain==1.f&&c.bass==0.f){
            if(k==Kind::Accel&&(c.brilliance>0.f||c.accelBody>0.f))return brighten(in,out,n,c.brilliance,c.accelBody,1.f,32000,planned,c.fullBody);
            std::copy_n(in,n,out);return 1.f;
        }
        // Non-default historical profiles retain their EQ/gain parameters,
        // but use the same bounded linear processing instead of waveshaping.
        return brighten(in,out,n,0.f,c.bass,c.gain,32000,planned);
    }
};
