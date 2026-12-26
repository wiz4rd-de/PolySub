#include "PresetLibrary.h"

#include "HostParameters.h"
#include "Settings.h"

#include <algorithm>
#include <set>

juce::String foldText(const juce::String& text)
{
    // Base letters of U+00C0 to U+017F.
    static const juce::String letters("aaaaaaaceeeeiiiidnoooooxouuuuytsaaaaaaaceeeeiiiidnooooo/ouuuuyty"
                                      "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkklllllll"
                                      "lllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs");
    juce::String s;
    s.preallocateBytes(text.getNumBytesAsUTF8());
    for (auto p = text.getCharPointer(); !p.isEmpty();)
    {
        const auto c = p.getAndAdvance();
        if (c >= 0x300 && c < 0x370) // combining marks
            continue;
        if (c >= 0xc0 && c < 0x180)
            s += letters[static_cast<int>(c) - 0xc0];
        else
            s += juce::CharacterFunctions::toLowerCase(c);
    }
    return s;
}

PresetEntry PresetLibrary::describe(const polysub::Patch& p)
{
    PresetEntry e;
    e.name = toJuce(p.name);
    e.category = toJuce(p.category);
    e.author = toJuce(p.author);
    e.comment = toJuce(p.comment);
    e.characters = toJuce(polysub::characterSummary(p.sound));
    e.sortKey = foldText(e.name);
    e.searchText = foldText(e.name + "\n" + e.author + "\n" + e.comment + "\n" + e.characters);
    return e;
}

polysub::PresetResult PresetLibrary::read(const juce::File& file, polysub::Patch& patch)
{
    const auto size = file.getSize();
    juce::MemoryBlock data;
    if (size <= 0 || size > maxFileSize || !file.loadFileAsData(data))
        return polysub::PresetResult::NotAPreset;
    return polysub::readPreset({ static_cast<const char*>(data.getData()), data.getSize() }, patch);
}

void PresetLibrary::rescan()
{
    scanned = true;
    entries.clear();
    badFiles.clear();
    const auto& bank = polysub::factoryBank();
    for (size_t i = 0; i < bank.size(); ++i)
    {
        entries.push_back(describe(bank[i]));
        entries.back().factoryIndex = static_cast<int>(i);
    }

    struct Found
    {
        juce::File file;
        juce::String name;
        juce::int64 size;
        juce::Time time;
    };
    std::vector<Found> found;
    for (const auto& f : juce::RangedDirectoryIterator(places::presetFolder(), false, "*.polysub", juce::File::findFiles))
        found.push_back({ f.getFile(), f.getFile().getFileName(), f.getFileSize(), f.getModificationTime() });
    std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.name.compareIgnoreCase(b.name) < 0; });
    truncated = found.size() > static_cast<size_t>(maxUserPresets);
    if (truncated)
        found.resize(static_cast<size_t>(maxUserPresets));

    std::map<juce::String, Cached> kept;
    for (const auto& f : found)
    {
        Cached c;
        if (const auto old = cache.find(f.name); old != cache.end() && old->second.size == f.size && old->second.time == f.time)
            c = std::move(old->second);
        else
        {
            polysub::Patch p;
            c.size = f.size;
            c.time = f.time;
            c.ok = read(f.file, p) == polysub::PresetResult::Loaded;
            if (c.ok)
                c.entry = describe(p);
        }
        c.entry.file = f.file;
        if (c.ok)
            entries.push_back(c.entry);
        else
            badFiles.add(f.name);
        kept.emplace(f.name, std::move(c));
    }
    cache = std::move(kept);

    std::stable_sort(entries.begin(), entries.end(),
                     [](const PresetEntry& a, const PresetEntry& b) { return a.sortKey.compare(b.sortKey) < 0; });
}

const std::vector<PresetEntry>& PresetLibrary::all()
{
    if (!scanned)
        rescan();
    return entries;
}

std::vector<int> PresetLibrary::filter(const PresetFilter& f)
{
    const auto wanted = foldText(f.text.trim());
    std::vector<int> result;
    const auto& list = all();
    for (size_t i = 0; i < list.size(); ++i)
    {
        const auto& e = list[i];
        if ((e.isUser() ? f.user : f.factory) && (f.category.isEmpty() || e.category == f.category)
            && (wanted.isEmpty() || e.searchText.contains(wanted)))
            result.push_back(static_cast<int>(i));
    }
    return result;
}

int PresetLibrary::indexOf(bool isUser, const juce::String& name)
{
    const auto& list = all();
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].isUser() == isUser && list[i].name == name)
            return static_cast<int>(i);
    return -1;
}
