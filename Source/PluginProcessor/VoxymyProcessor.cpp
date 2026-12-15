#include "PluginProcessor/VoxymyProcessor.h"
#include "Modules/ModuleFactory.h"
#include "Parameters/ParameterLayout.h"
#include "Parameters/StateSerializer.h"
#include "PluginEditor/VoxymyEditor.h"
#include "Utilities/Version.h"

namespace vox
{
namespace
{
constexpr double kGainRampSeconds   = 0.03;
constexpr double kBypassRampSeconds = 0.015;
}

VoxymyProcessor::VoxymyProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, kStateType, createParameterLayout()),
      bypassParam      (apvts, pid::globalBypass),
      inputGainParam   (apvts, pid::globalInputGain),
      outputGainParam  (apvts, pid::globalOutputGain),
      latencyModeParam (apvts, pid::globalLatencyMode),
      moduleChain (createDefaultModules (apvts))
{
    startTimerHz (10);
}

VoxymyProcessor::~VoxymyProcessor()
{
    stopTimer();
}

const juce::String VoxymyProcessor::getName() const { return kPluginName; }

juce::AudioProcessorParameter* VoxymyProcessor::getBypassParameter() const
{
    return apvts.getParameter (pid::globalBypass);
}

LatencyMode VoxymyProcessor::getLatencyMode() const noexcept
{
    return (LatencyMode) juce::jlimit (0, 2, latencyModeParam.getIndex());
}

bool VoxymyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Mono -> mono and stereo -> stereo only (input and output channel sets must match).
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void VoxymyProcessor::prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock)
{
    setup.sampleRate   = sampleRate;
    setup.maxBlockSize = juce::jmax (1, maximumExpectedSamplesPerBlock);
    setup.numChannels  = juce::jlimit (1, 2, getMainBusNumInputChannels());
    setup.latencyMode  = getLatencyMode();

    inputGain.prepare  (sampleRate, setup.maxBlockSize, kGainRampSeconds);
    outputGain.prepare (sampleRate, setup.maxBlockSize, kGainRampSeconds);
    inputGain.snapToDb  (inputGainParam.get());
    outputGain.snapToDb (outputGainParam.get());

    bypassMix.reset (sampleRate, kBypassRampSeconds);
    bypassMix.setCurrentAndTargetValue (bypassParam.getBool() ? 1.0f : 0.0f);
    wasFullyBypassed = bypassParam.getBool();

    mixRamp.assign ((size_t) setup.maxBlockSize, 0.0f);
    dryBuffer.setSize (setup.numChannels, setup.maxBlockSize, false, true, true);

    moduleChain.prepare (setup);
    pendingLatency.store (moduleChain.getTotalLatencySamples(), std::memory_order_relaxed);
    refreshLatency();
}

void VoxymyProcessor::releaseResources() {}

void VoxymyProcessor::refreshLatency()
{
    const int latency = pendingLatency.load (std::memory_order_relaxed);

    if (latency != getLatencySamples())
        setLatencySamples (latency);
}

BlockContext VoxymyProcessor::makeBlockContext() const noexcept
{
    BlockContext ctx;
    ctx.latencyMode = getLatencyMode();

    if (auto* head = getPlayHead())
    {
        if (auto pos = head->getPosition())
        {
            ctx.isPlaying = pos->getIsPlaying();

            if (auto bpm = pos->getBpm())
            {
                ctx.bpm = *bpm;
                ctx.hasBpm = true;
            }
        }
    }

    return ctx;
}

void VoxymyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    renderBlock (buffer, bypassParam.getBool());
}

void VoxymyProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    renderBlock (buffer, true);
}

void VoxymyProcessor::renderBlock (juce::AudioBuffer<float>& buffer, bool bypassRequested) noexcept
{
    const int numSamples = buffer.getNumSamples();

    if (numSamples <= 0 || setup.maxBlockSize <= 0)
        return;

    const int numChannels = juce::jmin (buffer.getNumChannels(), setup.numChannels);

    for (int ch = numChannels; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const auto context = makeBlockContext();

    // Hosts may exceed the block size announced in prepareToPlay: split instead of reallocating.
    for (int start = 0; start < numSamples; start += setup.maxBlockSize)
    {
        const int n = juce::jmin (setup.maxBlockSize, numSamples - start);
        juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), numChannels, start, n);
        renderChunk (chunk, bypassRequested, context);
    }

    pendingLatency.store (moduleChain.getTotalLatencySamples(), std::memory_order_relaxed);
}

void VoxymyProcessor::renderChunk (juce::AudioBuffer<float>& chunk, bool bypassRequested,
                                   const BlockContext& context) noexcept
{
    const int n = chunk.getNumSamples();

    bypassMix.setTargetValue (bypassRequested ? 1.0f : 0.0f);
    const bool crossfading = bypassMix.isSmoothing();

    inputMeter.update (chunk, 0, n);

    if (! crossfading && bypassMix.getTargetValue() >= 1.0f)
    {
        // Fully bypassed: exact pass-through. The chain is cleared once so that
        // un-bypassing never plays stale delay/reverb/envelope state.
        if (! wasFullyBypassed)
        {
            moduleChain.reset();
            wasFullyBypassed = true;
        }

        outputMeter.update (chunk, 0, n);
        return;
    }

    if (wasFullyBypassed)
    {
        inputGain.snapToDb  (inputGainParam.get());
        outputGain.snapToDb (outputGainParam.get());
        wasFullyBypassed = false;
    }

    if (crossfading)
        for (int ch = 0; ch < chunk.getNumChannels(); ++ch)
            dryBuffer.copyFrom (ch, 0, chunk, ch, 0, n);

    inputGain.setTargetDb (inputGainParam.get());
    outputGain.setTargetDb (outputGainParam.get());

    inputGain.process (chunk, n);
    moduleChain.process (chunk, context);
    outputGain.process (chunk, n);

    if (crossfading)
    {
        for (int i = 0; i < n; ++i)
            mixRamp[(size_t) i] = bypassMix.getNextValue();

        for (int ch = 0; ch < chunk.getNumChannels(); ++ch)
        {
            auto* out = chunk.getWritePointer (ch);
            const auto* dry = dryBuffer.getReadPointer (ch);

            for (int i = 0; i < n; ++i)
                out[i] += (dry[i] - out[i]) * mixRamp[(size_t) i];
        }
    }

    outputMeter.update (chunk, 0, n);
}

juce::AudioProcessorEditor* VoxymyProcessor::createEditor()
{
    return new VoxymyEditor (*this);
}

void VoxymyProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    state::toBinary (apvts, destData);
}

void VoxymyProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    state::restoreFromBinary (apvts, data, sizeInBytes);
}
} // namespace vox
