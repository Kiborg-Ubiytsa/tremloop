#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

namespace tl::devices
{
/**
    Bluetooth-наушники (AirPods и другие) как вход открывать нельзя: macOS переводит их в режим гарнитуры
    (моно, 16–24 кГц), а JUCE на таком переключении падает. Выход Bluetooth — можно.
    Определяем по типу подключения в CoreAudio, а на всякий случай ещё и по имени.
*/
bool isBluetooth (const juce::String& deviceName);

/** Входы, которые можно открыть: всё, кроме Bluetooth. */
juce::StringArray safeInputs (juce::AudioIODeviceType& type);

/**
    С чем запускаться: выход — сохранённый, если он на месте, иначе системный; вход — сохранённый или системный,
    если это не Bluetooth, иначе первый подходящий, иначе без входа. Сохранено «без входа» — без входа.
    trustSaved = false — прошлый запуск не смог открыть звук: сохранённое не трогаем.
*/
juce::AudioDeviceManager::AudioDeviceSetup startupSetup (juce::AudioDeviceManager& manager, const juce::XmlElement* saved,
                                                         bool trustSaved);
} // namespace tl::devices
