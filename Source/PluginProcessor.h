#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Groove.h"
#include "Patterns.h"
#include "Kit.h"
#include "bookends/Bookends.h"

class ContraptionProcessor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    ContraptionProcessor();
    ~ContraptionProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "The Contraption"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    umberfield::Bookends bookends { *this, apvts, umberfield::Bookends::Place::behind };   // the pedal's booster and Fetzer Valve, after the instrument
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float get (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    void set (const juce::String& id, float v);

    // ---- sounds. A kit is a built-in name, or the full path of a folder. All from the message thread
    static juce::StringArray builtInKits();
    static juce::File home();                                           // Documents / Umberfield Audio / The Contraption
    static juce::File soundsFolder()   { return home().getChildFile ("Sounds"); }
    static juce::File patternsFolder() { return home().getChildFile ("MIDI Patterns"); }
    static bool fillFolders (const juce::File& where);                  // puts a copy of everything built in there, once for each version
    void fillFoldersSoon() { filing.addJob ([] { fillFolders (home()); }); }
    void loadKit (const juce::String& nameOrPath);
    bool loadSound (int lane, const juce::File&);                       // one drum of your own
    juce::String kitName() const;
    juce::String kitId() const { return kitChoice; }
    void waitForSounds();

    // ---- patterns
    void loadStyle (int builtIn);
    bool loadStyle (const juce::File& folder);                          // every MIDI file in it becomes a part
    int addMidiFile (const juce::File&);                                // returns the new part, or -1
    const tc::Style& getStyle() const { return style; }
    int getPart() const { return part; }
    void choosePart (int);
    void cycleHit (int step, int lane, int vel);                        // 0 removes the hit
    void clearPart();
    void removePart (int);
    std::vector<tc::Slot> song;
    void songChanged() { refresh(); }

    juce::File writePart (int index, const juce::File& folder);         // the same notes you hear, as a MIDI file
    juce::File writeSong (const juce::File& folder);

    // ---- playing
    enum Mode { stopped, playPart, playSong };
    void startPlaying (Mode);
    void stopPlaying() { mode.store (stopped); }
    bool heard (int lane) const;                                        // not muted, and nothing else is soloed
    void tap (int lane, int vel) { taps[(size_t) lane].store (vel); }
    double tempo() const { return hostTempo.load() > 0 ? hostTempo.load() : (double) get ("tempo"); }

    std::atomic<int> mode { stopped };
    std::atomic<double> hostTempo { 0 }, position { 0 };                // position: beats into what is playing
    std::array<std::atomic<int>, tc::numLanes> flash {};                // the panel reads and clears these: how hard a drum was hit
    std::atomic<bool> fromDaw { false };                                // notes are coming from the DAW's own track
    static constexpr int maxParts = 12;

private:
    struct Sequence { std::vector<tc::Note> notes; double length = 0; };
    void refresh();                                                     // something changed: work out the notes again
    tc::Playing knobs() const;
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { makeSequences(); }
    void makeSequences();
    void strike (int lane, int vel, int offset);
    void useKit (std::shared_ptr<tc::Kit>);

    tc::Style style; int part = 1;
    juce::String kitChoice;
    std::map<int, juce::String> ownSounds;                              // lane -> file
    tc::KitLoader loader; juce::ThreadPool loading { juce::ThreadPoolOptions{}.withNumberOfThreads (1) };
    juce::ThreadPool filing { juce::ThreadPoolOptions{}.withNumberOfThreads (1) };
    std::atomic<int> kitOrder { 0 };

    juce::SpinLock lock;                                                // held by the audio thread for a block, and elsewhere only to swap pointers
    std::shared_ptr<tc::Kit> kit;
    std::shared_ptr<Sequence> partNotes, songNotes;
    tc::Voices voices;
    std::array<std::atomic<int>, tc::numLanes> taps {};
    double rate = 48000, beat = 0, seqBpm = 0; bool hostWasRunning = false; int sinceDaw = 1 << 30;
    juce::SmoothedValue<float> volume;
    std::array<std::atomic<float>*, tc::numLanes> level {}, mute {}, solo {}, pitch {}; std::array<bool, tc::numLanes> wasHeard {};
    std::atomic<float> *tune {}, *damp {}, *output {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContraptionProcessor)
};
