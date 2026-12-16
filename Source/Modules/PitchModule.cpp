#include "Modules/PitchModule.h"
#include "Parameters/ParameterIDs.h"
#include <algorithm>
#include <cmath>

namespace vox
{
namespace { constexpr float pi = 3.14159265358979323846f; }

void PitchModule::Shifter::reset() noexcept
{
    std::fill (ring.begin(), ring.end(), 0.0f);
    write = 0;
    phase = 0.0f;
}

float PitchModule::Shifter::process (float input, float ratio, float sr, float windowMs) noexcept
{
    if (ring.size() < 8)
        return input;

    ring[write] = input;
    if (std::abs (ratio - 1.0f) < 0.001f)
    {
        write = (write + 1) % ring.size();
        return input;
    }

    const float window = juce::jlimit (0.008f, 0.040f, windowMs * 0.001f) * sr;
    const float depth = juce::jmin (window * 0.48f, (float) ring.size() * 0.45f);
    phase += (1.0f - ratio) / juce::jmax (1.0f, depth * 0.75f);
    while (phase < 0.0f) phase += 1.0f;
    while (phase >= 1.0f) phase -= 1.0f;

    const float p1 = phase;
    const float p2 = std::fmod (phase + 0.5f, 1.0f);
    const float d1 = juce::jlimit (2.0f, depth, depth * (0.25f + 0.75f * p1));
    const float d2 = juce::jlimit (2.0f, depth, depth * (0.25f + 0.75f * p2));

    auto read = [this] (float delay) noexcept
    {
        float pos = (float) write - delay;
        if (pos < 0.0f)
            pos += (float) ring.size() * std::ceil (-pos / (float) ring.size());
        const int i0 = ((int) pos % (int) ring.size() + (int) ring.size()) % (int) ring.size();
        const int i1 = (i0 + 1) % (int) ring.size();
        const float frac = pos - std::floor (pos);
        return ring[(size_t) i0] + (ring[(size_t) i1] - ring[(size_t) i0]) * frac;
    };

    const float a = 0.5f - 0.5f * std::cos (2.0f * pi * p1);
    const float output = read (d1) * a + read (d2) * (1.0f - a);
    write = (write + 1) % ring.size();
    return output;
}

PitchModule::PitchModule (ModuleId m, juce::AudioProcessorValueTreeState& s)
    : moduleId (m),
      tuneEnable (s, pid::tuneEnable), tuneKey (s, pid::tuneKey), tuneScale (s, pid::tuneScale),
      tuneRetuneSpeed (s, pid::tuneRetuneSpeed), tuneAmount (s, pid::tuneAmount), tuneHumanize (s, pid::tuneHumanize),
      tuneVibratoDepth (s, pid::tuneVibratoDepth), tuneVibratoRate (s, pid::tuneVibratoRate), tuneVocalRange (s, pid::tuneVocalRange),
      harmEnable (s, pid::harmEnable), harmMode (s, pid::harmMode), harmKey (s, pid::harmKey), harmScale (s, pid::harmScale), harmV1Enable (s, pid::harmV1Enable),
      harmV1Interval (s, pid::harmV1Interval), harmV1Level (s, pid::harmV1Level), harmV1Pan (s, pid::harmV1Pan),
      harmV1Formant (s, pid::harmV1Formant), harmV2Enable (s, pid::harmV2Enable),
      harmV2Interval (s, pid::harmV2Interval), harmV2Level (s, pid::harmV2Level), harmV2Pan (s, pid::harmV2Pan),
      harmV2Formant (s, pid::harmV2Formant)
{
}

void PitchModule::prepare (const ProcessSetup& s)
{
    sampleRate = s.sampleRate;
    analysis.assign (4096, 0.0f);
    const size_t capacity = (size_t) (sampleRate * 0.12) + 16;
    for (auto& shifter : tuneShift)
        shifter.ring.assign (capacity, 0.0f);
    voice1.ring.assign (capacity, 0.0f);
    voice2.ring.assign (capacity, 0.0f);
    reset();
}

void PitchModule::reset() noexcept
{
    std::fill (analysis.begin(), analysis.end(), 0.0f);
    analysisWrite = 0;
    analysisCount = 0;
    for (auto& shifter : tuneShift)
        shifter.reset();
    voice1.reset();
    voice2.reset();
    detectedMidi = smoothedMidi = 60.0f;
    vibratoPhase = 0.0f;
}

float PitchModule::detectPitch() noexcept
{
    const int n = (int) analysis.size();
    if (analysisCount < n / 2)
        return detectedMidi;

    const int range = tuneVocalRange.getIndex();
    const float minHz = range == 0 ? 65.0f : (range == 1 ? 90.0f : 140.0f);
    const float maxHz = range == 0 ? 350.0f : (range == 1 ? 650.0f : 1000.0f);
    const int minLag = juce::jmax (2, (int) (sampleRate / maxHz));
    const int maxLag = juce::jmin (n / 2 - 1, (int) (sampleRate / minHz));

    float best = -1.0f;
    int bestLag = 0;
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double correlation = 0.0, energyA = 1.0e-12, energyB = 1.0e-12;
        for (int i = 0; i < n / 2; i += 2)
        {
            const float a = analysis[(analysisWrite + n / 2 + i) % n];
            const float b = analysis[(analysisWrite + n / 2 + i - lag + n) % n];
            correlation += (double) a * b;
            energyA += (double) a * a;
            energyB += (double) b * b;
        }
        const float normalized = (float) (correlation / std::sqrt (energyA * energyB));
        if (normalized > best)
        {
            best = normalized;
            bestLag = lag;
        }
    }

