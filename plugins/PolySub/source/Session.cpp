#include "Session.h"

#include <algorithm>

using polysub::EnginePatch;
using polysub::numParams;
namespace lp = polysub::lp;
namespace pp = polysub::pp;

namespace
{
constexpr double nudgeMs = 500, learnMs = 30000, statusMs = 4000, settingsDelayMs = 300;

size_t at(int i) { return static_cast<size_t>(i); }

PatchTexts cleaned(PatchTexts t)
{
    const auto clean = [](const juce::String& s, int length) { return toJuce(polysub::cleanText(s.toStdString(), length)); };
    t.name = clean(t.name, polysub::maxNameLength);
    t.author = clean(t.author, polysub::maxAuthorLength);
    t.comment = clean(t.comment, polysub::maxCommentLength);
    const auto& categories = polysub::categoryLabels();
    if (std::find(categories.begin(), categories.end(), t.category.toStdString()) == categories.end())
        t.category = "Other";
    return t;
}

polysub::Patch toPatch(const PatchSnapshot& s)
{
    polysub::Patch p;
    p.sound = s.sound;
    p.name = s.texts.name.toStdString();
    p.category = s.texts.category.toStdString();
    p.author = s.texts.author.toStdString();
    p.comment = s.texts.comment.toStdString();
    return p;
}
} // namespace

Session::Session(PolySubAudioProcessor& p) : processor(p), store(p.parameters())
{
    if (const auto file = places::settingsFile(); file.existsAsFile())
        if (const auto read = Settings::fromJson(file.loadFileAsString().toStdString()))
            current = *read;
    useSettings(current);
    startTimerHz(50);
}

Session::~Session()
{
    stopTimer();
    saveSettingsIfDue(true);
}

void Session::update()
{
    std::optional<Stored> stored;
    {
        const juce::ScopedLock lock(storedLock);
        stored.swap(arrived);
    }
    if (stored)
        adopt(*stored);

    tellHost();
    PolySubAudioProcessor::MidiReport report;
    while (processor.popReport(report))
        receive(report);

    const double now = clock();
    if (nudged >= 0 && now - nudgedAt >= nudgeMs)
        finishNudges();
    if (learning && now - learningSince >= learnMs)
        cancelLearning();
    if (statusText.isNotEmpty() && now - statusSince >= statusMs)
        setStatus({});
    saveSettingsIfDue(false);
}

/** Changes made by MIDI controllers reach the host from here (R-C2). */
void Session::tellHost()
{
    store.forHost.takeAll([this](int i) { parameter(i).sendValueChangedMessageToListeners(store.raw(i)); });
}

// ================================================================================================
// Gestures and undo (R-U2, R-U7)
// ================================================================================================

void Session::beginGesture()
{
    finishNudges();
    if (gesture)
        endGesture();
    gesture.emplace();
}

void Session::change(int index, double x)
{
    if (!gesture)
    {
        beginGesture();
        change(index, x);
        endGesture();
        return;
    }
    x = polysub::paramInfo(index).hosted(x);
    auto known = std::find_if(gesture->begin(), gesture->end(), [index](const auto& c) { return c.index == index; });
    if (known == gesture->end())
    {
        if (juce::exactlyEqual(x, position(index)))
            return;
        gesture->push_back({ index, position(index), x });
        known = gesture->end() - 1;
        parameter(index).beginChangeGesture();
    }
    known->after = x;
    parameter(index).setValueNotifyingHost(static_cast<float>(x));
}

void Session::endGesture()
{
    if (!gesture)
        return;
    auto changes = std::move(*gesture);
    gesture.reset();
    for (const auto& c : changes)
        parameter(c.index).endChangeGesture();
    std::erase_if(changes, [](const auto& c) { return juce::exactlyEqual(c.before, c.after); });
    if (!changes.empty())
    {
        Step step;
        step.parameters = std::move(changes);
        addStep(std::move(step));
    }
}

void Session::nudge(int index, double x)
{
    if (nudged != index)
    {
        beginGesture();
        nudged = index;
    }
    nudgedAt = clock();
    change(index, x);
}

void Session::finishNudges()
{
    if (nudged < 0)
        return;
    nudged = -1;
    endGesture();
}

