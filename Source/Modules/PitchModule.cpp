#include "Modules/PitchModule.h"
#include "Parameters/ParameterIDs.h"
#include <algorithm>
#include <cmath>

namespace vox
{
namespace { constexpr float pi=3.14159265358979323846f; }
void PitchModule::Shifter::reset() noexcept { std::fill(ring.begin(),ring.end(),0.0f); write=0; phase=0.0f; }
float PitchModule::Shifter::process(float in,float ratio,float sr,float windowMs) noexcept
{
    if(ring.size()<8) return in;
    ring[write]=in;
    if (std::abs(ratio-1.0f)<0.001f) { write=(write+1)%ring.size(); return in; }
    const float window=juce::jlimit(0.008f,0.040f,windowMs*0.001f)*sr;
    const float depth=juce::jmin(window*0.48f,(float)ring.size()*0.45f);
    phase+=(1.0f-ratio)/(juce::jmax(1.0f,depth*0.75f));
    while(phase<0.0f) phase+=1.0f;
    while(phase>=1.0f) phase-=1.0f;
    const float p1=phase, p2=std::fmod(phase+0.5f,1.0f);
    const float d1=juce::jlimit(2.0f,depth*2.0f,depth*(0.25f+0.75f*p1));
    const float d2=juce::jlimit(2.0f,depth*2.0f,depth*(0.25f+0.75f*p2));
    auto read=[this](float delay) noexcept {
        const float pos=(float)write-delay;
        const float wrapped=pos+(float)ring.size()*(pos<0.0f?std::ceil(-pos/(float)ring.size()):0.0f);
        const int i0=((int)wrapped%(int)ring.size()+ (int)ring.size())%(int)ring.size();
        const int i1=(i0+1)%(int)ring.size();
        const float frac=wrapped-std::floor(wrapped);
        return ring[(size_t)i0]+(ring[(size_t)i1]-ring[(size_t)i0])*frac;
    };
    const float a=0.5f-0.5f*std::cos(2.0f*pi*p1), b=1.0f-a;
    const float y=read(d1)*a+read(d2)*b;
    write=(write+1)%ring.size();
    return y;
}
PitchModule::PitchModule(ModuleId m,juce::AudioProcessorValueTreeState& s)
 : moduleId(m),
 tuneEnable(s,pid::tuneEnable),tuneKey(s,pid::tuneKey),tuneScale(s,pid::tuneScale),
 tuneRetuneSpeed(s,pid::tuneRetuneSpeed),tuneAmount(s,pid::tuneAmount),tuneHumanize(s,pid::tuneHumanize),
 tuneVibratoDepth(s,pid::tuneVibratoDepth),tuneVibratoRate(s,pid::tuneVibratoRate),tuneVocalRange(s,pid::tuneVocalRange),
 harmEnable(s,pid::harmEnable),harmMode(s,pid::harmMode),harmV1Enable(s,pid::harmV1Enable),
 harmV1Interval(s,pid::harmV1Interval),harmV1Level(s,pid::harmV1Level),harmV1Pan(s,pid::harmV1Pan),harmV1Formant(s,pid::harmV1Formant),
 harmV2Enable(s,pid::harmV2Enable),harmV2Interval(s,pid::harmV2Interval),harmV2Level(s,pid::harmV2Level),harmV2Pan(s,pid::harmV2Pan),harmV2Formant(s,pid::harmV2Formant) {}
void PitchModule::prepare(const ProcessSetup& s)
{
 sampleRate=s.sampleRate;
 analysis.assign(4096,0.0f); analysisWrite=0; analysisCount=0;
 const size_t cap=(size_t)(sampleRate*0.12)+16;
 tuneShift.ring.assign(cap,0.0f); voice1.ring.assign(cap,0.0f); voice2.ring.assign(cap,0.0f);
 reset();
}
void PitchModule::reset() noexcept
{
 std::fill(analysis.begin(),analysis.end(),0.0f); analysisWrite=0; analysisCount=0;
 tuneShift.reset();voice1.reset();voice2.reset();detectedMidi=smoothedMidi=60.0f;vibratoPhase=0.0f;
}
float PitchModule::detectPitch() noexcept
{
 const int n=(int)analysis.size();
 if(analysisCount<n/2) return detectedMidi;
 const int range=tuneVocalRange.getIndex();\n const float minHz=range==0?65.0f:(range==1?90.0f:140.0f);\n const float maxHz=range==0?350.0f:(range==1?650.0f:1000.0f);\n const int minLag=juce::jmax(2,(int)(sampleRate/maxHz)), maxLag=juce::jmin(n/2-1,(int)(sampleRate/minHz));
 float best=-1.0f; int bestLag=0;
 for(int lag=minLag;lag<=maxLag;++lag)
 {
   double corr=0.0, e1=1.0e-12,e2=1.0e-12;
   for(int i=0;i<n/2;i+=2)
   {
     const float a=analysis[(analysisWrite+n/2+i)%n],b=analysis[(analysisWrite+n/2+i-lag+n)%n];
     corr+=(double)a*b;e1+=(double)a*a;e2+=(double)b*b;
   }
   const float norm=(float)(corr/std::sqrt(e1*e2));
   if(norm>best){best=norm;bestLag=lag;}
 }
 if(bestLag>0 && best>0.68f)
 {
   const float hz=(float)sampleRate/(float)bestLag;
   if(hz>55.0f && hz<1000.0f) detectedMidi=69.0f+12.0f*std::log2(hz/440.0f);
 }
 return detectedMidi;
}
float PitchModule::quantiseMidi(float midi) const noexcept
{
 static constexpr int scales[8][12]={{0,1,2,3,4,5,6,7,8,9,10,11},{0,2,4,5,7,9,11,-1,-1,-1,-1,-1},
 {0,2,3,5,7,8,10,-1,-1,-1,-1,-1},{0,2,3,5,7,8,11,-1,-1,-1,-1,-1},
 {0,2,4,7,9,-1,-1,-1,-1,-1,-1,-1},{0,3,5,7,10,-1,-1,-1,-1,-1,-1,-1},
 {0,2,3,5,7,9,10,-1,-1,-1,-1,-1},{0,2,4,5,7,9,10,-1,-1,-1,-1,-1}};
 const int key=tuneKey.getIndex(),scale=tuneScale.getIndex();
 const int note=(int)std::lround(midi)-key; const int pc=(note%12+12)%12;
 int best=pc,dist=13;
 for(int x:scales[juce::jlimit(0,7,scale)])
 {
   if(x<0)continue; const int d=std::min((pc-x+12)%12,(x-pc+12)%12);
   if(d<dist){dist=d;best=x;}
 }
 int delta=best-pc; if(delta>6)delta-=12; if(delta<-6)delta+=12;
 return midi+(float)delta;
}
float PitchModule::harmonySemitones(int idx,float midi) const noexcept
{
 static constexpr int intervals[]={-12,-11,-9,-7,-5,-4,-2,0,2,4,5,7,9,11,12};
 const int semi=intervals[juce::jlimit(0,14,idx)];
 if(harmMode.getIndex()==1)return (float)semi;
 const float target=quantiseMidi(midi+(float)semi);
 return target-midi;
}
void PitchModule::process(juce::AudioBuffer<float>& b,const BlockContext&) noexcept
{
 const int chs=juce::jmin(2,b.getNumChannels()),n=b.getNumSamples();
 if(chs==0||n==0)return;
 if(moduleId==ModuleId::Tune&&!tuneEnable.getBool())return;
 if(moduleId==ModuleId::Harmony&&!harmEnable.getBool())return;
 for(int i=0;i<n;++i)
 {
   float mono=0.0f;for(int c=0;c<chs;++c)mono+=b.getSample(c,i)/(float)chs;
   analysis[analysisWrite]=mono;analysisWrite=(analysisWrite+1)%analysis.size();analysisCount=juce::jmin(analysisCount+1,(int)analysis.size());
 }
 const float detected=detectPitch();
 const float retune=juce::jlimit(0.0f,400.0f,tuneRetuneSpeed.get());
 const float humanize=tuneHumanize.get()*0.01f;\n const float smooth=std::exp(-(float)n/(juce::jmax(1.0f,(float)sampleRate*(retune*0.001f+0.005f+humanize*0.12f))));
 smoothedMidi=smooth*smoothedMidi+(1.0f-smooth)*detected;
 if(moduleId==ModuleId::Tune)
 {
   const float target=quantiseMidi(smoothedMidi);
   const float semis=(target-smoothedMidi)*tuneAmount.get()*0.01f;
   const float ratio=std::pow(2.0f,semis/12.0f);
   for(int i=0;i<n;++i)for(int c=0;c<chs;++c)
   {
     const float dry=b.getSample(c,i),wet=tuneShift.process(dry,ratio,(float)sampleRate,24.0f);
     b.setSample(c,i,dry+(wet-dry)*tuneAmount.get()*0.01f);
   }
   return;
 }
 const float semi1=harmonySemitones(harmV1Interval.getIndex(),smoothedMidi);
 const float semi2=harmonySemitones(harmV2Interval.getIndex(),smoothedMidi);
 const float ratio1=std::pow(2.0f,semi1/12.0f),ratio2=std::pow(2.0f,semi2/12.0f);
 const float l1=harmV1Level.get()*0.01f,l2=harmV2Level.get()*0.01f;
 const float p1=harmV1Pan.get()*0.01f,p2=harmV2Pan.get()*0.01f;
 for(int i=0;i<n;++i)
 {
   float mono=0.0f;for(int c=0;c<chs;++c)mono+=b.getSample(c,i)/(float)chs;
   const float v1=harmV1Enable.getBool()?voice1.process(mono,ratio1,(float)sampleRate,28.0f)*l1:0.0f;
   const float v2=harmV2Enable.getBool()?voice2.process(mono,ratio2,(float)sampleRate,32.0f)*l2:0.0f;
   if(chs==1)b.addSample(0,i,v1+v2);
   else { b.addSample(0,i,v1*l1L+v2*l2L); b.addSample(1,i,v1*l1R+v2*l2R); }
 }
}
} // namespace vox
