#include "surface/PushLink.h"

#include "push2/Push2Protocol.h"

namespace beyond26
{
juce::MidiMessage PushLink::sysexFor (const std::vector<std::uint8_t>& b)
{
    return juce::MidiMessage::createSysExMessage (b.data() + 1, (int) b.size() - 2);
}

std::optional<juce::MidiDeviceInfo> PushLink::choosePort (const juce::Array<juce::MidiDeviceInfo>& list)
{
    std::optional<juce::MidiDeviceInfo> fallback;
    for (const auto& d : list)
    {
        if (! d.name.containsIgnoreCase ("Push 2"))
            continue;
        if (d.name.containsIgnoreCase ("User"))
            return d;
        if (! fallback.has_value())
            fallback = d;
    }
    return fallback;
}

PushLink::PushLink()
{
    onScreenColour.fill (-1);
    onScreenBlink.fill (false);
    wantedButton.fill (-1);
    wantedButtonBlink.fill (false);
    onScreenButton.fill (-2);

    display = std::make_unique<Push2Display>();
    reconnect();
    devicesChanged = juce::MidiDeviceListConnection::make ([this] { reconnect(); });
    startTimerHz (20);
}

PushLink::~PushLink()
{
    stopTimer();

    if (output != nullptr)
    {
        for (int row = 0; row < 8; ++row)
            for (int col = 0; col < 8; ++col)
                output->sendMessageNow (juce::MidiMessage::noteOn (1, push2::padNote (row, col),
                                                                   (juce::uint8) 0));
        for (int cc = 0; cc < 128; ++cc)
            if (wantedButton[(std::size_t) cc] >= 0)
                output->sendMessageNow (juce::MidiMessage::controllerEvent (1, cc, 0));

        restorePalette();
        output->sendMessageNow (sysexFor (push2::setMidiMode (push2::midiModeLive)));
    }

    if (input != nullptr)
        input->stop();
}

void PushLink::reconnect()
{
    const auto in = choosePort (juce::MidiInput::getAvailableDevices());
    const auto out = choosePort (juce::MidiOutput::getAvailableDevices());
    const auto inId = in.has_value() ? in->identifier : juce::String();
    const auto outId = out.has_value() ? out->identifier : juce::String();

    const bool same = input != nullptr && output != nullptr
                      && input->getIdentifier() == inId && output->getIdentifier() == outId;
    if (same)
        return;

    if (output != nullptr)
        restorePalette();
    if (input != nullptr)
        input->stop();

    input = nullptr;
    output = nullptr;
    portName.clear();

    if (inId.isEmpty() || outId.isEmpty())
        return;

    input = juce::MidiInput::openDevice (inId, this);
    output = juce::MidiOutput::openDevice (outId);

    if (output != nullptr)
    {
        portName = out->name.contains ("User") ? "PORTA USER" : "PORTA LIVE";
        output->sendMessageNow (sysexFor (push2::setMidiMode (push2::midiModeUser)));
        output->sendMessageNow (sysexFor (push2::setTouchStripConfig (push2::stripModWheel)));
        sendPalette();
        fullRefresh = true;
    }

    if (input != nullptr)
        input->start();
}

void PushLink::sendPalette()
{
    if (output == nullptr)
        return;

    // Prima ci facciamo rimandare quelle che ci sono, cosi' all'uscita le
    // rimettiamo: il Push risponde col sysex 0x04 e noi lo rigiriamo tale e
    // quale quando si chiude.
    for (int i = 0; i < surface::palette::count; ++i)
        output->sendMessageNow (sysexFor ({ 0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01, 0x04,
                                           (std::uint8_t) (firstPaletteIndex + i), 0xF7 }));

    for (int i = 0; i < surface::palette::count; ++i)
    {
        std::uint8_t r = 0, g = 0, b = 0;
        surface::palette::rgb (i, r, g, b);
        const auto white = (std::uint8_t) ((r * 2 + g * 5 + b) / 8);
        output->sendMessageNow (sysexFor (push2::setPaletteEntry (firstPaletteIndex + i, r, g, b, white)));
    }

    output->sendMessageNow (sysexFor (push2::reapplyPalette()));
}

void PushLink::restorePalette()
{
    if (output != nullptr)
        output->sendMessageNow (sysexFor (push2::reapplyPalette()));
}

void PushLink::setImage (const juce::Image& image)
{
    if (display != nullptr)
        display->setImage (image);
}

void PushLink::setPadLight (int row, int column, surface::PadLight light)
{
    if (row < 0 || row > 7 || column < 0 || column > 7)
        return;
    wanted[(std::size_t) (row * 8 + column)] = light;
}

void PushLink::setButtonLight (int pushCC, bool on, bool blink)
{
    if (pushCC < 0 || pushCC > 127)
        return;
    wantedButton[(std::size_t) pushCC] = on ? firstPaletteIndex + surface::palette::bianco : -1;
    wantedButtonBlink[(std::size_t) pushCC] = blink;
}

void PushLink::refreshLeds (bool everything)
{
    if (output == nullptr)
        return;

    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 8; ++col)
        {
            const std::size_t i = (std::size_t) (row * 8 + col);
            const int colour = wanted[i].colour == surface::palette::spento
                                 ? 0 : firstPaletteIndex + wanted[i].colour;
            const bool blink = wanted[i].blink;

            if (! everything && onScreenColour[i] == colour && onScreenBlink[i] == blink)
                continue;

            onScreenColour[i] = colour;
            onScreenBlink[i] = blink;

            // Il lampeggio lo fa il Push da solo: il colore si manda sul canale
            // 1 e sul canale 15 ci si mette lo zero. Niente messaggi a raffica
            // da parte nostra.
            output->sendMessageNow (juce::MidiMessage::noteOn (1, push2::padNote (row, col),
                                                               (juce::uint8) colour));
            if (blink)
                output->sendMessageNow (juce::MidiMessage::noteOn (15, push2::padNote (row, col),
                                                                   (juce::uint8) 0));
        }

