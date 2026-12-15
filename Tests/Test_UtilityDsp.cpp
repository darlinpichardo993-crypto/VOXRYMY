#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include "PluginProcessor/VoxymyProcessor.h"
#include "Parameters/ParameterIDs.h"

using namespace vox;

namespace
{
void setParam (VoxymyProcessor& p, const char* id, float normalised)
{
    if (auto* parameter = p.apvts.getParameter (id))
        parameter->setValueNotifyingHost (normalised);
}

void setActualParam (VoxymyProcessor& p, const char* id, float actual)
{
    if (auto* parameter = p.apvts.getParameter (id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (actual));
}

float peakOf (const juce::AudioBuffer<float>& b)
{
    return b.getMagnitude (0, 0, b.getNumSamples());
}
}

TEST_CASE ("VOXY DYNAMICS applies real gain reduction to sustained material", "[dsp][dynamics]")
{
    VoxymyProcessor p;
    p.prepareToPlay (48000.0, 512);
    setParam (p, pid::dynEnable, 1.0f);
    setParam (p, pid::compEnable, 1.0f);
    setActualParam (p, pid::compThreshold, -18.0f);
    setActualParam (p, pid::compRatio, 8.0f);
    setActualParam (p, pid::compAttack, 0.1f);
    setActualParam (p, pid::compKnee, 0.0f);
    setActualParam (p, pid::compMix, 100.0f);
    REQUIRE (p.apvts.getRawParameterValue (pid::dynEnable)->load() >= 0.5f);
    REQUIRE (p.apvts.getRawParameterValue (pid::compEnable)->load() >= 0.5f);
    REQUIRE (p.apvts.getRawParameterValue (pid::compThreshold)->load() == Catch::Approx (-18.0f).margin (0.1f));
    juce::AudioBuffer<float> b (2, 4096);
    for (int ch=0; ch<2; ++ch)
        for (int i=0; i<b.getNumSamples(); ++i) b.setSample (ch, i, 0.8f);
    juce::MidiBuffer midi;
    p.processBlock (b,midi);
    REQUIRE (peakOf (b) < 0.8f);
    p.releaseResources();
}

TEST_CASE ("VOXY DE-ESSER reduces high-frequency energy", "[dsp][deesser]")
{
    VoxymyProcessor p;
    p.prepareToPlay (48000.0, 512);
    setParam (p, pid::deessEnable, 1.0f);
    setParam (p, pid::deessAmount, 1.0f);
    juce::AudioBuffer<float> b (2, 4096);
    for (int i=0;i<b.getNumSamples();++i)
    {
        const float s=0.5f*std::sin(2.0f*3.14159265f*7000.0f*(float)i/48000.0f);
        b.setSample(0,i,s); b.setSample(1,i,s);
    }
    const float before=peakOf(b);
    juce::MidiBuffer midi;
    p.processBlock(b,midi);
    REQUIRE (peakOf(b) < before);
    p.releaseResources();
}

TEST_CASE ("VOXY SPACE and VOXY FX process finite stereo audio", "[dsp][space][fx]")
{
    for (const auto id : { pid::spaceEnable, pid::reverbEnable, pid::delayEnable,
                           pid::fxEnable, pid::chorusEnable, pid::telephoneEnable })
    {
        VoxymyProcessor p;
        p.prepareToPlay (44100.0, 256);
        setParam(p,id,1.0f);
        juce::AudioBuffer<float> b(2,1024);
        for(int i=0;i<b.getNumSamples();++i)
        {
            const float x=0.25f*std::sin(2.0f*3.14159265f*220.0f*(float)i/44100.0f);
            b.setSample(0,i,x); b.setSample(1,i,x);
        }
        juce::MidiBuffer midi;
        p.processBlock(b,midi);
        for(int ch=0;ch<2;++ch)
            for(int i=0;i<b.getNumSamples();++i)
                REQUIRE (std::isfinite(b.getSample(ch,i)));
        p.releaseResources();
    }
}
