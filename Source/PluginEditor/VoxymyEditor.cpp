#include "Modules/AnalyzerModule.h"
#include "PluginEditor/VoxymyEditor.h"
#include "GUI/LogoMark.h"
#include "GUI/Theme.h"
#include "Parameters/StateSerializer.h"
#include "PluginProcessor/VoxymyProcessor.h"
#include "Utilities/Version.h"

namespace vox
{
VoxymyEditor::VoxymyEditor (VoxymyProcessor& p)
    : juce::AudioProcessorEditor (p),
      processor (p),
      inputKnob  (p.apvts, pid::globalInputGain,  "INPUT",  " dB"),
      outputKnob (p.apvts, pid::globalOutputGain, "OUTPUT", " dB"),
      bypassAttachment (p.apvts, pid::globalBypass, bypassButton),
      chainPanel (p.getModuleChain()),
      analyzerView (dynamic_cast<const AnalyzerModule*> (p.getModuleChain().find (ModuleId::Analyzer)))
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (inputKnob);
    addAndMakeVisible (outputKnob);
    addAndMakeVisible (bypassButton);
    bypassButton.setClickingTogglesState (true);

    for (auto* m : { &inputMeterL, &inputMeterR, &outputMeterL, &outputMeterR })
        addAndMakeVisible (m);

    addAndMakeVisible (chainPanel);
    addAndMakeVisible (analyzerView);

    for (auto* l : { &latencyLabel, &footerLabel })
    {
        l->setColour (juce::Label::textColourId, theme::textDim);
        addAndMakeVisible (l);
    }

    latencyLabel.setJustificationType (juce::Justification::centredRight);
    footerLabel.setJustificationType (juce::Justification::centredLeft);

    constrainer.setSizeLimits (640, 389, 1520, 920);
    constrainer.setFixedAspectRatio ((double) kDefaultWidth / (double) kDefaultHeight);
    setConstrainer (&constrainer);
    setResizable (true, true);

    const int w = (int) processor.apvts.state.getProperty (state::kPropUiWidth, kDefaultWidth);
    const int h = (int) processor.apvts.state.getProperty (state::kPropUiHeight, kDefaultHeight);
    setSize (juce::jlimit (640, 1520, w), juce::jlimit (389, 920, h));

    constructing = false;
    timerCallback();
    startTimerHz (30);
}

VoxymyEditor::~VoxymyEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoxymyEditor::paint (juce::Graphics& g)
{
    using namespace theme;

    const float s = (float) getWidth() / (float) kDefaultWidth;

    g.setGradientFill (juce::ColourGradient (navy800, 0.0f, 0.0f, navy950, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // Header
    const auto header = juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 62.0f * s);
    g.setColour (navy900);
    g.fillRect (header);
    g.setColour (accent);
    g.fillRect (header.withTop (header.getBottom() - 2.0f * s));

    drawLogoMark (g, { 16.0f * s, 8.0f * s, 44.0f * s, 44.0f * s });

    g.setColour (silverHi);
    g.setFont (font (28.0f * s, true));
    g.drawText ("VOXYMY", juce::Rectangle<float> (70.0f * s, 6.0f * s, 260.0f * s, 34.0f * s),
                juce::Justification::centredLeft, false);
    g.setColour (accent);
    g.setFont (font (10.5f * s, true));
    g.drawText ("PROFESSIONAL VOCAL PROCESSING SUITE  -  YMY AUDIO ENGINEERING",
                juce::Rectangle<float> (72.0f * s, 38.0f * s, 460.0f * s, 16.0f * s), juce::Justification::centredLeft, false);
}

void VoxymyEditor::resized()
{
    const float s = (float) getWidth() / (float) kDefaultWidth;
    auto area = getLocalBounds();

    area.removeFromTop ((int) (62.0f * s));
    bypassButton.setBounds (getWidth() - (int) (118.0f * s), (int) (16.0f * s), (int) (98.0f * s), (int) (30.0f * s));

    auto footer = area.removeFromBottom ((int) (30.0f * s)).reduced ((int) (16.0f * s), 0);
    footerLabel.setBounds (footer.removeFromLeft (footer.getWidth() * 3 / 5));
    latencyLabel.setBounds (footer);
    footerLabel.setFont (theme::font (11.0f * s));
    latencyLabel.setFont (theme::font (11.0f * s));

    area = area.reduced ((int) (16.0f * s), (int) (10.0f * s));
    const int columnWidth = (int) (150.0f * s);
    const int gap = (int) (14.0f * s);

    auto left = area.removeFromLeft (columnWidth);
    area.removeFromLeft (gap);
    auto right = area.removeFromRight (columnWidth);
    area.removeFromRight (gap);

    auto layoutColumn = [s] (juce::Rectangle<int> column, LevelMeter& meterA, LevelMeter& meterB, KnobWithLabel& knob)
    {
        auto meters = column.removeFromTop ((int) ((float) column.getHeight() * 0.50f));
        const int meterWidth = (int) (20.0f * s);
        const int centreGap = (int) (10.0f * s);
        auto pair = meters.withSizeKeepingCentre (meterWidth * 2 + centreGap, meters.getHeight());
        meterA.setBounds (pair.removeFromLeft (meterWidth));
        pair.removeFromLeft (centreGap);
        meterB.setBounds (pair.removeFromLeft (meterWidth));
        knob.setBounds (column.reduced ((int) (6.0f * s), (int) (4.0f * s)));
    };

    layoutColumn (left,  inputMeterL,  inputMeterR,  inputKnob);
    layoutColumn (right, outputMeterL, outputMeterR, outputKnob);
    auto analyzerArea = area.removeFromBottom ((int) (82.0f * s));
    analyzerView.setBounds (analyzerArea);
    chainPanel.setBounds (area);

    if (! constructing)
    {
        processor.apvts.state.setProperty (state::kPropUiWidth,  getWidth(),  nullptr);
        processor.apvts.state.setProperty (state::kPropUiHeight, getHeight(), nullptr);
    }
}

void VoxymyEditor::timerCallback()
{
    const bool stereo = processor.getMainBusNumInputChannels() > 1;
    inputMeterR.setVisible (stereo);
    outputMeterR.setVisible (stereo);

    inputMeterL.pushPeak  (processor.inputMeter.exchangePeak (0));
    outputMeterL.pushPeak (processor.outputMeter.exchangePeak (0));

    if (stereo)
    {
        inputMeterR.pushPeak  (processor.inputMeter.exchangePeak (1));
        outputMeterR.pushPeak (processor.outputMeter.exchangePeak (1));
    }

    const int latency = processor.getLatencySamples();
    const double sampleRate = processor.getSampleRate();
    const double latencyMs = sampleRate > 0.0 ? 1000.0 * (double) latency / sampleRate : 0.0;

    latencyLabel.setText ("REPORTED LATENCY  " + juce::String (latency) + " smp  /  "
                              + juce::String (latencyMs, 2) + " ms",
                          juce::dontSendNotification);

    analyzerView.repaint();

    footerLabel.setText (juce::String ("v") + kVersionString + "  -  DSP modules integrated: "
                             + juce::String (processor.getModuleChain().countImplemented()) + " / "
                             + juce::String ((int) processor.getModuleChain().size()),
                         juce::dontSendNotification);
}
} // namespace vox
