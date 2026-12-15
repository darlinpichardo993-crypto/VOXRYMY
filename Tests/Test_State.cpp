#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "Harness/ProcessorRunner.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/StateSerializer.h"
#include "PluginProcessor/VoxymyProcessor.h"

using namespace vox;
using test::getParam;
using test::setParam;

namespace
{
void scramble (VoxymyProcessor& p)
{
    setParam (p.apvts, pid::globalInputGain, 7.5f);
    setParam (p.apvts, pid::globalOutputGain, -3.25f);
    setParam (p.apvts, pid::globalLatencyMode, 2.0f);
    setParam (p.apvts, pid::tuneEnable, 1.0f);
    setParam (p.apvts, pid::tuneKey, 7.0f);
    setParam (p.apvts, pid::tuneScale, 3.0f);
    setParam (p.apvts, pid::tuneRetuneSpeed, 123.0f);
    setParam (p.apvts, pid::harmV1Interval, 4.0f);
    setParam (p.apvts, pid::harmV2Pan, 0.8f);
    setParam (p.apvts, pid::eqB3Gain, -9.5f);
    setParam (p.apvts, pid::delaySync, 0.0f);
    setParam (p.apvts, pid::reverbMix, 42.0f);
}

std::vector<std::pair<std::string, float>> snapshot (VoxymyProcessor& p)
{
    std::vector<std::pair<std::string, float>> out;

    for (auto* param : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param))
            out.emplace_back (r->getParameterID().toStdString(), r->convertFrom0to1 (r->getValue()));

    return out;
}

juce::MemoryBlock binaryFromXml (const juce::String& xmlText)
{
    juce::MemoryBlock block;
    auto xml = juce::XmlDocument::parse (xmlText);
    REQUIRE (xml != nullptr);
    juce::AudioProcessor::copyXmlToBinary (*xml, block);
    return block;
}
}

TEST_CASE ("State round-trips through getStateInformation/setStateInformation", "[state]")
{
    VoxymyProcessor a;
    scramble (a);

    juce::MemoryBlock blob;
    a.getStateInformation (blob);
    REQUIRE (blob.getSize() > 0);

    VoxymyProcessor b;
    b.setStateInformation (blob.getData(), (int) blob.getSize());

    const auto sa = snapshot (a), sb = snapshot (b);
    REQUIRE (sa.size() == sb.size());

    for (size_t i = 0; i < sa.size(); ++i)
    {
        INFO ("parameter " << sa[i].first);
        CHECK (sa[i].first == sb[i].first);
        CHECK_THAT (sb[i].second, Catch::Matchers::WithinAbs (sa[i].second, 1.0e-4));
    }

    CHECK (getParam (b.apvts, pid::globalInputGain) == Catch::Approx (7.5f).margin (0.01f));
    CHECK (getParam (b.apvts, pid::tuneKey) == 7.0f);
}

TEST_CASE ("Serialised state is stable (save -> load -> save is identical)", "[state]")
{
    VoxymyProcessor a, b;
    scramble (a);

    juce::MemoryBlock first, second;
    a.getStateInformation (first);
    b.setStateInformation (first.getData(), (int) first.getSize());
    b.getStateInformation (second);

    CHECK (first == second);
}

TEST_CASE ("Restoring resets parameters that are absent from the saved state", "[state]")
{
    VoxymyProcessor p;
    scramble (p);

    const auto blob = binaryFromXml ("<VOXYMY stateVersion=\"1\">"
                                     "<PARAM id=\"global_input_gain\" value=\"4.0\"/></VOXYMY>");
    p.setStateInformation (blob.getData(), (int) blob.getSize());

    CHECK (getParam (p.apvts, pid::globalInputGain) == Catch::Approx (4.0f).margin (0.01f));
    CHECK (getParam (p.apvts, pid::globalOutputGain) == 0.0f);   // back to default
    CHECK (getParam (p.apvts, pid::tuneKey) == 0.0f);
    CHECK (getParam (p.apvts, pid::reverbMix) == Catch::Approx (15.0f).margin (1.0e-3));
}

