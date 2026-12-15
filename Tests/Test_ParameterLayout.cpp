#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <fstream>
#include <regex>
#include <set>
#include "Harness/ProcessorRunner.h"
#include "Parameters/ParameterIDs.h"
#include "PluginProcessor/VoxymyProcessor.h"
#include "Utilities/Version.h"

using namespace vox;

namespace
{
std::vector<juce::AudioProcessorParameterWithID*> allParameters (juce::AudioProcessor& p)
{
    std::vector<juce::AudioProcessorParameterWithID*> out;

    for (auto* param : p.getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param))
            out.push_back (withId);

    return out;
}
}

TEST_CASE ("Parameter IDs are unique, well-formed and versioned", "[parameters]")
{
    VoxymyProcessor processor;
    const auto params = allParameters (processor);

    REQUIRE (params.size() == (size_t) processor.getParameters().size());
    REQUIRE (params.size() >= 100);

    const std::regex idPattern ("^[a-z0-9]+(_[a-z0-9]+)*$");
    std::set<std::string> ids;

    for (auto* p : params)
    {
        const auto id = p->getParameterID().toStdString();
        INFO ("parameter " << id);
        CHECK (std::regex_match (id, idPattern));
        CHECK (ids.insert (id).second);
        CHECK (p->getVersionHint() >= 1);
        CHECK (p->getVersionHint() == kParameterVersion);
        CHECK (p->getName (64).isNotEmpty());
    }
}

TEST_CASE ("Every parameter has a legal default and sane value text", "[parameters]")
{
    VoxymyProcessor processor;

    for (auto* p : allParameters (processor))
    {
        INFO ("parameter " << p->getParameterID());
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
        REQUIRE (ranged != nullptr);

        const float def = ranged->getDefaultValue();
        CHECK (def >= 0.0f);
        CHECK (def <= 1.0f);

        const auto& range = ranged->getNormalisableRange();
        const float denorm = ranged->convertFrom0to1 (def);
        CHECK (denorm >= range.start);
        CHECK (denorm <= range.end);

        // APVTS must start at the default.
        CHECK (test::getParam (processor.apvts, p->getParameterID().toRawUTF8()) == Catch::Approx (denorm).margin (1.0e-4));

        CHECK (ranged->getText (def, 32).isNotEmpty());
        CHECK (ranged->getText (0.0f, 32).isNotEmpty());
        CHECK (ranged->getText (1.0f, 32).isNotEmpty());
    }
}

TEST_CASE ("All eleven modules plus the global section expose parameters", "[parameters]")
{
    VoxymyProcessor processor;
    const char* prefixes[] = { "global_", "tune_", "harm_", "preamp_", "eq_", "dyn_", "comp_", "gate_", "trans_",
                               "deess_", "sat_", "air_", "space_", "reverb_", "delay_", "duck_", "fx_", "chorus_",
                               "doubler_", "telephone_", "radio_", "formant_", "analyzer_" };

    for (const char* prefix : prefixes)
    {
        int count = 0;

        for (auto* p : allParameters (processor))
            if (p->getParameterID().startsWith (prefix))
                ++count;

        INFO ("prefix " << prefix);
        CHECK (count >= 1);
    }
}

TEST_CASE ("Parameter IDs are append-only (golden list)", "[parameters]")
{
    VoxymyProcessor processor;
    std::set<std::string> current;

    for (auto* p : allParameters (processor))
        current.insert (p->getParameterID().toStdString());

    const std::string goldenPath = std::string (VOXYMY_TEST_DATA_DIR) + "/parameter_ids.golden.txt";

    if (std::getenv ("VOXYMY_WRITE_GOLDEN") != nullptr)
    {
        std::ofstream out (goldenPath);

        for (const auto& id : current)
            out << id << "\n";
    }

    std::ifstream in (goldenPath);
    REQUIRE (in.good());

    std::set<std::string> golden;

    for (std::string line; std::getline (in, line);)
        if (! line.empty())
            golden.insert (line);

    REQUIRE_FALSE (golden.empty());

    // Released IDs must never disappear or be renamed.
    for (const auto& id : golden)
    {
        INFO ("released parameter ID missing: " << id);
        CHECK (current.count (id) == 1);
    }

    // New IDs must be consciously added to the golden file (VOXYMY_WRITE_GOLDEN=1).
    for (const auto& id : current)
    {
        INFO ("new parameter ID not in golden list: " << id);
        CHECK (golden.count (id) == 1);
    }
}