void Session::addStep(Step step)
{
    undoSteps.push_back(std::move(step));
    if (undoSteps.size() > maxSteps)
        undoSteps.pop_front();
    redoSteps.clear();
    touch();
}

void Session::apply(const Step& step, bool forward)
{
    if (step.before != nullptr)
    {
        load(forward ? *step.after : *step.before);
        return;
    }
    for (const auto& c : step.parameters)
    {
        auto& p = parameter(c.index);
        p.beginChangeGesture();
        p.setValueNotifyingHost(static_cast<float>(forward ? c.after : c.before));
        p.endChangeGesture();
    }
    if (step.texts)
    {
        const juce::ScopedLock lock(storedLock);
        patchTexts = forward ? step.texts->second : step.texts->first;
        modifiedFlag = true;
    }
    if (step.chords)
    {
        const juce::ScopedLock lock(storedLock);
        patchChords = forward ? step.chords->second : step.chords->first;
        processor.postChords(patchChords);
        modifiedFlag = true;
    }
}

void Session::undo()
{
    finishNudges();
    endGesture();
    if (undoSteps.empty())
        return;
    auto step = std::move(undoSteps.back());
    undoSteps.pop_back();
    apply(step, false);
    redoSteps.push_back(std::move(step));
    touch();
}

void Session::redo()
{
    finishNudges();
    endGesture();
    if (redoSteps.empty())
        return;
    auto step = std::move(redoSteps.back());
    redoSteps.pop_back();
    apply(step, true);
    undoSteps.push_back(std::move(step));
    touch();
}

// ================================================================================================
// Patch
// ================================================================================================

void Session::setTexts(PatchTexts t)
{
    t = cleaned(std::move(t));
    if (t.name.isEmpty())
        t.name = patchTexts.name;
    if (t == patchTexts)
        return;
    finishNudges();
    Step step;
    step.texts = { patchTexts, t };
    {
        const juce::ScopedLock lock(storedLock);
        patchTexts = std::move(t);
        modifiedFlag = true;
    }
    addStep(std::move(step));
}

PatchSnapshot Session::snapshot() const
{
    PatchSnapshot s;
    for (int i = 0; i < numParams; ++i)
        s.sound.positions[at(i)] = position(i);
    s.sound.chords = patchChords;
    s.texts = patchTexts;
    s.origins = origins;
    s.isModified = isModified();
    return s;
}

PatchSnapshot Session::fromPatch(const polysub::Patch& p, bool isUser)
{
    PatchSnapshot s;
    s.sound = p.sound;
    s.texts = { toJuce(p.name), toJuce(p.category), toJuce(p.author), toJuce(p.comment) };
    s.origins.layers.fill({ s.texts.name, isUser });
    s.origins.isPair = p.choice(polysub::patchParam(pp::keyMode)) != 0;
    return s;
}

void Session::setModified(bool isNowModified)
{
    modifiedFlag = isNowModified;
    unmodifiedAt = store.changes();
}

void Session::load(const PatchSnapshot& s)
{
    {
        const ParameterStore::ScopedLoad scope;
        for (int i = 0; i < numParams; ++i)
        {
            const auto x = static_cast<float>(polysub::paramInfo(i).hosted(s.sound.positions[at(i)]));
            if (!juce::exactlyEqual(x, store.raw(i)))
                parameter(i).setValueNotifyingHost(x);
        }
    }
    processor.postPatch(s.sound);
    const juce::ScopedLock lock(storedLock);
    patchChords = s.sound.chords;
    patchTexts = s.texts;
    origins = s.origins;
    setModified(s.isModified);
    touch();
}

void Session::loadAsStep(const PatchSnapshot& s)
{
    finishNudges();
    endGesture();
    Step step;
    step.before = std::make_shared<const PatchSnapshot>(snapshot());
    step.after = std::make_shared<const PatchSnapshot>(s);
    load(s);
    addStep(std::move(step));
}

void Session::initPatch() { loadAsStep(fromPatch(polysub::factoryBank()[0], false)); }

