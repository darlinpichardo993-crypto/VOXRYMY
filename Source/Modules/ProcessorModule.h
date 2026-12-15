#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "Modules/ModuleTypes.h"

namespace vox
{
/** Base class of every DSP module.

    Threading contract:
      prepare()          message/prepare thread - may allocate.
      reset()            audio thread - real-time safe, clears internal state (delay lines, envelopes).
      process()          audio thread - real-time safe: no allocation, no locks, no I/O.
      getLatencySamples  audio thread - must be cheap and may change between blocks
                         (store it in an atomic if the module can change it while running).

    process() works in place on the first `setup.numChannels` channels of the buffer. */
class ProcessorModule
{
public:
    virtual ~ProcessorModule() = default;

    virtual ModuleId id() const noexcept = 0;

    /** False while only the parameter surface exists and no DSP does. */
    virtual bool isImplemented() const noexcept = 0;

    virtual void prepare (const ProcessSetup& setup) = 0;
    virtual void reset() noexcept = 0;
    virtual void process (juce::AudioBuffer<float>& buffer, const BlockContext& context) noexcept = 0;

    virtual int getLatencySamples() const noexcept { return 0; }

    const char* name() const noexcept { return moduleName (id()); }
};

/** Explicit placeholder for a module whose DSP has not been written yet.
    It is an exact pass-through, reports zero latency and says so via isImplemented(). */
class UnimplementedModule final : public ProcessorModule
{
public:
    explicit UnimplementedModule (ModuleId moduleId) noexcept : moduleIdentifier (moduleId) {}

    ModuleId id() const noexcept override         { return moduleIdentifier; }
    bool isImplemented() const noexcept override  { return false; }
    void prepare (const ProcessSetup&) override   {}
    void reset() noexcept override                {}
    void process (juce::AudioBuffer<float>&, const BlockContext&) noexcept override {}

private:
    ModuleId moduleIdentifier;
};
} // namespace vox
