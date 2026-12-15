#include <catch2/catch_test_macros.hpp>
#include <set>
#include "Harness/Measurements.h"
#include "Harness/ProcessorRunner.h"
#include "Harness/TestSignals.h"
#include "Modules/ModuleChain.h"
#include "Modules/ModuleFactory.h"
#include "PluginProcessor/VoxymyProcessor.h"
#include "Presets/PresetFormat.h"

using namespace vox;

namespace
{
/** Test double: scales or offsets the signal and reports a latency. */
class MockModule final : public ProcessorModule
{
public:
    MockModule (ModuleId moduleId, float gainFactor, float offsetValue, int latency)
        : identifier (moduleId), gain (gainFactor), offset (offsetValue), latencySamples (latency) {}

    ModuleId id() const noexcept override        { return identifier; }
    bool isImplemented() const noexcept override { return true; }
    void prepare (const ProcessSetup& s) override { lastSetup = s; ++prepareCalls; }
    void reset() noexcept override               { ++resetCalls; }
    int getLatencySamples() const noexcept override { return latencySamples; }

    void process (juce::AudioBuffer<float>& b, const BlockContext&) noexcept override
    {
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
                b.getWritePointer (ch)[i] = b.getReadPointer (ch)[i] * gain + offset;
    }

    ProcessSetup lastSetup;
    int prepareCalls = 0, resetCalls = 0;

private:
    ModuleId identifier;
    float gain, offset;
    int latencySamples;
};
}

TEST_CASE ("ModuleChain runs modules in order and sums their latency", "[modules]")
{
    std::vector<std::unique_ptr<ProcessorModule>> modules;
    auto* first = new MockModule (ModuleId::Eq, 2.0f, 0.0f, 64);
    auto* second = new MockModule (ModuleId::Dynamics, 1.0f, 1.0f, 100);
    modules.emplace_back (first);
    modules.emplace_back (second);

    ModuleChain chain (std::move (modules));
    ProcessSetup setup;
    setup.sampleRate = 96000.0;
    setup.maxBlockSize = 64;
    setup.numChannels = 1;
    chain.prepare (setup);

    CHECK (first->prepareCalls == 1);
    CHECK (second->lastSetup.sampleRate == 96000.0);
    CHECK (chain.getTotalLatencySamples() == 164);
    CHECK (chain.countImplemented() == 2);
    CHECK (chain.find (ModuleId::Dynamics) == second);
    CHECK (chain.find (ModuleId::Tune) == nullptr);

    juce::AudioBuffer<float> buffer (1, 4);
    buffer.clear();
    buffer.setSample (0, 0, 0.25f);
    chain.process (buffer, {});

    // (x * 2) + 1  - not (x + 1) * 2 - proves the order.
    CHECK (buffer.getSample (0, 0) == 1.5f);
    CHECK (buffer.getSample (0, 1) == 1.0f);

    chain.reset();
    CHECK (first->resetCalls >= 2);
}

TEST_CASE ("The default chain contains all eleven modules once, in signal-flow order", "[modules]")
{
    VoxymyProcessor p;
    const auto& chain = p.getModuleChain();

    REQUIRE (chain.size() == (size_t) kNumModules);
    std::set<int> seen;

    for (size_t i = 0; i < chain.size(); ++i)
    {
        CHECK (chain[i].id() == kProcessingOrder[i]);
        CHECK (seen.insert ((int) chain[i].id()).second);
        CHECK (std::string (chain[i].name()).rfind ("VOXY ", 0) == 0);
    }
}

TEST_CASE ("Modules that are not implemented are honest, exact pass-throughs", "[modules]")
{
    VoxymyProcessor p;
    ProcessSetup setup;
    setup.maxBlockSize = 256;

    for (size_t i = 0; i < p.getModuleChain().size(); ++i)
    {
        const auto& module = p.getModuleChain()[i];

        if (module.isImplemented())
            continue;

        INFO (module.name());
        CHECK (module.getLatencySamples() == 0);
        CHECK (plannedStage (module.id()) >= 2);
    }

    // Build one fresh unimplemented module and check bit-exactness.
    UnimplementedModule m (ModuleId::Space);
    m.prepare (setup);
    juce::AudioBuffer<float> buffer (2, 256);
    auto noise = test::whiteNoise (256, 9u);
    std::copy (noise.begin(), noise.end(), buffer.getWritePointer (0));
    std::copy (noise.begin(), noise.end(), buffer.getWritePointer (1));
    m.process (buffer, {});

    for (int i = 0; i < 256; ++i)
        REQUIRE (buffer.getReadPointer (0)[i] == noise[(size_t) i]);
}

TEST_CASE ("Preset data model lists the ten required categories", "[presets]")
{
    CHECK (presets::kCategories.size() == 10);
    CHECK (std::string (presets::kFileExtension) == ".voxpreset");

    for (const char* name : { "Bachata", "R&B", "Reggaeton", "Trap", "Pop", "Rap",
                              "Female Vocals", "Dubs", "Backing Vocals", "FX" })
    {
        bool found = false;

        for (auto* c : presets::kCategories)
            found = found || std::string (c) == name;

        INFO (name);
        CHECK (found);
    }
}
