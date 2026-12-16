#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <array>
#include <bitset>
#include <memory>
#include "Demon.h"
#include "Vocoder.h"
#include "Chaos.h"
#include "Cloud.h"
#include "Tape.h"
#include "Space.h"
#include "Output.h"
#include "Sampler.h"
#include "Presets.h"
#include "Link.h"
#include "Ending.h"

#define GZT_VERSION "v2.0 test 1"
#ifndef GZT_BUILD_DATE
 #define GZT_BUILD_DATE __DATE__
#endif

// one MIDI control linked to one parameter
struct MidiBinding
{
    int kind = 0;        // 0 = CC, 1 = note (pads, keys)
    int channel = 0;     // 1..16, 0 = any channel
    int number = 0;      // CC number or note number
    juce::String paramID;
    int mode = 0;        // buttons: 0 = momentary (held = on), 1 = toggle (press = on/off)

    juce::String describe() const
    {
        juce::String s = kind == 0 ? "CC " + juce::String (number) : juce::MidiMessage::getMidiNoteName (number, true, true, 3);
        s << (channel == 0 ? " (any ch)" : " (ch " + juce::String (channel) + ")");
        return s;
    }
};

class TransmitterProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TransmitterProcessor();
    ~TransmitterProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Glizzarine Transmitter 2"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return (int) factoryPresets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // ---------- presets (message thread)
    static juce::File dataFolder();          // Documents\Glizzarine Transmitter 2
    static juce::File userPresetFolder();
    static juce::StringArray userPresetNames();
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);
    juce::String currentPresetName() const { return presetName; }
    static bool isSetupParam (const juce::String& id);

    // ---------- MIDI learn (message thread). Links are saved globally in Documents\Glizzarine Transmitter 2\MidiMap.xml
    void startLearn (const juce::String& paramID);
    void cancelLearn();
    juce::String learningParam() const { return learnParamId; }
    void forget (const juce::String& paramID);
    juce::String bindingText (const juce::String& paramID) const;
    int bindingMode (const juce::String& paramID) const;
    void setBindingMode (const juce::String& paramID, int mode);
    const juce::Array<MidiBinding>& getBindings() const { return bindings; }
    void removeBinding (int index);
    void resetKeyLabDefaults();
    void clearAllBindings();
    void startQuickLearn();
    void skipQuickLearn();
    void stopQuickLearn();
    bool quickLearnActive() const { return quickIndex >= 0; }
    juce::String quickLearnPrompt() const;
    static const juce::StringArray& mainKnobIds();    // KeyLab knobs 1-9
    static const juce::StringArray& mainFaderIds();   // KeyLab faders 1-9
    static const juce::StringArray& hitIds();         // pads
    int bindingsVersion() const { return bindingsChanged.load(); }

    // ---------- sample (message thread)
    bool loadSample (const juce::File& f);
    void clearSample();
    juce::String getSampleName() const { return sampleFile.getFileName(); }
    std::vector<float> getSamplePeaks() const { const juce::ScopedLock sl (peakLock); return samplePeaks; }
    float sampleProgress() const { return smpProgress.load(); }

    // ---------- ending + linked tracks (message thread)
    static const juce::StringArray& sharedIds();     // ending settings that are the same on every linked track
    static const juce::StringArray& roleNames();
    static const juce::StringArray& endingPresetNames();
    void applyEndingPreset (int index);
    std::vector<std::shared_ptr<gz::LinkMember>> linkedTracks() const;
    bool isMe (const std::shared_ptr<gz::LinkMember>& m) const { return m == member; }
    juce::String trackName() const { return juce::String::fromUTF8 (member->getName().c_str()); }
    void setTrackName (const juce::String& name, bool byUser);
    void setPartner (juce::uint32 uid) { partnerUid = uid; }
    juce::uint32 getPartner() const { return partnerUid.load(); }
    int liveBarShown() const { return liveBar.load(); }
    void keepLiveBar();                              // EXPLODE was pressed at a good moment: make it the fixed bar
    void updateTrackProperties (const TrackProperties& properties) override;
    gz::EndingEngine ending;
    std::atomic<double> barShown { 1.0 };
    static constexpr int gridCols = 64, gridRows = 16;
    std::array<std::array<std::atomic<float>, gridRows>, gridCols> grid;   // spectrum of the last bar
    std::atomic<int> gridCol { 0 };
    std::atomic<bool> editorOpen { false };

    // ---------- display
    std::atomic<float> meterIn { 0.0f }, meterOut { 0.0f }, gainReduction { 0.0f }, levelMatchDb { 0.0f };
    std::atomic<int> keysHeld { 0 };
    std::atomic<float> bpmShown { 120.0f };
    std::atomic<bool> hostPlayingShown { false };
    static constexpr int scopeSize = 512;
    std::array<std::atomic<float>, scopeSize> scope;
    std::atomic<int> scopeWrite { 0 };
    std::array<std::atomic<float>, gz::VocoderSynth::numBands> bands;
    gz::ChaosEngine chaos;

