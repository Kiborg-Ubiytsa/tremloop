#pragma once

#include <functional>
#include <vector>

#include <juce_audio_devices/juce_audio_devices.h>

#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace tl
{
/**
    Экран «Звук»: выход, вход, канал входа, частота, буфер. Открывается на стопе.
    Микрофоны Bluetooth-наушников в списке входов не показываем — их открытие роняет звук (см. audio/Devices.h).
*/
class AudioView final : public juce::Component, private juce::ChangeListener
{
public:
    AudioView (Theme& theme, juce::AudioDeviceManager& manager, bool monitor);
    ~AudioView() override;

    std::function<void()> onClose;
    std::function<void (const juce::String&)> onProblem;
    std::function<void (bool on)> onMonitor;                 // «Домра в выходе»: да или нет

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    struct Row
    {
        juce::String title;
        std::vector<PixelButton*> items;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override { rebuildSoon(); }
    void rebuild();
    void rebuildSoon();
    void apply (std::function<void (juce::AudioDeviceManager::AudioDeviceSetup&)> change);
    int layoutRows (juce::Rectangle<int> area, bool place);
    void setMonitor (bool on);
    int latencyMs() const;                                   // туда и обратно, если вход открыт

    Theme& theme;
    juce::AudioDeviceManager& manager;
    PixelButton btnDone;
    juce::OwnedArray<PixelButton> owned;
    std::vector<Row> rows;
    juce::Rectangle<int> box;
    bool monitor = false;
};
} // namespace tl
