#include "Modules/CoreToneModule.h"
#include "Parameters/ParameterIDs.h"
#include <algorithm>
#include <cmath>

namespace vox
{
namespace
{
constexpr float pi = 3.14159265358979323846f;
float safeFrequency (float f, double sr) noexcept
{
    return juce::jlimit (10.0f, (float) (sr * 0.45), f);
}
}
void CoreToneModule::Biquad::highPass (double sr, float f, float q) noexcept
{
    const float w=2.0f*pi*safeFrequency(f,sr)/(float)sr, c=std::cos(w), s=std::sin(w);
    const float alpha=s/(2.0f*juce::jmax(0.1f,q)), a0=1.0f+alpha;
    b0=(1.0f+c)*0.5f/a0; b1=-(1.0f+c)/a0; b2=b0;
    a1=(-2.0f*c)/a0; a2=(1.0f-alpha)/a0;
}
void CoreToneModule::Biquad::lowPass (double sr, float f, float q) noexcept
{
    const float w=2.0f*pi*safeFrequency(f,sr)/(float)sr, c=std::cos(w), s=std::sin(w);
    const float alpha=s/(2.0f*juce::jmax(0.1f,q)), a0=1.0f+alpha;
    b0=(1.0f-c)*0.5f/a0; b1=(1.0f-c)/a0; b2=b0;
    a1=(-2.0f*c)/a0; a2=(1.0f-alpha)/a0;
}
void CoreToneModule::Biquad::peak (double sr, float f, float q, float db) noexcept
{
    const float A=std::pow(10.0f,db/40.0f), w=2.0f*pi*safeFrequency(f,sr);
    const float c=std::cos(w/(float)sr), s=std::sin(w/(float)sr);
    const float alpha=s/(2.0f*juce::jmax(0.1f,q)), a0=1.0f+alpha/A;
    b0=(1.0f+alpha*A)/a0; b1=(-2.0f*c)/a0; b2=(1.0f-alpha*A)/a0;
    a1=(-2.0f*c)/a0; a2=(1.0f-alpha/A)/a0;
}
void CoreToneModule::Biquad::highShelf (double sr, float f, float db) noexcept
{
    const float A=std::pow(10.0f,db/40.0f), w=2.0f*pi*safeFrequency(f,sr)/(float)sr;
    const float c=std::cos(w), s=std::sin(w);
    const float alpha=0.5f*s*std::sqrt(2.0f*(A+1.0f/A));
    const float beta=2.0f*std::sqrt(A)*alpha, a0=(A+1.0f)-(A-1.0f)*c+beta;
    b0=A*((A+1.0f)+(A-1.0f)*c+beta)/a0;
    b1=-2.0f*A*((A-1.0f)+(A+1.0f)*c)/a0;
    b2=A*((A+1.0f)+(A-1.0f)*c-beta)/a0;
    a1=2.0f*((A-1.0f)-(A+1.0f)*c)/a0;
    a2=((A+1.0f)-(A-1.0f)*c-beta)/a0;
}
float CoreToneModule::Biquad::tick (float x) noexcept
{
    const float y=b0*x+z1;
    const float safeY=std::isfinite(y) ? juce::jlimit(-32.0f,32.0f,y) : 0.0f;
    z1=juce::jlimit(-64.0f,64.0f,b1*x-a1*safeY+z2);
    z2=juce::jlimit(-64.0f,64.0f,b2*x-a2*safeY);
    if (!std::isfinite(z1)) z1=0.0f;
    if (!std::isfinite(z2)) z2=0.0f;
    return safeY;
}

CoreToneModule::CoreToneModule (ModuleId m, juce::AudioProcessorValueTreeState& s)
    : moduleId(m),
      preampEnable(s,pid::preampEnable), preampDrive(s,pid::preampDrive),
      preampCharacter(s,pid::preampCharacter), preampOutput(s,pid::preampOutput),
      eqEnable(s,pid::eqEnable), eqLowCutEnable(s,pid::eqLowCutEnable),
      eqLowCutFreq(s,pid::eqLowCutFreq), eqHighCutEnable(s,pid::eqHighCutEnable),
      eqHighCutFreq(s,pid::eqHighCutFreq),
      eqB1Freq(s,pid::eqB1Freq), eqB1Gain(s,pid::eqB1Gain), eqB1Q(s,pid::eqB1Q),
      eqB2Freq(s,pid::eqB2Freq), eqB2Gain(s,pid::eqB2Gain), eqB2Q(s,pid::eqB2Q),
      eqB3Freq(s,pid::eqB3Freq), eqB3Gain(s,pid::eqB3Gain), eqB3Q(s,pid::eqB3Q),
      eqB4Freq(s,pid::eqB4Freq), eqB4Gain(s,pid::eqB4Gain), eqB4Q(s,pid::eqB4Q),
      satEnable(s,pid::satEnable), satType(s,pid::satType), satDrive(s,pid::satDrive),
      satTone(s,pid::satTone), satMix(s,pid::satMix), satOutput(s,pid::satOutput),
      airEnable(s,pid::airEnable), airAmount(s,pid::airAmount), airFrequency(s,pid::airFrequency),
      airPresence(s,pid::airPresence), airBrightness(s,pid::airBrightness)
{
}
void CoreToneModule::prepare (const ProcessSetup& s)
{
    sampleRate=s.sampleRate; channels=juce::jlimit(1,2,s.numChannels);
    updateFilters(); reset();
}
void CoreToneModule::reset() noexcept
{
    for (int c=0;c<2;++c) { hp[(size_t)c].z1=hp[(size_t)c].z2=0; lp[(size_t)c].z1=lp[(size_t)c].z2=0;
        airShelf[(size_t)c].z1=airShelf[(size_t)c].z2=0;
        for (auto& b:bands) { b[(size_t)c].z1=0; b[(size_t)c].z2=0; } }
}
void CoreToneModule::updateFilters() noexcept
{
    for (int c=0;c<2;++c)
    {
        hp[(size_t)c].highPass(sampleRate,eqLowCutFreq.get(),0.7071f);
        lp[(size_t)c].lowPass(sampleRate,eqHighCutFreq.get(),0.7071f);
        bands[0][(size_t)c].peak(sampleRate,eqB1Freq.get(),eqB1Q.get(),eqB1Gain.get());
        bands[1][(size_t)c].peak(sampleRate,eqB2Freq.get(),eqB2Q.get(),eqB2Gain.get());
        bands[2][(size_t)c].peak(sampleRate,eqB3Freq.get(),eqB3Q.get(),eqB3Gain.get());
        bands[3][(size_t)c].peak(sampleRate,eqB4Freq.get(),eqB4Q.get(),eqB4Gain.get());
        airShelf[(size_t)c].highShelf(sampleRate,airFrequency.get(),airAmount.get()*0.06f+airPresence.get()+airBrightness.get());
    }
}
void CoreToneModule::process (juce::AudioBuffer<float>& b, const BlockContext&) noexcept
{
    const bool enabled = moduleId==ModuleId::Preamp ? preampEnable.getBool()
                       : moduleId==ModuleId::Eq ? eqEnable.getBool()
                       : moduleId==ModuleId::Saturation ? satEnable.getBool() : airEnable.getBool();
    if (!enabled) return;
    updateFilters();
    const int n=b.getNumSamples(), chs=juce::jmin(channels,b.getNumChannels());
    for (int ch=0;ch<chs;++ch)
    {
        auto* x=b.getWritePointer(ch);
        for (int i=0;i<n;++i)
        {
            float v=x[i];
            if (moduleId==ModuleId::Preamp)
            {
                const float drive=std::pow(10.0f,preampDrive.get()/20.0f);
                const float colour=1.0f+0.12f*(float)preampCharacter.getIndex();
                v=std::tanh(v*drive*colour)/std::tanh(drive*colour);
                v*=std::pow(10.0f,preampOutput.get()/20.0f);
            }
            else if (moduleId==ModuleId::Eq)
            {
                if (eqLowCutEnable.getBool()) v=hp[(size_t)ch].tick(v);
                v=bands[0][(size_t)ch].tick(v); v=bands[1][(size_t)ch].tick(v);
                v=bands[2][(size_t)ch].tick(v); v=bands[3][(size_t)ch].tick(v);
                if (eqHighCutEnable.getBool()) v=lp[(size_t)ch].tick(v);
            }
            else if (moduleId==ModuleId::Saturation)
            {
                const float dry=v, drive=std::pow(10.0f,satDrive.get()/20.0f);
                const float shaped=satType.getIndex()==0 ? std::tanh(v*drive) : (2.0f/pi)*std::atan(v*drive*2.0f);
                const float mix=satMix.get()/100.0f;
                v=(dry+(shaped-dry)*mix)*std::pow(10.0f,satOutput.get()/20.0f);
                v*=1.0f+satTone.get()*0.002f;
            }
            else if (moduleId==ModuleId::Air)
            {
                v=airShelf[(size_t)ch].tick(v);
            }
            x[i]=std::isfinite(v) ? v : 0.0f;
        }
    }
}
} // namespace vox
