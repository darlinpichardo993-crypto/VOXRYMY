#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Modules/AnalyzerModule.h"
#include "GUI/Theme.h"
namespace vox
{
class AnalyzerView final : public juce::Component
{
public:
 explicit AnalyzerView(const AnalyzerModule* m):module(m){}
 void paint(juce::Graphics& g) override
 {
  auto r=getLocalBounds().toFloat();
  g.setColour(theme::navy900.withAlpha(0.75f));g.fillRoundedRectangle(r,8.0f);
  g.setColour(theme::silverHi.withAlpha(0.75f));g.setFont(theme::font(10.0f,true));
  g.drawText("VOXY ANALYZER  /  LIVE SPECTRUM",r.removeFromTop(18.0f).reduced(8.0f,0.0f),juce::Justification::centredLeft);
  if(module==nullptr)return;
  auto plot=getLocalBounds().toFloat().reduced(8.0f,24.0f);
  const float gap=1.5f,w=(plot.getWidth()-gap*(AnalyzerModule::kBands-1))/(float)AnalyzerModule::kBands;
  for(int i=0;i<AnalyzerModule::kBands;++i)
  {
   const float v=module->getBand(i);
   const float bh=juce::jmax(1.0f,v*plot.getHeight());
   auto bar=juce::Rectangle<float>(plot.getX()+i*(w+gap),plot.getBottom()-bh,w,bh);
   g.setColour(theme::accent.withAlpha(0.35f+0.65f*v));g.fillRoundedRectangle(bar,1.5f);
  }
 }
private:
 const AnalyzerModule* module=nullptr;
};
}
