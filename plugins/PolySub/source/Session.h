#pragma once

// The state of one plugin instance outside the audio thread: patch texts, undo, presets, settings, MIDI
// learn and the display state of the interface. It lives as long as the processor, so all of it goes on
// while the editor is closed. Message thread only, except where noted.

#include "PluginProcessor.h"
#include "PresetLibrary.h"
#include "Settings.h"

#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <vector>

struct PatchTexts
{
    juce::String name = "Init", category = "Other", author, comment;
    bool operator==(const PatchTexts&) const = default;
};

/** The preset a patch or one of its layers came from. */
struct PatchOrigin
{
    juce::String name = "Init";
    bool isUser = false;
    bool operator==(const PatchOrigin&) const = default;
};

struct PatchOrigins
{
    std::array<PatchOrigin, 2> layers {}; ///< the first one is that of the patch as well
    bool isPair = false; ///< both layers and the key mode come from the same preset, one that plays both layers
};

/** A complete sound with all that belongs to it. */
struct PatchSnapshot
{
    polysub::EnginePatch sound;
    PatchTexts texts;
    PatchOrigins origins;
    bool isModified = false;
};

enum class View
{
    Play,
    Sound,
    Matrix
};

/** Kept while the instance lives, but not saved (§5.3). */
struct DisplayState
{
    int tab = 0;
    int envelopePage = 0, lfoPage = 0;
    bool routing = false;
    PresetFilter filter;
    double modWheel = 0; ///< place of the wheel strip, 0..1
};

class Session final : private juce::Timer
{
public:
    explicit Session(PolySubAudioProcessor& processor);
    ~Session() override;

    // ---- Values ---------------------------------------------------------------------------------------------------
    ParameterStore& values() { return store; }
    double position(int index) const { return store.position(index); }
    int choice(int index) const { return store.choice(index); }
    double value(int index) const { return store.value(index); }

    /** One gesture is one host gesture per parameter it changes, and one undo step. Changes outside of a
        gesture are a gesture of their own. */
    void beginGesture();
    void change(int index, double position);
    void endGesture();
    bool isInGesture() const { return gesture.has_value(); }
    /** Wheel notches and key presses: calls for the same parameter within 500 ms are one gesture. */
    void nudge(int index, double position);
    /** Ends a gesture of nudges now. */
    void finishNudges();

    void undo();
    void redo();
    bool canUndo() const { return !undoSteps.empty() || nudged >= 0; }
    bool canRedo() const { return !redoSteps.empty(); }

    // ---- Patch ----------------------------------------------------------------------------------------------------
    const PatchTexts& texts() const { return patchTexts; }
    void setTexts(PatchTexts newTexts);
    const std::array<polysub::Chord, 2>& chords() const { return patchChords; }
    /** What the next preset takes the place of: that of the layer it goes to, or that of the patch. */
    const PatchOrigin& origin() const { return origins.layers[loadTarget() == 1 ? 1 : 0]; }
    bool isModified() const { return modifiedFlag || store.changes() != unmodifiedAt; }

    void initPatch();
    void startFrom(int style);     ///< F-4
    void setAllStyles(int style);  ///< F-5
    void copyLayer(int from);      ///< F-11
    void swapLayers();
    void copyToOtherLayer(int parameter);

    // ---- Presets --------------------------------------------------------------------------------------------------
    PresetLibrary& presets() { return library; }
    /** Where a preset goes that the player picks now (F-2): 0 or 1 for a layer, or wholePatch. */
    int loadTarget() const;
    static constexpr int wholePatch = -1;
    /** Loads an entry of the list; the result is not Loaded when its file is not readable any more. */
    polysub::PresetResult loadPreset(const PresetEntry& entry) { return loadPreset(entry, loadTarget()); }
    polysub::PresetResult importPreset(const juce::File& file) { return importPreset(file, loadTarget()); }
    bool exportPreset(const juce::File& file);
    /** Previous (-1) or next (+1) in the current result list. The entry to load, or null. */
    const PresetEntry* neighbour(int direction);

    enum class SaveResult
    {
        Saved,
        Exists,
        Failed
    };
    SaveResult savePreset(const PatchTexts& newTexts, bool replace);
    SaveResult renamePreset(const PresetEntry& entry, const juce::String& newName, bool replace);
    void deletePreset(const PresetEntry& entry);

    // ---- Settings -------------------------------------------------------------------------------------------------
    const Settings& settings() const { return current; }
    void changeSettings(const std::function<void(Settings&)>& change);

