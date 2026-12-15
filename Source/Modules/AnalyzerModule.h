#pragma once
#include "Modules/ProcessorModule.h"
#include "Utilities/ParamRef.h"
#include <array>
#include <atomic>
#include <juce_dsp/juce_dsp.h>

namespace vox
{
class AnalyzerModule final : public ProcessorModule
{
public:
 static constexpr int kBands=64;
 explicit AnalyzerModule(juce::AudioProcessorValueTreeState&);
 ModuleId id() const noexcept override { return ModuleId::Analyzer; }
 bool isImplemented() const noexcept override { return true; }
 void prepare(const ProcessSetup&) override;
 void reset() noexcept override;
 void process(juce::AudioBuffer<float>&,const BlockContext&) noexcept override;
 float getBand(int i) const noexcept { return bands[(size_t)juce::jlimit(0,kBands-1,i)].load(std::memory_order_relaxed); }
private:
 static constexpr int order=11, fftSize=1<<order;
 juce::dsp::FFT fft{order};
 std::array<float,fftSize*2> fftData{};
 std::array<float,fftSize> audioRing{};
 std::array<std::atomic<float>,kBands> bands{};
 std::array<float,fftSize> window{};
 int write=0, sinceFft=0;
 ParamRef enabled,source;
};
}