void Session::startFrom(int style)
{
    using polysub::layerParam;
    using polysub::patchParam;
    constexpr int cs = static_cast<int>(polysub::Style::CS);
    const auto& recipe = polysub::recipe(style).sound.positions;
    auto s = snapshot();
    auto& x = s.sound.positions;
    s.isModified = true;
    s.origins.isPair = style == cs;

    if (style == cs)
    {
        for (int l = 0; l < 2; ++l)
            for (int i = 0; i < lp::count; ++i)
                x[at(layerParam(l, i))] = recipe[at(layerParam(l, i))];
        x[at(patchParam(pp::keyMode))] = recipe[at(patchParam(pp::keyMode))];
    }
    else
    {
        const bool leavesCs = selectedLayer == 0 && choice(patchParam(pp::keyMode)) == 1
                              && polysub::commonStyle(store, 0) == cs && polysub::commonStyle(store, 1) == cs;
        for (int i = 0; i < lp::count; ++i)
            x[at(layerParam(selectedLayer, i))] = recipe[at(layerParam(0, i))];
        if (leavesCs)
            x[at(patchParam(pp::keyMode))] = 0;
    }
    loadAsStep(s);
}

void Session::setAllStyles(int style)
{
    beginGesture();
    polysub::forAllStyles(selectedLayer, style, [this](int i, double x) { change(i, x); });
    endGesture();
}

void Session::copyLayer(int from)
{
    auto s = snapshot();
    for (int i = 0; i < lp::count; ++i)
        s.sound.positions[at(polysub::layerParam(1 - from, i))] = s.sound.positions[at(polysub::layerParam(from, i))];
    s.sound.chords[at(1 - from)] = s.sound.chords[at(from)];
    s.origins.layers[at(1 - from)] = s.origins.layers[at(from)];
    s.origins.isPair = false;
    s.isModified = true;
    loadAsStep(s);
}

void Session::swapLayers()
{
    auto s = snapshot();
    for (int i = 0; i < lp::count; ++i)
        std::swap(s.sound.positions[at(polysub::layerParam(0, i))], s.sound.positions[at(polysub::layerParam(1, i))]);
    std::swap(s.sound.chords[0], s.sound.chords[1]);
    std::swap(s.origins.layers[0], s.origins.layers[1]);
    s.isModified = true;
    loadAsStep(s);
}

void Session::copyToOtherLayer(int index)
{
    if (polysub::isLayerParam(index))
        change(polysub::layerParam(1 - polysub::layerOf(index), polysub::localOf(index)), position(index));
}

// ================================================================================================
// Presets (§4.5, F-2, F-3, F-12, F-13)
// ================================================================================================

int Session::loadTarget() const
{
    if (choice(polysub::patchParam(pp::keyMode)) == 0)
        return wholePatch;
    // With layer A selected, a sound that plays both layers itself is replaced as a whole: its layer B would not fit.
    return selectedLayer == 0 && origins.isPair ? wholePatch : selectedLayer;
}

void Session::place(const polysub::Patch& p, bool isUser, int target)
{
    auto loaded = fromPatch(p, isUser);
    if (target == wholePatch)
    {
        loadAsStep(loaded);
        return;
    }
    auto s = snapshot();
    polysub::placeInLayer(s.sound, p.sound, target);
    // The patch is called like the preset in layer A until the player gives it a name.
    if (target == 0 && s.texts.name == s.origins.layers[0].name)
        s.texts = loaded.texts;
    s.origins.layers[at(target)] = loaded.origins.layers[0];
    s.origins.isPair = false;
    s.isModified = true;
    loadAsStep(s);
}

polysub::PresetResult Session::loadPreset(const PresetEntry& entry, int target)
{
    if (entry.isUser())
        return importPreset(entry.file, target);
    place(polysub::factoryBank()[at(entry.factoryIndex)], false, target);
    return polysub::PresetResult::Loaded;
}

polysub::PresetResult Session::importPreset(const juce::File& file, int target)
{
    polysub::Patch p;
    const auto result = PresetLibrary::read(file, p);
    if (result == polysub::PresetResult::Loaded)
        place(p, true, target);
    return result;
}

bool Session::exportPreset(const juce::File& file)
{
    return places::writeWholeFile(file, polysub::writePreset(toPatch(snapshot())));
}

