#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace tl
{
/** Настройки между запусками: звук, тема, метроном, сигналы, текущая песня, пройдено ли обучение. */
class Settings
{
public:
    Settings()
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "TREMOLOOP";
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
        o.folderName = "TREMOLOOP";
        file = std::make_unique<juce::PropertiesFile> (o);
    }

    juce::PropertiesFile& props() { return *file; }

    std::unique_ptr<juce::XmlElement> audioState() { return file->getXmlValue ("audio"); }
    void setAudioState (const juce::XmlElement* xml)
    {
        if (xml != nullptr) file->setValue ("audio", xml);
        file->saveIfNeeded();
    }

    bool flag (const char* key, bool fallback) { return file->getBoolValue (key, fallback); }
    int number (const char* key, int fallback) { return file->getIntValue (key, fallback); }
    juce::String text (const char* key) { return file->getValue (key); }
    void set (const char* key, const juce::var& v) { file->setValue (key, v); file->saveIfNeeded(); }

private:
    std::unique_ptr<juce::PropertiesFile> file;
};
} // namespace tl
