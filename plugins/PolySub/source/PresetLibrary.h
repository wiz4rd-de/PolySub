#pragma once

// The list of factory and user presets, and the search (§4.5, §5.2).

#include "Patch.h"

#include <juce_core/juce_core.h>

#include <map>
#include <vector>

struct PresetEntry
{
    juce::String name, category, author, comment;
    juce::String characters; ///< character summary, "all J6"
    juce::String searchText; ///< folded
    juce::String sortKey;    ///< folded
    int factoryIndex = -1;   ///< -1 for a user preset
    juce::File file;

    bool isUser() const { return factoryIndex < 0; }
};

struct PresetFilter
{
    juce::String text;
    juce::String category; ///< empty: all
    bool factory = true, user = true;
};

/** Lower case without diacritics. */
juce::String foldText(const juce::String& text);

class PresetLibrary
{
public:
    static constexpr int maxUserPresets = 2000;
    static constexpr juce::int64 maxFileSize = 1024 * 1024;

    /** Reads the folder again. Files that have not changed are not read again. */
    void rescan();
    /** The list; reads the folder the first time. */
    const std::vector<PresetEntry>& all();
    std::vector<int> filter(const PresetFilter& filter);
    int indexOf(bool isUser, const juce::String& name);

    const juce::StringArray& unreadable() const { return badFiles; }
    bool isTruncated() const { return truncated; }

    /** Reads a preset file with all checks of §4.5. */
    static polysub::PresetResult read(const juce::File& file, polysub::Patch& patch);

private:
    struct Cached
    {
        juce::int64 size = 0;
        juce::Time time;
        bool ok = false;
        PresetEntry entry;
    };
    static PresetEntry describe(const polysub::Patch& patch);

    std::vector<PresetEntry> entries;
    std::map<juce::String, Cached> cache; ///< by file name
    juce::StringArray badFiles;
    bool truncated = false, scanned = false;
};