    if (bestLag > 0 && best > 0.68f)
    {
        const float frequency = (float) sampleRate / (float) bestLag;
        if (frequency > 55.0f && frequency < 1000.0f)
            detectedMidi = 69.0f + 12.0f * std::log2 (frequency / 440.0f);
    }
    return detectedMidi;
}

float PitchModule::quantiseMidi (float midi) const noexcept
{
    return quantiseMidiForKeyScale (midi, tuneKey.getIndex(), tuneScale.getIndex());
}

float PitchModule::quantiseMidiForKeyScale (float midi, int keyIndex, int scaleIndex) const noexcept
{
    static constexpr int scales[8][12] = {
        { 0,1,2,3,4,5,6,7,8,9,10,11 },
        { 0,2,4,5,7,9,11,-1,-1,-1,-1,-1 },
        { 0,2,3,5,7,8,10,-1,-1,-1,-1,-1 },
        { 0,2,3,5,7,8,11,-1,-1,-1,-1,-1 },
        { 0,2,4,7,9,-1,-1,-1,-1,-1,-1,-1 },
        { 0,3,5,7,10,-1,-1,-1,-1,-1,-1,-1 },
        { 0,2,3,5,7,9,10,-1,-1,-1,-1,-1 },
        { 0,2,4,5,7,9,10,-1,-1,-1,-1,-1 }
    };

    const int key = juce::jlimit (0, 11, keyIndex);
    const int scale = juce::jlimit (0, 7, scaleIndex);
    const int note = (int) std::lround (midi) - key;
    const int pitchClass = (note % 12 + 12) % 12;
    int best = pitchClass, distance = 13;

    for (int candidate : scales[scale])
    {
        if (candidate < 0)
            continue;
        const int d = std::min ((pitchClass - candidate + 12) % 12, (candidate - pitchClass + 12) % 12);
        if (d < distance)
        {
            distance = d;
            best = candidate;
        }
    }

    int delta = best - pitchClass;
    if (delta > 6) delta -= 12;
    if (delta < -6) delta += 12;
    return midi + (float) delta;
}

float PitchModule::harmonySemitones (int index, float midi) const noexcept
{
    static constexpr int intervals[] = { -12,-11,-9,-7,-5,-4,-2,0,2,4,5,7,9,11,12 };
    const int semitones = intervals[juce::jlimit (0, 14, index)];
    if (harmMode.getIndex() == 1)
        return (float) semitones;
    return quantiseMidiForKeyScale (midi + (float) semitones, harmKey.getIndex(), harmScale.getIndex()) - midi;
}

