#include "DSP/SmoothedGain.h"

namespace vox
{
void SmoothedGain::prepare (double sampleRate, int maxBlockSize, double rampSeconds)
{
    gain.reset (sampleRate, rampSeconds);
    ramp.assign ((size_t) juce::jmax (1, maxBlockSize), 1.0f);
}

void SmoothedGain::snapToDb (float db) noexcept
{
    gain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (db));
}

void SmoothedGain::setTargetDb (float db) noexcept
{
    gain.setTargetValue (juce::Decibels::decibelsToGain (db));
}

void SmoothedGain::process (juce::AudioBuffer<float>& buffer, int numSamples) noexcept
{
    jassert (numSamples <= (int) ramp.size());
    numSamples = juce::jmin (numSamples, (int) ramp.size());

    if (numSamples <= 0)
        return;

    if (! gain.isSmoothing())
    {
        const float g = gain.getTargetValue();

        if (! juce::exactlyEqual (g, 1.0f))
            buffer.applyGain (0, numSamples, g);

        return;
    }

    for (int i = 0; i < numSamples; ++i)
        ramp[(size_t) i] = gain.getNextValue();

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        juce::FloatVectorOperations::multiply (buffer.getWritePointer (ch), ramp.data(), numSamples);
}
} // namespace vox
