#pragma once

// Il filo che va al Push 2: porta User, tavolozza, LED e display.
//
// Lavora sulla porta User e ce lo mette da solo col sysex 0A 01, cosi' la porta
// Live resta libera per Ableton; all'uscita lo rimette com'era. Delle dieci
// voci di tavolozza che ci servono si segna prima quelle originali e le
// rimette quando si chiude: il Push non deve restare coi nostri colori addosso.

#include "surface/Surface.h"
#include "push2/Push2Display.h"

#include <juce_audio_devices/juce_audio_devices.h>

#include <array>
#include <functional>
#include <optional>

namespace beyond26
{
class PushLink final : private juce::MidiInputCallback,
                       private juce::Timer
{
public:
    PushLink();
    ~PushLink() override;

    bool isConnected() const { return input != nullptr && output != nullptr; }
    juce::String portDescription() const { return portName; }
    Push2Display::State displayState() const { return display != nullptr ? display->getState()
                                                                         : Push2Display::State::searching; }

    void setImage (const juce::Image&);
    void setPadLight (int row, int column, surface::PadLight);
    void setButtonLight (int pushCC, bool on, bool blink);

    std::function<void (const surface::PushEvent&)> onEvent;

    // La prima voce di tavolozza che ci prendiamo. Le prime 64 sono quelle di
    // fabbrica che Live usa per le clip: si parte da dopo.
    static constexpr int firstPaletteIndex = 100;

private:
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage&) override;
    void timerCallback() override;
    void reconnect();
    void sendPalette();
    void restorePalette();
    void refreshLeds (bool everything);
    static juce::MidiMessage sysexFor (const std::vector<std::uint8_t>&);
    static std::optional<juce::MidiDeviceInfo> choosePort (const juce::Array<juce::MidiDeviceInfo>&);

    std::unique_ptr<juce::MidiInput> input;
    std::unique_ptr<juce::MidiOutput> output;
    juce::MidiDeviceListConnection devicesChanged;
    std::unique_ptr<Push2Display> display;
    juce::String portName;

    std::array<surface::PadLight, 64> wanted {};
    std::array<int, 64> onScreenColour {};
    std::array<bool, 64> onScreenBlink {};
    std::array<int, 128> wantedButton {};      // -1 spento, altrimenti la voce di tavolozza
    std::array<bool, 128> wantedButtonBlink {};
    std::array<int, 128> onScreenButton {};
    bool fullRefresh = true;
};
} // namespace beyond26
