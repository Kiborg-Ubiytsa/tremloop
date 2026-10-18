#include "AudioView.h"

#include "audio/Devices.h"

#include <cmath>

namespace tl
{
namespace
{
    constexpr int kLine = 40;
    int buttonWidth (const juce::String& label) { return juce::jlimit (56, 360, label.length() * 16 + 24); }

    juce::String rateLabel (double r)
    {
        const double k = r / 1000.0;
        return std::abs (k - std::round (k)) < 0.01 ? juce::String ((int) std::round (k)) : juce::String (k, 1).replace (".", ",");
    }
}

AudioView::AudioView (Theme& t, juce::AudioDeviceManager& m, bool monitorOn)
    : theme (t), manager (m), btnDone (t, txt ("Готово"), "Esc", PixelButton::Style::primary), monitor (monitorOn)
{
    setOpaque (false);
    addAndMakeVisible (btnDone);
    btnDone.onClick = [this] { if (onClose) onClose(); };
    manager.addChangeListener (this);
    rebuild();
}

AudioView::~AudioView() { manager.removeChangeListener (this); }

void AudioView::rebuildSoon()
{
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<AudioView> (this)]
    {
        if (safe != nullptr) safe->rebuild();
    });
}

void AudioView::apply (std::function<void (juce::AudioDeviceManager::AudioDeviceSetup&)> change)
{
    auto setup = manager.getAudioDeviceSetup();
    change (setup);
    const auto error = manager.setAudioDeviceSetup (setup, true);
    if (error.isNotEmpty() && onProblem)
        onProblem (error);
    rebuildSoon();   // нажатая кнопка ещё работает — пересобираем после неё
}

void AudioView::setMonitor (bool on)
{
    monitor = on;
    if (onMonitor) onMonitor (on);
    rebuildSoon();
}

int AudioView::latencyMs() const
{
    auto* d = manager.getCurrentAudioDevice();
    if (d == nullptr || d->getCurrentSampleRate() <= 0.0 || d->getActiveInputChannels().isZero())
        return 0;
    const int samples = d->getInputLatencyInSamples() + d->getOutputLatencyInSamples();
    return (int) std::lround (samples * 1000.0 / d->getCurrentSampleRate());
}

void AudioView::rebuild()
{
    for (auto* b : owned) removeChildComponent (b);
    owned.clear();
    rows.clear();

    auto* type = manager.getCurrentDeviceTypeObject();
    auto* device = manager.getCurrentAudioDevice();
    const auto setup = manager.getAudioDeviceSetup();
    auto add = [this] (Row& row, const juce::String& label, const juce::String& tip, bool on, std::function<void()> click)
    {
        auto* b = new PixelButton (theme, label, tip, PixelButton::Style::toggle);
        owned.add (b);
        b->setToggleState (on, juce::dontSendNotification);
        b->onClick = std::move (click);
        addAndMakeVisible (b);
        row.items.push_back (b);
    };

    if (type != nullptr)
    {
        Row out { txt ("Выход"), {} };
        for (const auto& name : type->getDeviceNames (false))
            add (out, name, devices::isBluetooth (name) ? txt ("Bluetooth: звук опаздывает на 0,1–0,2 с") : juce::String(),
                 name == setup.outputDeviceName,
                 [this, name]
                 {
                     apply ([name] (auto& s)
                     {
                         s.outputDeviceName = name;
                         s.useDefaultOutputChannels = false;   // стерео явно: при запуске без звука каналов по умолчанию нет
                         s.outputChannels.clear();
                         s.outputChannels.setRange (0, 2, true);
                     });
                 });
        rows.push_back (out);

        Row in { txt ("Вход"), {} };
        add (in, txt ("Нет"), {}, setup.inputDeviceName.isEmpty(), [this]
        {
            apply ([] (auto& s) { s.inputDeviceName = {}; s.useDefaultInputChannels = false; s.inputChannels.clear(); });
        });
        for (const auto& name : devices::safeInputs (*type))
            add (in, name, {}, name == setup.inputDeviceName, [this, name]
            {
                apply ([name] (auto& s)
                {
                    s.inputDeviceName = name;
                    s.useDefaultInputChannels = false;
                    s.inputChannels.clear();
                    s.inputChannels.setBit (0);
                });
            });
        rows.push_back (in);
    }

    if (device != nullptr)
    {
        const auto inputs = device->getInputChannelNames();
        if (setup.inputDeviceName.isNotEmpty() && inputs.size() > 1)
        {
            Row ch { txt ("Канал входа"), {} };
            const auto active = device->getActiveInputChannels();
            for (int i = 0; i < juce::jmin (16, inputs.size()); ++i)
                add (ch, juce::String (i + 1), inputs[i], active[i], [this, i]
                {
                    apply ([i] (auto& s) { s.useDefaultInputChannels = false; s.inputChannels.clear(); s.inputChannels.setBit (i); });
                });
            rows.push_back (ch);
        }

        if (setup.inputDeviceName.isNotEmpty())
        {
            // слышать домру через программу: нужно, только если её не слышно напрямую — из интерфейса или вживую
            const bool late = devices::isBluetooth (setup.outputDeviceName);
            const int ms = latencyMs();
            Row mon { txt ("Домра в выходе"), {} };
            add (mon, txt ("Нет"), txt ("Слышно напрямую"), ! monitor || late, [this] { setMonitor (false); });
            add (mon, txt ("Да"), late ? txt ("Bluetooth опаздывает") : ms > 0 ? txt ("С задержкой ") + juce::String (ms) + txt (" мс") : juce::String(),
                 monitor && ! late, [this, late] { if (! late) setMonitor (true); });
            mon.items.back()->setDimmed (late);
            rows.push_back (mon);
        }

        Row rate { txt ("Частота, кГц"), {} };
        for (const double r : device->getAvailableSampleRates())
            if (r >= 44000.0 && r <= 96500.0)
                add (rate, rateLabel (r), {}, std::abs (r - device->getCurrentSampleRate()) < 1.0,
                     [this, r] { apply ([r] (auto& s) { s.sampleRate = r; }); });
        if (! rate.items.empty()) rows.push_back (rate);

        const int ms = latencyMs();
        Row buf { txt ("Буфер, сэмплов") + (ms > 0 ? txt (" · задержка ") + juce::String (ms) + txt (" мс") : juce::String()), {} };
        for (const int b : device->getAvailableBufferSizes())
            if (b >= 32 && b <= 1024)
                add (buf, juce::String (b), {}, b == device->getCurrentBufferSizeSamples(),
                     [this, b] { apply ([b] (auto& s) { s.bufferSize = b; }); });
        if (! buf.items.empty()) rows.push_back (buf);
    }
    resized();
    repaint();
}

