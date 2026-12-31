#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// GainZero: o áudio passa intacto (zero processamento). O plugin só guarda o
// pico do sinal para o medidor e o parâmetro "kick" (pico alvo do kick em dBFS).
class GainZeroProcessor final : public juce::AudioProcessor
{
public:
    GainZeroProcessor();
    ~GainZeroProcessor() override = default;

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GainZero"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Pico (linear) desde a última leitura pela interface.
    std::atomic<float> peakLinear { 0.0f };

    // VU: nível RMS (linear) com integração de ~300 ms. 0 VU = -18 dBFS.
    std::atomic<float> vuLinear { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    double sampleRate = 48000.0;
    float vuState = 0.0f;      // potência média suavizada (só a thread de áudio)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainZeroProcessor)
};
