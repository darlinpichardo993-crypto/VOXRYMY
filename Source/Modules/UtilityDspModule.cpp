#include "Modules/UtilityDspModule.h"
#include "Parameters/ParameterIDs.h"
#include <algorithm>
#include <cmath>

namespace vox
{
namespace
{
constexpr float pi = 3.14159265358979323846f;
float coefficient (float ms, double sr) noexcept
{
    return std::exp (-1.0f / (juce::jmax (0.1f, ms) * 0.001f * (float) sr));
}
float clampFinite (float x, float lo, float hi) noexcept
{
    return std::isfinite (x) ? juce::jlimit (lo, hi, x) : lo;
}
}
UtilityDspModule::UtilityDspModule (ModuleId m, juce::AudioProcessorValueTreeState& s)
    : moduleId(m),
      dynEnable(s,pid::dynEnable), compEnable(s,pid::compEnable), compThreshold(s,pid::compThreshold),
      compRatio(s,pid::compRatio), compAttack(s,pid::compAttack), compRelease(s,pid::compRelease),
      compKnee(s,pid::compKnee), compMakeup(s,pid::compMakeup), compMix(s,pid::compMix),
      gateEnable(s,pid::gateEnable), gateThreshold(s,pid::gateThreshold), gateRange(s,pid::gateRange),
      gateAttack(s,pid::gateAttack), gateRelease(s,pid::gateRelease), transEnable(s,pid::transEnable),
      transAttack(s,pid::transAttack), transSustain(s,pid::transSustain),
      deessEnable(s,pid::deessEnable), deessFreq(s,pid::deessFreq), deessThreshold(s,pid::deessThreshold),
      deessAmount(s,pid::deessAmount), deessMode(s,pid::deessMode), deessListen(s,pid::deessListen),
      spaceEnable(s,pid::spaceEnable), reverbEnable(s,pid::reverbEnable), reverbType(s,pid::reverbType),
      reverbDecay(s,pid::reverbDecay), reverbPredelay(s,pid::reverbPredelay), reverbTone(s,pid::reverbTone),
      reverbMix(s,pid::reverbMix), delayEnable(s,pid::delayEnable), delaySync(s,pid::delaySync),
      delayTime(s,pid::delayTime), delayDivision(s,pid::delayDivision), delayFeedback(s,pid::delayFeedback),
      delayFilter(s,pid::delayFilter), delayPingPong(s,pid::delayPingPong), delayMix(s,pid::delayMix),
      duckAmount(s,pid::duckAmount), duckRelease(s,pid::duckRelease),
      fxEnable(s,pid::fxEnable), chorusEnable(s,pid::chorusEnable), chorusRate(s,pid::chorusRate),
      chorusDepth(s,pid::chorusDepth), chorusMix(s,pid::chorusMix), doublerEnable(s,pid::doublerEnable),
      doublerWidth(s,pid::doublerWidth), doublerDetune(s,pid::doublerDetune),
      doublerMix(s,pid::doublerMix), telephoneEnable(s,pid::telephoneEnable),
      telephoneAmount(s,pid::telephoneAmount), radioEnable(s,pid::radioEnable), radioAmount(s,pid::radioAmount)
{
}
float UtilityDspModule::dbToGain (float db) const noexcept { return std::pow (10.0f, db * 0.05f); }
void UtilityDspModule::prepare (const ProcessSetup& s)
{
    sampleRate = juce::jmax (8000.0, s.sampleRate);
    const size_t capacity = (size_t) std::ceil (sampleRate * 2.1);
    delayL.assign (capacity, 0.0f); delayR.assign (capacity, 0.0f); delayWrite = 0;
    reset();
}
void UtilityDspModule::reset() noexcept
{
    envelope[0]=envelope[1]=0.0f; lowState[0]=lowState[1]=0.0f;
    transientEnv[0]=transientEnv[1]=0.0f; delayWrite=0; lfoPhase=0.0f;
    std::fill(delayL.begin(),delayL.end(),0.0f); std::fill(delayR.begin(),delayR.end(),0.0f);
    reverb.reset();
}
void UtilityDspModule::process (juce::AudioBuffer<float>& b, const BlockContext& ctx) noexcept
{
    const int channels=juce::jmin(2,b.getNumChannels()), samples=b.getNumSamples();
    if (samples<=0 || channels<=0) return;
    if (moduleId==ModuleId::Dynamics)
    {
        if (!dynEnable.getBool()) return;
        const float attack=coefficient(compAttack.get(),sampleRate), release=coefficient(compRelease.get(),sampleRate);
        const float gateA=coefficient(gateAttack.get(),sampleRate), gateR=coefficient(gateRelease.get(),sampleRate);
        const float threshold=compThreshold.get(), ratio=juce::jmax(1.0f,compRatio.get());
        const float knee=compKnee.get(), makeup=dbToGain(compMakeup.get()), mix=compMix.get()*0.01f;
        const float gateDb=gateThreshold.get(), gateFloor=dbToGain(gateRange.get());
        for(int ch=0;ch<channels;++ch)
        {
            auto* x=b.getWritePointer(ch); float env=envelope[ch], tr=transientEnv[ch];
            for(int i=0;i<samples;++i)
            {
                const float dry=x[i], level=std::abs(dry);
                const float c=level>env?attack:release; env=c*env+(1.0f-c)*level;
                float wet=dry;
                if(compEnable.getBool() && env>1.0e-8f)
                {
                    const float inDb=20.0f*std::log10(env);
                    const float over=inDb-threshold;
                    float reduction=0.0f;
                    if(knee>0.0f && over>-knee*0.5f && over<knee*0.5f)
                    { const float t=over+knee*0.5f; reduction=(1.0f/ratio-1.0f)*t*t/(2.0f*knee); }
                    else if(over>=knee*0.5f) reduction=over*(1.0f/ratio-1.0f);
                    wet*=dbToGain(reduction)*makeup;
                }
                if(gateEnable.getBool())
                {
                    const float db=20.0f*std::log10(juce::jmax(env,1.0e-8f));
                    const float target=db<gateDb?gateFloor:1.0f;
                    const float gc=target<1.0f?gateA:gateR;
                    tr=gc*tr+(1.0f-gc)*target;
                    wet*=juce::jlimit(gateFloor,1.0f,tr);
                }
                if(transEnable.getBool())
                {
                    const float tc=level>tr?0.02f:0.15f; tr=tc*tr+(1.0f-tc)*level;
                    const float fast=level-tr;
                    wet*=juce::jlimit(0.25f,2.5f,1.0f+fast*transAttack.get()*0.01f+tr*transSustain.get()*0.005f);
                }
                x[i]=dry+(wet-dry)*mix;
            }
            envelope[ch]=env; transientEnv[ch]=tr;
        }
        return;
    }
    if(moduleId==ModuleId::DeEsser)
    {
        if(!deessEnable.getBool()) return;
        const float lp=std::exp(-2.0f*pi*clampFinite(deessFreq.get(),1000.0f,(float)sampleRate*0.45f)/(float)sampleRate);
        const float threshold=dbToGain(deessThreshold.get()), amount=deessAmount.get()*0.01f;
        for(int ch=0;ch<channels;++ch)
        {
            auto* x=b.getWritePointer(ch); float low=lowState[ch];
            for(int i=0;i<samples;++i)
            {
                const float dry=x[i]; low=lp*low+(1.0f-lp)*dry;
                const float high=dry-low; const float mag=std::abs(high);
                const float reduction=mag>threshold ? 1.0f-amount*(1.0f-threshold/juce::jmax(mag,1.0e-8f)) : 1.0f;
                x[i]=deessListen.getBool()?high:dry-high*(1.0f-reduction);
            }
            lowState[ch]=low;
        }
        return;
    }
    if(moduleId==ModuleId::Space)
    {
        if(!spaceEnable.getBool()) return;
        auto rp=reverb.getParameters();
        rp.roomSize=clampFinite(reverbDecay.get()*0.12f,0.05f,0.95f);
        rp.damping=clampFinite(0.5f-reverbTone.get()*0.004f,0.05f,0.95f);
        rp.wetLevel=reverbEnable.getBool()?reverbMix.get()*0.01f:0.0f;
        rp.dryLevel=1.0f; rp.width=1.0f; rp.freezeMode=0.0f; reverb.setParameters(rp);
        const float beatMs=ctx.hasBpm?60000.0f/(float)juce::jmax(20.0,ctx.bpm):500.0f;
        static constexpr float divisions[]={1.0f,0.5f,0.75f,1.0f/3.0f,0.25f};
        float time=delaySync.getBool()?beatMs*divisions[juce::jlimit(0,4,delayDivision.getIndex())]:delayTime.get();
        const size_t maxDelay=delayL.size()-1;
        const size_t d=(size_t)juce::jlimit(1,(int)maxDelay,(int)(time*0.001*sampleRate));
        const float fb=delayFeedback.get()*0.01f, dm=delayEnable.getBool()?delayMix.get()*0.01f:0.0f;
        const float rm=reverbEnable.getBool()?1.0f:0.0f;
        for(int i=0;i<samples;++i)
        {
            float l= b.getSample(0,i), r=channels>1?b.getSample(1,i):l;
            float wetL=0,wetR=0;
            if(delayEnable.getBool())
            {
                const size_t read=(delayWrite+maxDelay-d)%maxDelay;
                wetL=delayL[read]; wetR=delayR[read];
                const float duck=1.0f-duckAmount.get()*0.01f*juce::jlimit(0.0f,1.0f,(std::abs(l)+std::abs(r))*0.5f);
                delayL[delayWrite]=l+(delayPingPong.getBool()?wetR:wetL)*fb*duck;
                delayR[delayWrite]=r+(delayPingPong.getBool()?wetL:wetR)*fb*duck;
            }
            else { delayL[delayWrite]=l; delayR[delayWrite]=r; }
            float revL=l,revR=r; reverb.processStereo(&revL,&revR,1);
            float outL=l+(wetL-l)*dm, outR=r+(wetR-r)*dm;
            outL=outL*(1.0f-rm)+revL*rm; outR=outR*(1.0f-rm)+revR*rm;
            b.setSample(0,i,outL); if(channels>1)b.setSample(1,i,outR);
            delayWrite=(delayWrite+1)%maxDelay;
        }
        return;
    }
    if(moduleId==ModuleId::Fx)
    {
        if(!fxEnable.getBool()) return;
        const bool chorus=chorusEnable.getBool(), doubler=doublerEnable.getBool();
        const bool telephone=telephoneEnable.getBool(), radio=radioEnable.getBool();
        const float rate=chorusRate.get(), depth=chorusDepth.get()*0.01f, cm=chorusMix.get()*0.01f;
        const float width=juce::jlimit(0.0f,1.0f,doublerWidth.get()*0.01f);
        const float detune=juce::jlimit(0.0f,30.0f,doublerDetune.get());
        const float doublerWet=doublerMix.get()*0.01f;
        const float tm=telephoneAmount.get()*0.01f, rm=radioAmount.get()*0.01f;
        for(int i=0;i<samples;++i)
        {
            const float mod=0.5f+0.5f*std::sin(lfoPhase);
            float l=b.getSample(0,i), r=channels>1?b.getSample(1,i):l;
            const size_t cap=delayL.size()-1;
            delayL[delayWrite]=l; delayR[delayWrite]=r;
            if(chorus)
            {
                const size_t d=(size_t)juce::jlimit(1,(int)cap,(int)((8.0f+depth*18.0f*mod)*sampleRate/1000.0f));
                const size_t rd=(delayWrite+cap-d)%cap;
                const float wl=delayL[rd],wr=delayR[rd];
                l+=(wl-l)*cm; r+=(wr-r)*cm;
            }
            if(doubler)
            {
                // Two short, slowly detuned taps create a controllable stereo double.
                const float wobble=std::sin(lfoPhase)*detune*0.12f;
                const int dL=juce::jlimit(1,(int)cap,(int)((14.0f+wobble)*sampleRate/1000.0f));
                const int dR=juce::jlimit(1,(int)cap,(int)((17.0f-wobble)*sampleRate/1000.0f));
                const float wetL=delayL[(delayWrite+cap-(size_t)dL)%cap];
                const float wetR=delayR[(delayWrite+cap-(size_t)dR)%cap];
                const float mid=(wetL+wetR)*0.5f;
                const float side=(wetL-wetR)*0.5f*width;
                l+=(mid+side-l)*doublerWet;
                r+=(mid-side-r)*doublerWet;
            }
            if(telephone||radio)
            {
                const float amt=telephone?tm:rm;
                const float hp=telephone?450.0f:250.0f, lp=telephone?3400.0f:5200.0f;
                const float a=std::exp(-2.0f*pi*hp/(float)sampleRate);
                const float z=std::exp(-2.0f*pi*lp/(float)sampleRate);
                const float bandL=(1.0f-a)*(l-lowState[0]);
                const float bandR=(1.0f-a)*(r-lowState[1]);
                lowState[0]=a*lowState[0]+(1.0f-a)*l; lowState[1]=a*lowState[1]+(1.0f-a)*r;
                const float lowL=(1.0f-z)*lowState[0], lowR=(1.0f-z)*lowState[1];
                l+=(bandL+lowL-l)*amt; r+=(bandR+lowR-r)*amt;
            }
            b.setSample(0,i,l); if(channels>1)b.setSample(1,i,r);
            delayWrite=(delayWrite+1)%cap;
            lfoPhase+=2.0f*pi*rate/(float)sampleRate; if(lfoPhase>=2.0f*pi)lfoPhase-=2.0f*pi;
        }
    }
}
} // namespace vox
