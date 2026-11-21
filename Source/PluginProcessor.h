#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include "Patterns.h"

struct SampleData
{
    std::vector<float> mono;
    double sr = 44100.0;
    juce::String name;
};

class HitHatProcessor : public juce::AudioProcessor
{
public:
    HitHatProcessor();
    ~HitHatProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Hit Hat Movie"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Hilo de mensajes
    bool loadSample (const juce::File& file);
    juce::String getSampleName() const;
    std::vector<float> getPeaks (int bins) const;
    bool exportMidi (const juce::File& dest) const;

    float getParam (const char* id) const;
    int getFolder() const;
    int getPattern() const;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<double> stepPos { 0.0 };      // posición del host en pasos de 1/16
    std::atomic<bool> hostPlaying { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Voice
    {
        bool active = false;
        double pos = 0.0;
        double rate = 1.0;
        float gl = 0.f, gr = 0.f;
    };

    std::array<Voice, 64> voices;
    int nextVoice = 0;

    mutable juce::SpinLock lock;
    std::shared_ptr<const SampleData> sample; // protegido por "lock"
    std::shared_ptr<const SampleData> active; // solo hilo de audio
    juce::String samplePath;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HitHatProcessor)
};
