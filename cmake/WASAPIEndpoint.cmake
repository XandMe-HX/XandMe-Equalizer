# Minimal adapter for the pinned JUCE source. Expose its existing endpoint
# mapping instead of guessing Windows IDs from possibly duplicated names.
# This patch is applied only to the fetched build copy, not to Windows drivers.
set(device_source "${juce_SOURCE_DIR}/modules/juce_audio_devices/native/juce_WASAPI_windows.cpp")
file(READ "${device_source}" device_code)
set(anchor "} // namespace WasapiClasses")
set(adapter [=[
} // namespace WasapiClasses

// XandMe extension: read-only snapshot of JUCE's own WASAPI endpoint mapping.
String xandmeWasapiEndpoint(AudioIODeviceType* type, const String& value, bool input, bool lookupName)
{
    auto* wasapi = dynamic_cast<WasapiClasses::WASAPIAudioIODeviceType*> (type);
    if (wasapi == nullptr || value.isEmpty()) return {};
    const auto& devices = wasapi->devices;
    const auto& names = input ? devices.inputDeviceNames : devices.outputDeviceNames;
    const auto& ids = input ? devices.inputDeviceIds : devices.outputDeviceIds;
    return lookupName ? names[ids.indexOf(value)] : ids[names.indexOf(value)];
}
]=])
string(FIND "${device_code}" "String xandmeWasapiEndpoint(" already)
if(already EQUAL -1)
    string(FIND "${device_code}" "${anchor}" anchor_position)
    string(FIND "${device_code}" "    Devices devices;" public_mapping)
    if(anchor_position EQUAL -1 OR public_mapping EQUAL -1)
        message(FATAL_ERROR "Pinned JUCE WASAPI endpoint adapter no longer matches")
    endif()
    string(REPLACE "${anchor}" "${adapter}" device_code "${device_code}")
    file(WRITE "${device_source}" "${device_code}")
endif()
