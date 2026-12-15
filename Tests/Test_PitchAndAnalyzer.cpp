#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include "PluginProcessor/VoxymyProcessor.h"
#include "Parameters/ParameterIDs.h"
#include "Modules/AnalyzerModule.h"

using namespace vox;
namespace
{
void setP(VoxymyProcessor& p,const char* id,float v)
{
 if(auto* parameter=p.apvts.getParameter(id))parameter->setValueNotifyingHost(v);
}
}
TEST_CASE("VOXY TUNE processes a monophonic vocal-like signal without non-finite samples","[pitch][tune]")
{
 VoxymyProcessor p;p.prepareToPlay(48000.0,512);
 setP(p,pid::tuneEnable,1.0f);
 juce::AudioBuffer<float> b(2,8192);
 for(int i=0;i<b.getNumSamples();++i)
 {
  const float x=0.35f*std::sin(2.0f*juce::MathConstants<float>::pi*445.0f*(float)i/48000.0f);
  b.setSample(0,i,x);b.setSample(1,i,x);
 }
 juce::MidiBuffer midi;p.processBlock(b,midi);
 for(int c=0;c<2;++c)for(int i=0;i<b.getNumSamples();++i)REQUIRE(std::isfinite(b.getSample(c,i)));
 p.releaseResources();
}
TEST_CASE("VOXY HARMONY generates finite stereo output when a voice is enabled","[pitch][harmony]")
{
 VoxymyProcessor p;p.prepareToPlay(44100.0,256);
 setP(p,pid::harmEnable,1.0f);setP(p,pid::harmV1Enable,1.0f);setP(p,pid::harmV1Level,0.8f);
 juce::AudioBuffer<float> b(2,8192);
 for(int i=0;i<b.getNumSamples();++i)
 {
  const float x=0.25f*std::sin(2.0f*juce::MathConstants<float>::pi*220.0f*(float)i/44100.0f);
  b.setSample(0,i,x);b.setSample(1,i,x);
 }
 juce::MidiBuffer midi;p.processBlock(b,midi);
 for(int c=0;c<2;++c)for(int i=0;i<b.getNumSamples();++i)REQUIRE(std::isfinite(b.getSample(c,i)));
 p.releaseResources();
}
TEST_CASE("VOXY ANALYZER updates lock-free spectrum bands","[analyzer]")
{
 VoxymyProcessor p;p.prepareToPlay(48000.0,512);
 auto* analyzer=dynamic_cast<const AnalyzerModule*>(p.getModuleChain().find(ModuleId::Analyzer));
 REQUIRE(analyzer!=nullptr);
 juce::AudioBuffer<float> b(2,8192);
 for(int i=0;i<b.getNumSamples();++i)
 {
  const float x=0.5f*std::sin(2.0f*juce::MathConstants<float>::pi*1000.0f*(float)i/48000.0f);
  b.setSample(0,i,x);b.setSample(1,i,x);
 }
 juce::MidiBuffer midi;p.processBlock(b,midi);
 float peak=0.0f;for(int i=0;i<AnalyzerModule::kBands;++i)peak=juce::jmax(peak,analyzer->getBand(i));
 REQUIRE(peak>0.0f);
 p.releaseResources();
}