TEST_CASE ("Restoring survives hostile values and unknown IDs", "[state]")
{
    VoxymyProcessor p;
    const auto blob = binaryFromXml ("<VOXYMY stateVersion=\"1\">"
                                     "<PARAM id=\"global_input_gain\" value=\"9999\"/>"
                                     "<PARAM id=\"global_output_gain\" value=\"-9999\"/>"
                                     "<PARAM id=\"tune_key\" value=\"banana\"/>"
                                     "<PARAM id=\"tune_scale\" value=\"nan\"/>"
                                     "<PARAM id=\"reverb_mix\" value=\"inf\"/>"
                                     "<PARAM id=\"does_not_exist\" value=\"1\"/>"
                                     "<PARAM id=\"harm_v1_pan\"/>"
                                     "</VOXYMY>");
    p.setStateInformation (blob.getData(), (int) blob.getSize());

    CHECK (getParam (p.apvts, pid::globalInputGain) == 24.0f);    // clamped
    CHECK (getParam (p.apvts, pid::globalOutputGain) == -24.0f);  // clamped
    CHECK (getParam (p.apvts, pid::tuneKey) == 0.0f);             // non-numeric -> default
    CHECK (getParam (p.apvts, pid::tuneScale) == 0.0f);           // NaN -> default
    CHECK (getParam (p.apvts, pid::reverbMix) == Catch::Approx (15.0f).margin (1.0e-3)); // inf -> default
    CHECK (getParam (p.apvts, pid::harmV1Pan) == -0.5f);          // missing value -> default

    for (const auto& [id, value] : snapshot (p))
        CHECK (std::isfinite (value));
}

TEST_CASE ("Invalid data leaves the current state untouched", "[state]")
{
    VoxymyProcessor p;
    scramble (p);
    const auto before = snapshot (p);

    const char garbage[] = "this is definitely not a VOXYMY state";
    p.setStateInformation (garbage, (int) sizeof (garbage));
    p.setStateInformation (nullptr, 0);
    p.setStateInformation (garbage, 0);

    const auto wrongRoot = binaryFromXml ("<SOMETHING_ELSE><PARAM id=\"global_input_gain\" value=\"-12\"/></SOMETHING_ELSE>");
    p.setStateInformation (wrongRoot.getData(), (int) wrongRoot.getSize());

    CHECK (snapshot (p) == before);
    CHECK (state::restoreFromBinary (p.apvts, garbage, (int) sizeof (garbage)) == state::RestoreResult::InvalidData);
    CHECK (state::restoreFromBinary (p.apvts, wrongRoot.getData(), (int) wrongRoot.getSize()) == state::RestoreResult::InvalidData);
}

TEST_CASE ("Versioned state: legacy (no version) and newer-version states load", "[state]")
{
    {
        VoxymyProcessor p;
        const auto legacy = binaryFromXml ("<VOXYMY><PARAM id=\"global_input_gain\" value=\"-6\"/></VOXYMY>");
        CHECK (state::restoreFromBinary (p.apvts, legacy.getData(), (int) legacy.getSize()) == state::RestoreResult::Ok);
        CHECK (getParam (p.apvts, pid::globalInputGain) == Catch::Approx (-6.0f).margin (0.01f));
    }
    {
        VoxymyProcessor p;
        const auto future = binaryFromXml ("<VOXYMY stateVersion=\"99\"><PARAM id=\"global_input_gain\" value=\"3\"/>"
                                           "<PARAM id=\"some_future_param\" value=\"1\"/></VOXYMY>");
        CHECK (state::restoreFromBinary (p.apvts, future.getData(), (int) future.getSize()) == state::RestoreResult::OkNewerVersion);
        CHECK (getParam (p.apvts, pid::globalInputGain) == Catch::Approx (3.0f).margin (0.01f));
    }
}

TEST_CASE ("State records the current format version and the UI size", "[state]")
{
    VoxymyProcessor a;
    a.apvts.state.setProperty (state::kPropUiWidth, 900, nullptr);
    a.apvts.state.setProperty (state::kPropUiHeight, 545, nullptr);

    juce::MemoryBlock blob;
    a.getStateInformation (blob);

    const auto xml = juce::AudioProcessor::getXmlFromBinary (blob.getData(), (int) blob.getSize());
    REQUIRE (xml != nullptr);
    CHECK (xml->hasTagName ("VOXYMY"));
    CHECK (xml->getIntAttribute (state::kPropStateVersion) == 1);

    VoxymyProcessor b;
    b.setStateInformation (blob.getData(), (int) blob.getSize());
    CHECK ((int) b.apvts.state.getProperty (state::kPropUiWidth) == 900);
    CHECK ((int) b.apvts.state.getProperty (state::kPropUiHeight) == 545);
}

TEST_CASE ("Restoring state while audio is running does not break processing", "[state][audio]")
{
    VoxymyProcessor a, b;
    scramble (a);
    juce::MemoryBlock blob;
    a.getStateInformation (blob);

    test::prepare (b, 48000.0, 256);
    const test::Channels in { std::vector<float> (4096, 0.25f), std::vector<float> (4096, 0.25f) };

    const auto out = test::run (b, in, { 256 }, [&] (int block)
    {
        if (block == 5)
            b.setStateInformation (blob.getData(), (int) blob.getSize());
    });

    for (const auto& ch : out)
        for (float s : ch)
            REQUIRE (std::isfinite (s));
}
