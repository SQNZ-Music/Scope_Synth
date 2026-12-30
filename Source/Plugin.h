#pragma once
#include "Analyse.h"
#include "Parameter.h"
#include "Presets.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>

class ScopeProcessor : public juce::AudioProcessor, private juce::AsyncUpdater {
public:
    ScopeProcessor();
    ~ScopeProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Scope Synth"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void ladePreset(int);
    std::unique_ptr<juce::XmlElement> alsXml();
    void ausXml(const juce::XmlElement&);
    void ladeSample(const juce::File&);
    void setze(const juce::String& id, float wert);   // Klartextwert, meldet den Host

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState tasten;
    scope::Synth synth;
    juce::String holePreset(), holeObjekt();
    juce::String meldung;                             // nur Message-Thread
    int presetNr = 0;
    std::atomic<bool> rechnet{false}; std::atomic<float> fortschritt{0};
    float fensterBreite = 1020; bool profi = false;
    void benenne(const juce::String& n) { const juce::ScopedLock l(ergebnisSperre); presetName = n; }

private:
    void handleAsyncUpdate() override;
    void uebergib(const scope::ObjektModell&);
    void lies();
    void midi(const juce::MidiMessage&);
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    struct Zeiger { std::atomic<float>*r[scope::kEngines][6], *engine, *objA, *objB, *frost, *schlag, *haerte, *rauschen, *strich, *ext, *ort, *abkling, *hell, *a, *d, *s, *rel, *cut, *reso, *fh, *lfo[scope::kLfo][8], *rz, *rt, *gl, *st, *bend, *drive, *delay, *dfb, *dz, *hall, *hg, *laut, *modell, *strum, *strumGriff, *strumZeit, *makro[6]; } z{};
    juce::SpinLock sperre; scope::ObjektModell wartend; std::atomic<bool> neuesObjekt{false};
    juce::CriticalSection ergebnisSperre; scope::ObjektModell ergebnis; juce::String ergebnisName, presetName, objektName; int ergebnisArt = 0;
    scope::ObjektModell eigenes; bool hatEigenes = false; // Kopie fuers Speichern
    juce::AudioFormatManager formate; std::vector<float> ext; juce::ThreadPool pool{1};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScopeProcessor)
};
