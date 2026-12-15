#include "Modules/AnalyzerModule.h"
#include "Parameters/ParameterIDs.h"
#include <cmath>
#include <algorithm>
namespace vox
{
AnalyzerModule::AnalyzerModule(juce::AudioProcessorValueTreeState& s):enabled(s,pid::analyzerEnable),source(s,pid::analyzerSource){}
void AnalyzerModule::prepare(const ProcessSetup&)
{
 for(int i=0;i<fftSize;++i)window[(size_t)i]=0.5f-0.5f*std::cos(2.0f*juce::MathConstants<float>::pi*(float)i/(float)(fftSize-1));
 reset();
}
void AnalyzerModule::reset() noexcept
{
 fftData.fill(0.0f);audioRing.fill(0.0f);write=0;sinceFft=0;
 for(auto& b:bands)b.store(0.0f,std::memory_order_relaxed);
}
void AnalyzerModule::process(juce::AudioBuffer<float>& b,const BlockContext&) noexcept
{
 if(!enabled.getBool())return;
 const int channels=juce::jmin(2,b.getNumChannels());
 for(int i=0;i<b.getNumSamples();++i)
 {
  float x=0.0f;for(int c=0;c<channels;++c)x+=b.getSample(c,i)/(float)juce::jmax(1,channels);
  audioRing[(size_t)write]=x;write=(write+1)%fftSize;
  if(++sinceFft>=256)
  {
   sinceFft=0;
   for(int n=0;n<fftSize;++n)
   {
    const int idx=(write+n)%fftSize;
    fftData[(size_t)n]=audioRing[(size_t)idx]*window[(size_t)n];
   }
   std::fill(fftData.begin()+fftSize,fftData.end(),0.0f);
   fft.performFrequencyOnlyForwardTransform(fftData.data());
   for(int band=0;band<kBands;++band)
   {
    const float norm=(float)band/(float)(kBands-1);
    const int lo=juce::jmax(1,(int)std::pow(2.0f,norm*10.0f));
    const int hi=juce::jmin(fftSize/2-1,juce::jmax(lo+1,(int)std::pow(2.0f,(norm+1.0f/(float)kBands)*10.0f)));
    float peak=0.0f;for(int bin=lo;bin<=hi;++bin)peak=juce::jmax(peak,fftData[(size_t)bin]);
    const float db=juce::jlimit(0.0f,1.0f,(20.0f*std::log10(peak/(float)fftSize+1.0e-8f)+90.0f)/90.0f);
    const float old=bands[(size_t)band].load(std::memory_order_relaxed);
    bands[(size_t)band].store(juce::jmax(db,old*0.82f),std::memory_order_relaxed);
   }
  }
 }
}
}