const PresetEntry* Session::neighbour(int direction)
{
    const auto list = library.filter(display.filter);
    if (list.empty())
        return nullptr;
    const auto& all = library.all();
    const int here = library.indexOf(origin().isUser, origin().name);
    const int n = static_cast<int>(list.size());
    int place = direction > 0 ? 0 : n - 1;
    if (const auto found = std::find(list.begin(), list.end(), here); found != list.end())
        place = (static_cast<int>(found - list.begin()) + direction + n) % n;
    return &all[at(list[at(place)])];
}

Session::SaveResult Session::savePreset(const PatchTexts& newTexts, bool replace)
{
    finishNudges();
    const auto t = cleaned(newTexts);
    if (t.name.isEmpty())
        return SaveResult::Failed;
    const auto file = places::presetFolder().getChildFile(toJuce(polysub::presetFileName(t.name.toStdString())));
    if (!replace && file.exists())
        return SaveResult::Exists;
    auto s = snapshot();
    s.texts = t;
    if (!places::writeWholeFile(file, polysub::writePreset(toPatch(s))))
        return SaveResult::Failed;
    {
        const juce::ScopedLock lock(storedLock);
        patchTexts = t;
        origins.layers.fill({ t.name, true });
        origins.isPair = choice(polysub::patchParam(pp::keyMode)) != 0;
        setModified(false);
    }
    library.rescan();
    touch();
    return SaveResult::Saved;
}

Session::SaveResult Session::renamePreset(const PresetEntry& entry, const juce::String& newName, bool replace)
{
    const auto name = cleaned({ newName, {}, {}, {} }).name;
    if (!entry.isUser() || name.isEmpty())
        return SaveResult::Failed;
    const auto old = entry.file;
    const auto oldName = entry.name;
    const auto target = old.getSiblingFile(toJuce(polysub::presetFileName(name.toStdString())));
    const bool isSameFile = target == old; // on some systems also when upper and lower case differ
    if (!replace && target.exists() && !isSameFile)
        return SaveResult::Exists;
    polysub::Patch p;
    if (PresetLibrary::read(old, p) != polysub::PresetResult::Loaded)
        return SaveResult::Failed;
    p.name = name.toStdString();
    if (isSameFile && target.getFileName() != old.getFileName())
    {
        // Only upper and lower case differ: a direct move would do nothing.
        const auto between = old.getNonexistentSibling();
        if (!old.moveFileTo(between) || !between.moveFileTo(target))
            return SaveResult::Failed;
    }
    if (!places::writeWholeFile(target, polysub::writePreset(p)))
        return SaveResult::Failed;
    if (!isSameFile)
        old.deleteFile();
    {
        const juce::ScopedLock lock(storedLock);
        const PatchOrigin before { oldName, true };
        if (origins.layers[0] == before && patchTexts.name == oldName)
            patchTexts.name = name;
        for (auto& o : origins.layers)
            if (o == before)
                o.name = name;
    }
    library.rescan();
    touch();
    return SaveResult::Saved;
}

void Session::deletePreset(const PresetEntry& entry)
{
    if (!entry.isUser())
        return;
    const auto& o = origins.layers;
    const bool isLoaded = std::find(o.begin(), o.end(), PatchOrigin { entry.name, true }) != o.end();
    entry.file.deleteFile();
    if (isLoaded)
    {
        const juce::ScopedLock lock(storedLock);
        modifiedFlag = true;
    }
    library.rescan();
    touch();
}

// ================================================================================================
// Settings (§4.6, R-P4)
// ================================================================================================

void Session::useSettings(const Settings& s)
{
    {
        const juce::ScopedLock lock(storedLock);
        current = s;
    }
    processor.postSettings(s.forEngine());
    touch();
}

void Session::changeSettings(const std::function<void(Settings&)>& change)
{
    auto s = current;
    change(s);
    if (s == current)
        return;
    useSettings(s);
    settingsUnsaved = true;
    settingsChangedAt = clock();
}

void Session::saveSettingsIfDue(bool now)
{
    if (!settingsUnsaved || (!now && clock() - settingsChangedAt < settingsDelayMs))
        return;
    settingsUnsaved = false;
    places::writeWholeFile(places::settingsFile(), current.toJson());
}