    // ---- Layer, view, display -------------------------------------------------------------------------------------
    int layer() const { return selectedLayer; }
    void selectLayer(int layer);
    View view() const { return selectedView; }
    void selectView(View view);
    DisplayState display;

    // ---- MIDI learn (F-8) -----------------------------------------------------------------------------------------
    /** -1: the next control that is touched becomes the target. */
    void learnController(int parameter);
    void setLearnTarget(int parameter);
    void cancelLearning();
    bool isLearning() const { return learning; }
    int learnTarget() const { return learningFor; }

    // ---- Chord learning (F-10) -----------------------------------------------------------------------------------
    void toggleChordLearning(int layer);
    bool isLearningChord() const { return chordLayer >= 0; }
    /** Keys of the on-screen keyboard. */
    void playKey(int key, int velocity);
    void releaseKey(int key);

    // ---- Messages of the status line -----------------------------------------------------------------------------
    void setStatus(const juce::String& text);
    const juce::String& status() const { return statusText; }

    /** Changes with everything of this class that the interface shows, except parameter values. */
    std::uint32_t revision() const { return revisionCount; }
    void touch() { ++revisionCount; }

    /** Time in ms; tests move it. */
    std::function<double()> clock = [] { return juce::Time::getMillisecondCounterHiRes(); };
    /** What the timer does, for tests without a message loop. */
    void update();

    // ---- Any thread -----------------------------------------------------------------------------------------------
    void writeToState(juce::AudioProcessorValueTreeState& apvts);
    void readFromState(juce::AudioProcessorValueTreeState& apvts);

private:
    struct ParameterChange
    {
        int index = 0;
        double before = 0, after = 0;
    };
    /** Either single values or a whole patch. */
    struct Step
    {
        std::vector<ParameterChange> parameters;
        std::optional<std::pair<PatchTexts, PatchTexts>> texts;
        std::optional<std::pair<std::array<polysub::Chord, 2>, std::array<polysub::Chord, 2>>> chords;
        std::shared_ptr<const PatchSnapshot> before, after;
    };
    /** The session's part of the plugin state. */
    struct Stored
    {
        PatchTexts texts;
        PatchOrigins origins;
        std::array<polysub::Chord, 2> chords {};
        Settings settings;
        int layer = 0;
        View view = View::Play;
        bool isModified = false;
    };
    static constexpr size_t maxSteps = 100;

    void timerCallback() override { update(); }
    HostParameter& parameter(int index) { return processor.parameter(index); }
    PatchSnapshot snapshot() const;
    static PatchSnapshot fromPatch(const polysub::Patch& patch, bool isUser);
    polysub::PresetResult loadPreset(const PresetEntry& entry, int target);
    polysub::PresetResult importPreset(const juce::File& file, int target);
    void place(const polysub::Patch& patch, bool isUser, int target);
    /** The procedure of F-2. */
    void load(const PatchSnapshot& snapshot);
    void loadAsStep(const PatchSnapshot& snapshot);
    void addStep(Step step);
    void apply(const Step& step, bool forward);
    void setModified(bool isModified);
    void adopt(const Stored& stored);
    void useSettings(const Settings& settings);
    void tellHost();
    void receive(const PolySubAudioProcessor::MidiReport& report);
    void chordKey(int key, bool down);
    void saveSettingsIfDue(bool now);

    PolySubAudioProcessor& processor;
    ParameterStore& store;
    PresetLibrary library;

    PatchTexts patchTexts;
    PatchOrigins origins;
    std::array<polysub::Chord, 2> patchChords {};
    bool modifiedFlag = false;
    std::uint32_t unmodifiedAt = 0;

    Settings current;
    bool settingsUnsaved = false;
    double settingsChangedAt = 0;

    int selectedLayer = 0;
    View selectedView = View::Play;

    std::optional<std::vector<ParameterChange>> gesture;
    int nudged = -1;
    double nudgedAt = 0;
    std::deque<Step> undoSteps, redoSteps;

    bool learning = false;
    int learningFor = -1;
    double learningSince = 0;
    int chordLayer = -1;
    std::set<int> chordKeys, chordDown;

    juce::String statusText;
    double statusSince = 0;
    std::uint32_t revisionCount = 0;

    juce::CriticalSection storedLock; ///< guards the fields of Stored against state calls of other threads
    std::optional<Stored> arrived;    ///< a state set by another thread

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Session)
};