void PitchModule::process (juce::AudioBuffer<float>& buffer, const BlockContext&) noexcept
{
    const int channels = juce::jmin (2, buffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    if (channels == 0 || samples == 0)
        return;
    if (moduleId == ModuleId::Tune && ! tuneEnable.getBool())
        return;
    if (moduleId == ModuleId::Harmony && ! harmEnable.getBool())
        return;

    for (int i = 0; i < samples; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            mono += buffer.getSample (ch, i) / (float) channels;
        analysis[analysisWrite] = mono;
        analysisWrite = (analysisWrite + 1) % analysis.size();
        analysisCount = juce::jmin (analysisCount + 1, (int) analysis.size());
    }

    const float detected = detectPitch();
    const float retune = juce::jlimit (0.0f, 400.0f, tuneRetuneSpeed.get());
    const float humanize = tuneHumanize.get() * 0.01f;
    const float smoothing = std::exp (-(float) samples /
        juce::jmax (1.0f, (float) sampleRate * (retune * 0.001f + 0.005f + humanize * 0.12f)));
    smoothedMidi = smoothing * smoothedMidi + (1.0f - smoothing) * detected;

    if (moduleId == ModuleId::Tune)
    {
        const float target = quantiseMidi (smoothedMidi);
        const float ratio = std::pow (2.0f, (target - smoothedMidi) / 12.0f);
        const float amount = tuneAmount.get() * 0.01f;
        for (int i = 0; i < samples; ++i)
        {
            const float vibrato = std::sin (vibratoPhase) * tuneVibratoDepth.get();
            const float modulatedRatio = ratio * std::pow (2.0f, vibrato / 1200.0f);
            for (int ch = 0; ch < channels; ++ch)
            {
                const float dry = buffer.getSample (ch, i);
                const float wet = tuneShift[(size_t) ch].process (dry, modulatedRatio, (float) sampleRate, 24.0f);
                buffer.setSample (ch, i, dry + (wet - dry) * amount);
            }
            vibratoPhase += 2.0f * pi * tuneVibratoRate.get() / (float) sampleRate;
            if (vibratoPhase >= 2.0f * pi)
                vibratoPhase -= 2.0f * pi;
        }
        return;
    }

    const float ratio1 = std::pow (2.0f, harmonySemitones (harmV1Interval.getIndex(), smoothedMidi) / 12.0f);
    const float ratio2 = std::pow (2.0f, harmonySemitones (harmV2Interval.getIndex(), smoothedMidi) / 12.0f);
    const float level1 = std::pow (10.0f, harmV1Level.get() * 0.05f);
    const float level2 = std::pow (10.0f, harmV2Level.get() * 0.05f);
    const float pan1 = juce::jlimit (-1.0f, 1.0f, harmV1Pan.get());
    const float pan2 = juce::jlimit (-1.0f, 1.0f, harmV2Pan.get());
    const float left1 = std::cos ((pan1 + 1.0f) * pi * 0.25f);
    const float right1 = std::sin ((pan1 + 1.0f) * pi * 0.25f);
    const float left2 = std::cos ((pan2 + 1.0f) * pi * 0.25f);
    const float right2 = std::sin ((pan2 + 1.0f) * pi * 0.25f);

    for (int i = 0; i < samples; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            mono += buffer.getSample (ch, i) / (float) channels;

        const float voiceA = harmV1Enable.getBool()
            ? voice1.process (mono, ratio1, (float) sampleRate, 28.0f) * level1 : 0.0f;
        const float voiceB = harmV2Enable.getBool()
            ? voice2.process (mono, ratio2, (float) sampleRate, 32.0f) * level2 : 0.0f;

        if (channels == 1)
            buffer.addSample (0, i, voiceA + voiceB);
        else
        {
            buffer.addSample (0, i, voiceA * left1 + voiceB * left2);
            buffer.addSample (1, i, voiceA * right1 + voiceB * right2);
        }
    }
}
} // namespace vox