void Session::selectLayer(int l)
{
    const juce::ScopedLock lock(storedLock);
    selectedLayer = l;
    touch();
}

void Session::selectView(View v)
{
    const juce::ScopedLock lock(storedLock);
    selectedView = v;
    touch();
}

// ================================================================================================
// MIDI: learning, program change, the on-screen keyboard
// ================================================================================================

void Session::setStatus(const juce::String& text)
{
    statusText = text;
    statusSince = clock();
    touch();
}

void Session::learnController(int index)
{
    if (isLearningChord())
        toggleChordLearning(chordLayer);
    learning = true;
    setLearnTarget(index);
}

void Session::setLearnTarget(int index)
{
    learningFor = index;
    learningSince = clock();
    processor.learningController = index >= 0;
    setStatus({});
}

void Session::cancelLearning()
{
    learning = false;
    learningFor = -1;
    processor.learningController = false;
    touch();
}

void Session::receive(const PolySubAudioProcessor::MidiReport& r)
{
    using Kind = PolySubAudioProcessor::MidiReport::Kind;
    switch (r.kind)
    {
        case Kind::Controller:
            if (!learning || learningFor < 0)
                return;
            if (polysub::isReservedController(r.a))
            {
                setStatus("CC " + juce::String(r.a) + " is reserved and cannot be assigned.");
                return;
            }
            changeSettings([&](Settings& s) { s.ccMap[at(r.a)] = static_cast<std::int16_t>(learningFor); });
            cancelLearning();
            return;
        case Kind::NoteOn: chordKey(r.a, true); return;
        case Kind::NoteOff: chordKey(r.a, false); return;
        case Kind::ProgramChange:
            if (current.programChange && r.a < static_cast<int>(library.all().size()))
            {
                const auto entry = library.all()[at(r.a)];
                loadPreset(entry, wholePatch); // the same sound whatever the editor shows
            }
            return;
    }
}

void Session::toggleChordLearning(int l)
{
    if (isLearning())
        cancelLearning();
    chordLayer = isLearningChord() ? -1 : l;
    chordKeys.clear();
    chordDown.clear();
    processor.learningChord = isLearningChord();
    touch();
}

void Session::chordKey(int key, bool down)
{
    if (!isLearningChord())
        return;
    if (down)
    {
        chordKeys.insert(key);
        chordDown.insert(key);
        return;
    }
    chordDown.erase(key);
    if (!chordDown.empty() || chordKeys.empty())
        return;

    std::vector<int> offsets;
    for (const int k : chordKeys)
        offsets.push_back(k - *chordKeys.begin());
    const int l = chordLayer;
    toggleChordLearning(l);

    auto chordsAfter = patchChords;
    chordsAfter[at(l)] = polysub::makeChord(offsets);
    finishNudges();
    Step step;
    step.chords = { patchChords, chordsAfter };
    const int chordSwitch = polysub::layerParam(l, lp::voiceChord);
    step.parameters = { { chordSwitch, position(chordSwitch), 1.0 } };
    apply(step, true);
    addStep(std::move(step));
}

void Session::playKey(int key, int velocity)
{
    if (isLearningChord())
        chordKey(key, true);
    else
        processor.postKeyboard(polysub::Event::Kind::NoteOn, key, velocity);
}

void Session::releaseKey(int key)
{
    if (isLearningChord() && chordDown.contains(key))
        chordKey(key, false);
    else
        processor.postKeyboard(polysub::Event::Kind::NoteOff, key, 64);
}

// ================================================================================================
// Plugin state (§4.7, R-P1, R-P2)
// ================================================================================================

namespace ids
{
const juce::Identifier name { "patchName" }, category { "patchCategory" }, author { "patchAuthor" },
    comment { "patchComment" }, chordA { "chordA" }, chordB { "chordB" }, originName { "presetName" },
    originIsUser { "presetIsUser" }, originNameB { "presetNameB" }, originIsUserB { "presetIsUserB" },
    originIsPair { "presetIsPair" }, modified { "modified" }, layer { "selectedLayer" }, view { "selectedView" },
    settings { "settings" };
} // namespace ids