int AudioView::layoutRows (juce::Rectangle<int> area, bool place)
{
    int y = area.getY();
    for (auto& row : rows)
    {
        y += 20 + 8;   // заголовок строки
        int x = area.getX();
        for (auto* b : row.items)
        {
            const int w = juce::jmin (area.getWidth(), buttonWidth (b->getButtonText()));
            if (x > area.getX() && x + w > area.getRight())
            {
                x = area.getX();
                y += kLine + 8;
            }
            if (place) b->setBounds (x, y, w, kLine);
            x += w + 8;
        }
        y += kLine + 24;
    }
    return y - area.getY();
}

void AudioView::resized()
{
    const int W = juce::jmin (920, getWidth() - 64);
    const int inner = W - 48;
    const int h = 64 + 16 + layoutRows ({ 0, 0, inner, 10000 }, false) + 8;
    box = juce::Rectangle<int> (W, juce::jmin (getHeight() - 48, h)).withCentre (getLocalBounds().getCentre());
    box.setPosition (box.getX() / 4 * 4, box.getY() / 4 * 4);
    auto in = box.reduced (24);
    btnDone.setBounds (in.getRight() - 160, in.getY() + 8, 160, 44);
    in.removeFromTop (64 + 16);
    layoutRows (in, true);
}

void AudioView::mouseUp (const juce::MouseEvent& e)
{
    if (! box.contains (e.getPosition()) && onClose)
        onClose();   // клик мимо окна — закрыть
}

void AudioView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    px::dither (g, getLocalBounds(), p.bg);
    px::notched (g, box, 8, p.frame);
    px::notched (g, box.reduced (4), 8, p.panel);
    auto in = box.reduced (24);
    px::label (g, txt ("Звук"), in.removeFromTop (64).withTrimmedRight (176), 32.0f, p.ink);
    in.removeFromTop (16);
    int y = in.getY();
    for (const auto& row : rows)
    {
        px::text (g, upper (row.title), { in.getX(), y, in.getWidth(), 20 }, 13.0f, p.inkDim, juce::Justification::centredLeft, true);
        int bottom = y + 28 + kLine;
        for (auto* b : row.items) bottom = juce::jmax (bottom, b->getBottom());
        y = bottom + 24;
    }
}
} // namespace tl