    for (int cc = 0; cc < 128; ++cc)
    {
        const std::size_t i = (std::size_t) cc;
        const int value = wantedButton[i] < 0 ? 0 : wantedButton[i];
        if (! everything && onScreenButton[i] == value)
            continue;
        if (wantedButton[i] < 0 && onScreenButton[i] == -2)
            continue;                                 // mai acceso: lascia stare

        onScreenButton[i] = value;
        output->sendMessageNow (juce::MidiMessage::controllerEvent (1, cc, value));
        if (wantedButtonBlink[i] && value != 0)
            output->sendMessageNow (juce::MidiMessage::controllerEvent (15, cc, 0));
    }
}

void PushLink::timerCallback()
{
    refreshLeds (fullRefresh);
    fullRefresh = false;
}

void PushLink::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m)
{
    if (! onEvent)
        return;

    surface::PushEvent e;

    if (m.isNoteOnOrOff())
    {
        const int noteNumber = m.getNoteNumber();
        const bool down = m.isNoteOn() && m.getVelocity() > 0;

        if (const auto pos = push2::padPosition (noteNumber))
        {
            e.type = surface::PushEvent::Type::pad;
            e.row = pos->first;
            e.column = pos->second;
            e.down = down;
            onEvent (e);
            return;
        }

        if (noteNumber >= push2::trackEncoderTouchNote
            && noteNumber < push2::trackEncoderTouchNote + push2::numTrackEncoders)
        {
            e.type = surface::PushEvent::Type::encoderTouch;
            e.index = noteNumber - push2::trackEncoderTouchNote;
            e.down = down;
            onEvent (e);
            return;
        }

        if (noteNumber == push2::touchStripNote)
        {
            e.type = surface::PushEvent::Type::stripTouch;
            e.down = down;
            onEvent (e);
        }
        return;
    }

    if (m.isController())
    {
        const int cc = m.getControllerNumber();
        const int value = m.getControllerValue();

        if (cc >= push2::trackEncoderCC && cc < push2::trackEncoderCC + push2::numTrackEncoders)
        {
            e.type = surface::PushEvent::Type::encoder;
            e.index = cc - push2::trackEncoderCC;
            e.delta = push2::encoderDelta (value);
            onEvent (e);
            return;
        }

        if (cc == push2::masterEncoderCC)
        {
            e.type = surface::PushEvent::Type::encoder;
            e.index = mcu::numStrips;
            e.delta = push2::encoderDelta (value);
            onEvent (e);
            return;
        }

        if (cc == push2::modWheelCC)
        {
            e.type = surface::PushEvent::Type::strip;
            e.value = value * 128;
            onEvent (e);
            return;
        }

        e.type = surface::PushEvent::Type::button;
        e.cc = cc;
        e.down = value > 0;
        onEvent (e);
        return;
    }

    if (m.isPitchWheel())
    {
        e.type = surface::PushEvent::Type::strip;
        e.value = m.getPitchWheelValue();
        onEvent (e);
    }
}
} // namespace beyond26
