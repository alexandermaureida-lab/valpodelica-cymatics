#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

class CymaticsProcessor : public juce::AudioProcessor
{
public:
    CymaticsProcessor();
    ~CymaticsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Valpodelica Cymatics"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return cymatics::kNumPresets; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void mutate();
    juce::AudioProcessorValueTreeState apvts;
    cymatics::Engine engine;
    std::atomic<int> currentProgramAtomic { 0 };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    int currentProgram = 0;
    void setParam (const juce::String& id, float plainValue);
    cymatics::Params readParams() const;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CymaticsProcessor)
};
