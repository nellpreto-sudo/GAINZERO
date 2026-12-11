#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class GainZeroEditor final : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit GainZeroEditor (GainZeroProcessor&);
    ~GainZeroEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    float getKick() const;
    void setKick (float db);
    int getSel() const;
    void setSel (int i);
    float getSelTarget() const;   // pico alvo do elemento selecionado
    float getOffset (int i) const;
    void refreshPresets();

    float dbToY (float db) const;
    void drawMap (juce::Graphics&);
    void drawMeter (juce::Graphics&);
    void drawList (juce::Graphics&);
    void drawReadout (juce::Graphics&);

    GainZeroProcessor& proc;

    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::OwnedArray<juce::TextButton> presetButtons;

    juce::Rectangle<int> mapArea, mapPlot, meterArea, meterPlot, listArea, readoutArea, kickValueArea;

    float shownDb = -100.0f;   // medidor com queda suave
    float holdDb  = -100.0f;   // pico máximo (clique para repor)
    float lastKick = 1000.0f;
    int lastSel = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainZeroEditor)
};
