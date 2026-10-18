#include "Devices.h"

#if JUCE_MAC
 #include <CoreAudio/CoreAudio.h>
 #include <vector>
#endif

namespace tl::devices
{
bool isBluetooth (const juce::String& name)
{
    if (name.isEmpty())
        return false;
    if (name.containsIgnoreCase ("AirPods") || name.containsIgnoreCase ("Bluetooth") || name.containsIgnoreCase ("Beats"))
        return true;
   #if JUCE_MAC
    AudioObjectPropertyAddress all { kAudioHardwarePropertyDevices, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    UInt32 size = 0;
    if (AudioObjectGetPropertyDataSize (kAudioObjectSystemObject, &all, 0, nullptr, &size) != noErr || size == 0)
        return false;
    std::vector<AudioDeviceID> ids (size / sizeof (AudioDeviceID));
    if (AudioObjectGetPropertyData (kAudioObjectSystemObject, &all, 0, nullptr, &size, ids.data()) != noErr)
        return false;
    for (const auto id : ids)
    {
        CFStringRef cf = nullptr;
        UInt32 sz = sizeof (cf);
        AudioObjectPropertyAddress nameAddr { kAudioObjectPropertyName, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
        if (AudioObjectGetPropertyData (id, &nameAddr, 0, nullptr, &sz, &cf) != noErr || cf == nullptr)
            continue;
        const auto n = juce::String::fromCFString (cf);
        CFRelease (cf);
        if (n != name)
            continue;
        UInt32 transport = 0;
        sz = sizeof (transport);
        AudioObjectPropertyAddress typeAddr { kAudioDevicePropertyTransportType, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
        if (AudioObjectGetPropertyData (id, &typeAddr, 0, nullptr, &sz, &transport) == noErr
            && (transport == kAudioDeviceTransportTypeBluetooth || transport == kAudioDeviceTransportTypeBluetoothLE))
            return true;
    }
   #endif
    return false;
}

juce::StringArray safeInputs (juce::AudioIODeviceType& type)
{
    juce::StringArray out;
    for (const auto& n : type.getDeviceNames (true))
        if (! isBluetooth (n))
            out.add (n);
    return out;
}

juce::AudioDeviceManager::AudioDeviceSetup startupSetup (juce::AudioDeviceManager& manager, const juce::XmlElement* saved,
                                                         bool trustSaved)
{
    juce::AudioDeviceManager::AudioDeviceSetup setup;
    const auto& types = manager.getAvailableDeviceTypes();
    if (types.isEmpty())
        return setup;
    auto* type = types.getFirst();
    if (auto* current = manager.getCurrentDeviceTypeObject())
        type = current;
    type->scanForDevices();
    const auto outs = type->getDeviceNames (false);
    const auto ins = safeInputs (*type);
    const auto allIns = type->getDeviceNames (true);
    const auto defaultOut = outs[type->getDefaultDeviceIndex (false)];
    const auto defaultIn = allIns[type->getDefaultDeviceIndex (true)];

    juce::String savedOut, savedIn;
    bool savedNoInput = false;
    if (saved != nullptr && trustSaved && saved->hasTagName ("DEVICESETUP"))
    {
        savedNoInput = saved->hasAttribute ("audioInputDeviceName") && saved->getStringAttribute ("audioInputDeviceName").isEmpty();
        savedOut = saved->getStringAttribute ("audioOutputDeviceName");
        savedIn = saved->getStringAttribute ("audioInputDeviceName");
        setup.sampleRate = saved->getDoubleAttribute ("audioDeviceRate");
        setup.bufferSize = saved->getIntAttribute ("audioDeviceBufferSize");
        const auto chans = saved->getStringAttribute ("audioDeviceInChans");
        if (chans.isNotEmpty() && savedIn.isNotEmpty() && ins.contains (savedIn))
        {
            setup.inputChannels.parseString (chans, 2);
            setup.useDefaultInputChannels = setup.inputChannels.isZero();
        }
    }

    setup.outputDeviceName = outs.contains (savedOut) ? savedOut : defaultOut;
    if (savedNoInput) setup.inputDeviceName = {};   // вход выключили сами — не включаем
    else if (ins.contains (savedIn)) setup.inputDeviceName = savedIn;
    else if (ins.contains (defaultIn)) setup.inputDeviceName = defaultIn;
    else setup.inputDeviceName = ins.isEmpty() ? juce::String() : ins[0];
    if (setup.inputDeviceName != savedIn)
    {
        setup.useDefaultInputChannels = true;
        setup.inputChannels.clear();
    }
    setup.useDefaultOutputChannels = true;
    if (setup.bufferSize <= 0)
        setup.bufferSize = 128;   // ~3 мс в каждую сторону: петли и монитор не опаздывают на слух
    return setup;
}
} // namespace tl::devices
