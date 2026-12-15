#pragma once

#include "surface/PushLink.h"
#include "surface/Surface.h"
#include "ui/MBStudioLookAndFeel.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace beyond26
{
// La finestra sul Mac: serve a vedere se il filo e' attaccato da tutte e due le
// parti e a scegliere il profilo. Il lavoro vero si fa sul Push.
class MainComponent final : public juce::Component,
                            private juce::MidiInputCallback,
                            private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage&) override;
    void timerCallback() override;

    void openDawPorts();
    void refreshPortLists();
    void sendToDaw (const mcu::Bytes&);
    void handlePush (const surface::PushEvent&);
    juce::String dawDescription() const;

    surface::Surface surface;
    PushLink push;

    std::unique_ptr<juce::MidiOutput> toDaw;
    std::unique_ptr<juce::MidiInput> fromDaw;
    bool virtualPorts = false;

    juce::ComboBox inputChoice, outputChoice;
    juce::Label inputLabel { {}, "DA " }, outputLabel { {}, "A " };
    juce::TextButton profileButton { "PROFILO" }, flipButton { "FLIP" };
    juce::Label statusLine;
    MBStudioBrand brand;
    juce::Image screen;
    juce::Typeface::Ptr font;
    juce::String notice;
    int noticeTicks = 0;
};
} // namespace beyond26