void Session::writeToState(juce::AudioProcessorValueTreeState& apvts)
{
    tellHost();
    Stored s;
    {
        const juce::ScopedLock lock(storedLock);
        s = arrived ? *arrived
                    : Stored { patchTexts, origins, patchChords, current, selectedLayer, selectedView, isModified() };
    }
    auto& tree = apvts.state;
    const auto set = [&tree](const juce::Identifier& id, const juce::var& v) { tree.setProperty(id, v, nullptr); };
    const auto chordText = [](const polysub::Chord& c)
    {
        juce::StringArray numbers;
        for (int i = 0; i < c.size; ++i)
            numbers.add(juce::String(static_cast<int>(c.offsets[at(i)])));
        return numbers.joinIntoString(" ");
    };
    set(ids::name, s.texts.name);
    set(ids::category, s.texts.category);
    set(ids::author, s.texts.author);
    set(ids::comment, s.texts.comment);
    set(ids::chordA, chordText(s.chords[0]));
    set(ids::chordB, chordText(s.chords[1]));
    set(ids::originName, s.origins.layers[0].name);
    set(ids::originIsUser, s.origins.layers[0].isUser ? 1 : 0);
    set(ids::originNameB, s.origins.layers[1].name);
    set(ids::originIsUserB, s.origins.layers[1].isUser ? 1 : 0);
    set(ids::originIsPair, s.origins.isPair ? 1 : 0);
    set(ids::modified, s.isModified ? 1 : 0);
    set(ids::layer, s.layer);
    set(ids::view, static_cast<int>(s.view));
    set(ids::settings, toJuce(s.settings.toJson()));
}

void Session::readFromState(juce::AudioProcessorValueTreeState& apvts)
{
    const auto& tree = apvts.state;
    const auto chord = [&tree](const juce::Identifier& id)
    {
        std::vector<int> offsets;
        for (const auto& n : juce::StringArray::fromTokens(tree[id].toString(), " ", {}))
            offsets.push_back(n.getIntValue());
        return polysub::makeChord(offsets);
    };
    Stored s;
    s.texts = cleaned({ tree.getProperty(ids::name, "Init").toString(), tree.getProperty(ids::category, "Other").toString(),
                        tree[ids::author].toString(), tree[ids::comment].toString() });
    if (s.texts.name.isEmpty())
        s.texts.name = "Init";
    auto& [a, b] = s.origins.layers;
    a = { tree.getProperty(ids::originName, "Init").toString(), static_cast<int>(tree[ids::originIsUser]) != 0 };
    // Up to 1.2.0 a preset was always the whole patch.
    b = { tree.getProperty(ids::originNameB, a.name).toString(), static_cast<int>(tree.getProperty(ids::originIsUserB, a.isUser ? 1 : 0)) != 0 };
    s.origins.isPair = static_cast<int>(tree.getProperty(ids::originIsPair, choice(polysub::patchParam(pp::keyMode)) != 0 ? 1 : 0)) != 0;
    s.chords = { chord(ids::chordA), chord(ids::chordB) };
    s.isModified = static_cast<int>(tree[ids::modified]) != 0;
    s.layer = juce::jlimit(0, 1, static_cast<int>(tree[ids::layer]));
    s.view = static_cast<View>(juce::jlimit(0, 2, static_cast<int>(tree[ids::view])));
    s.settings = Settings::fromJson(tree[ids::settings].toString().toStdString()).value_or(Settings());

    // The engine gets the new sound at once, whatever thread the host uses for this call.
    EnginePatch sound;
    for (int i = 0; i < numParams; ++i)
        sound.positions[at(i)] = position(i);
    sound.chords = s.chords;
    processor.postPatch(sound);

    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        const juce::ScopedLock lock(storedLock);
        arrived.reset();
        adopt(s);
        return;
    }
    const juce::ScopedLock lock(storedLock);
    arrived = std::move(s);
}

void Session::adopt(const Stored& s)
{
    if (nudged >= 0 || gesture)
    {
        nudged = -1;
        endGesture();
    }
    undoSteps.clear();
    redoSteps.clear();
    useSettings(s.settings);
    const juce::ScopedLock lock(storedLock);
    patchTexts = s.texts;
    origins = s.origins;
    patchChords = s.chords;
    selectedLayer = s.layer;
    selectedView = s.view;
    setModified(s.isModified);
    touch();
}
