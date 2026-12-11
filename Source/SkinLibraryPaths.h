#pragma once

#include <JuceHeader.h>

namespace GBDVSkinLibrary
{
inline juce::File getRootDirectory()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Hunterice Audio")
        .getChildFile("GBDV-1")
        .getChildFile("Skins");
}

inline juce::File getCatalogueFile()
{
    return getRootDirectory().getChildFile("skin-library.json");
}

inline juce::File getArtworkFile(int sourceId)
{
    if (sourceId < 1 || sourceId > 114)
        return {};

    const auto inbox = getRootDirectory().getChildFile("inbox");
    const auto jpg = inbox.getChildFile(juce::String(sourceId) + ".jpg");
    if (jpg.existsAsFile())
        return jpg;

    const auto png = inbox.getChildFile(juce::String(sourceId) + ".png");
    return png;
}
} // namespace GBDVSkinLibrary