private:
    struct P;   // parameter snapshot, see .cpp
    void readParams (P& p);
    void processRange (int start, int len, const P& p, const juce::AudioBuffer<float>& buffer, juce::AudioBuffer<float>& out);
    void handleMidi (const juce::MidiMessage& m);
    void applyBinding (int paramIndex, int mode, float value01, bool press, bool isNoteOrButton);
    void rebuildMidiTables();
    void saveBindings();
    void loadBindings();
    void timerCallback() override;
    void applyPresetValues (const FactoryPreset& fp);
    void vocNoteOn (int note, float vel);
    void vocNoteOff (int note);

    // linking
    void syncShared();
    void joinGroup (juce::uint64 id);
    std::shared_ptr<gz::LinkMember> member { std::make_shared<gz::LinkMember>() };
    std::shared_ptr<gz::LinkGroup> group;
    juce::CriticalSection linkLock;                  // message / host threads only
    std::vector<juce::RangedAudioParameter*> sharedPrms;
    std::vector<float> sharedSeen;
    std::shared_ptr<gz::TrackTape> tapeRec, partnerTape;
    juce::SpinLock partnerLock;                      // the audio thread only tries
    std::atomic<juce::uint32> partnerUid { 0 };
    bool nameByUser = false;
    std::atomic<int> liveBar { 0 }, liveAsk { 0 };
    bool liveMine = false, lastExplode = false;
    double tapeRate = 0.0;

    // the Transmitter side is completely out of the way until one of its effects is used
    gz::History dryL, dryR;
    juce::int64 dryW = 0;
    float fxMix = 0.0f;
    int fxHold = 0, latency = 0;
    float lastKeyEnv = 0.0f;
    juce::int64 hostSample = 0, expectedSample = -1;
    bool wasPlaying = false;

    // spectrum display
    std::array<gz::Biquad, gridRows> gridBp;
    std::array<float, gridRows> gridEnv {};
    int gridLast = -1;
    void feedGrid (const float* L, const float* R, int n, double ppq);

    gz::DemonVoice demon;
    gz::VocoderSynth voc;
    gz::GrainCloud cloud;
    gz::TapeAge tape;
    gz::EchoDelay echo;
    gz::Reverb reverb;
    gz::OutputStage output;
    gz::SamplePlayer sampler;

    static constexpr int maxChunk = 512;
    std::vector<float> bufL, bufR, smpL, smpR, vocL, vocR, keyEnv, mono;
    double sr = 48000.0;

    // host clock (per block)
    double blockPpq = 0.0, ppqPerSample = 0.0, bpm = 120.0, hostSeconds = 0.0, barPpq = 4.0;
    bool hostPlaying = false;

    // input gate + mic
    float gateEnv = 0.0f, gateGain = 1.0f;
    gz::Smooth micSm, smpSm, vocMixSm;

    // keyboard state
    std::bitset<128> physHeld, sustained;
    bool sustainPedal = false, lastLatch = false;
    float bendSemis = 0.0f;
    bool lastSmpTrigger = false;

    // parameters by index (for MIDI)
    juce::Array<juce::RangedAudioParameter*> paramList;
    std::vector<std::atomic<float>*> rawValues;
    std::vector<bool> paramIsBool;
    std::unique_ptr<std::atomic<float>[]> pendingNorm;
    std::unique_ptr<std::atomic<bool>[]> pendingFlag;

    // MIDI tables: [channel 0..15][number] -> paramIndex * 2 + mode, or -1
    std::array<std::array<std::atomic<int>, 128>, 16> ccTable, noteTable;
    std::array<std::array<uint8_t, 128>, 16> ccLast {};   // last value per CC, to find button presses
    juce::Array<MidiBinding> bindings;
    std::atomic<int> learnIndex { -1 };          // parameter index waiting for MIDI
    std::atomic<int> learnedEvent { -1 };        // kind << 16 | channel << 8 | number
    juce::String learnParamId;
    int quickIndex = -1;
    std::atomic<int> bindingsChanged { 0 };

    // sample data (swapped on the message thread under the lock; audio thread only try-locks)
    juce::SpinLock sampleLock;
    std::unique_ptr<gz::SampleData> sampleData;
    juce::File sampleFile;
    juce::CriticalSection peakLock;
    std::vector<float> samplePeaks;
    std::atomic<float> smpProgress { -1.0f };
    juce::AudioFormatManager formats;

    int currentPreset = 0;
    juce::String presetName { "Init" };
    int scopeDecim = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransmitterProcessor)
};
