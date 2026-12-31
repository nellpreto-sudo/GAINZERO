#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Painel com o desenho completo, sempre a 880x590. O editor escala-o.
class GainZeroPanel final : public juce::Component,
                            private juce::Timer
{
public:
    static constexpr int baseW = 880, baseH = 722;

    explicit GainZeroPanel (GainZeroProcessor&);
    ~GainZeroPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    float getKick() const;
    void setKick (float db);
    int getVuRef() const;          // 0, 1, 2  ->  -24, -18, -14 dBFS
    void setVuRef (int i);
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
    void drawVu (juce::Graphics&);

    GainZeroProcessor& proc;

    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::OwnedArray<juce::TextButton> presetButtons;

    juce::Rectangle<int> mapArea, mapPlot, meterArea, meterPlot, listArea, readoutArea, kickValueArea, vuArea;
    juce::Rectangle<int> vuRefRects[3];

    float shownDb = -100.0f;   // medidor com queda suave
    float holdDb  = -100.0f;   // pico máximo (clique para repor)
    float vuDb = -100.0f;      // leitura em VU (0 VU = -18 dBFS)
    float lastKick = 1000.0f;
    int lastSel = -1;
    int lastVuRef = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainZeroPanel)
};

// Janela do plugin: redimensionável com proporção fixa; o painel é escalado.
class GainZeroEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GainZeroEditor (GainZeroProcessor&);
    void resized() override;

private:
    GainZeroProcessor& proc;
    GainZeroPanel panel;
    bool ready = false;   // só grava o tamanho depois de restaurar o guardado

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainZeroEditor)
};
