#include "mcu/Mcu.h"

#include <algorithm>

namespace mcu
{
Led ledFromVelocity (int velocity)
{
    if (velocity <= 0)   return Led::off;
    if (velocity == 1)   return Led::blink;
    return Led::on;
}

int velocityForLed (Led l)
{
    switch (l)
    {
        case Led::off:   return 0;
        case Led::blink: return 1;
        case Led::on:    return 127;
    }
    return 0;
}

Bytes sysex (Device device, std::uint8_t command, const Bytes& data)
{
    Bytes out { 0xF0, manufacturer0, manufacturer1, manufacturer2,
                static_cast<std::uint8_t> (device), command };
    out.insert (out.end(), data.begin(), data.end());
    out.push_back (0xF7);
    return out;
}

Bytes buttonMessage (int noteNumber, bool down)
{
    return { 0x90, static_cast<std::uint8_t> (noteNumber & 0x7F),
             static_cast<std::uint8_t> (down ? 127 : 0) };
}

Bytes faderTouch (int strip, bool down)
{
    const int n = strip >= numStrips ? note::faderTouchMaster
                                     : note::faderTouchBase + strip;
    return buttonMessage (n, down);
}

Bytes faderMove (int strip, int value14)
{
    const int v = std::clamp (value14, 0, 16383);
    const int channel = std::clamp (strip, 0, numStrips); // 8 = master
    return { static_cast<std::uint8_t> (0xE0 | channel),
             static_cast<std::uint8_t> (v & 0x7F),
             static_cast<std::uint8_t> ((v >> 7) & 0x7F) };
}

std::uint8_t relativeValue (int ticks)
{
    const int amount = std::clamp (std::abs (ticks), 0, 63);
    return static_cast<std::uint8_t> (ticks < 0 ? (0x40 | amount) : amount);
}

int ticksFromRelative (int ccValue)
{
    const int amount = ccValue % 64;
    return (ccValue & 0x40) != 0 ? -amount : amount;
}

Bytes vpotTurn (int strip, int ticks)
{
    return { 0xB0, static_cast<std::uint8_t> (cc::vpotTurn + std::clamp (strip, 0, numStrips - 1)),
             relativeValue (ticks) };
}

Bytes jogTurn (int ticks)
{
    return { 0xB0, static_cast<std::uint8_t> (cc::jogWheel), relativeValue (ticks) };
}

int lcdStripForPosition (int position)
{
    const int column = position % lcdLowerOffset;
    return std::clamp (column / lcdStripWidth, 0, numStrips - 1);
}

static Incoming parseSysex (const std::uint8_t* d, int size)
{
    Incoming in;

    // Togliamo F0 e F7 se ci sono: JUCE a volte li leva da solo.
    int start = (size > 0 && d[0] == 0xF0) ? 1 : 0;
    int end   = size;
    if (end > start && d[end - 1] == 0xF7)
        --end;

    const int len = end - start;
    if (len < 5)
        return in;

    const std::uint8_t* p = d + start;
    if (p[0] != manufacturer0 || p[1] != manufacturer1 || p[2] != manufacturer2)
        return in;

    const std::uint8_t command = p[4];
    const std::uint8_t* payload = p + 5;
    const int payloadLen = len - 5;

    switch (command)
    {
        case cmd::lcd:
            if (payloadLen >= 1)
            {
                in.kind = Incoming::Kind::lcd;
                in.position = payload[0] & 0x7F;
                in.text.assign (reinterpret_cast<const char*> (payload + 1),
                                static_cast<std::size_t> (payloadLen - 1));
            }
            break;

        case cmd::timeCode:
            in.kind = Incoming::Kind::timeCode;
            in.text.assign (reinterpret_cast<const char*> (payload),
                            static_cast<std::size_t> (std::max (0, payloadLen)));
            break;

        case cmd::assignment:
            in.kind = Incoming::Kind::assignment;
            in.text.assign (reinterpret_cast<const char*> (payload),
                            static_cast<std::size_t> (std::max (0, payloadLen)));
            break;

        case cmd::stripColour:
            in.kind = Incoming::Kind::stripColour;
            for (int i = 0; i < numStrips && i < payloadLen; ++i)
                in.colours[i] = static_cast<std::uint8_t> (payload[i] & 0x07);
            break;

        case cmd::deviceQuery:  in.kind = Incoming::Kind::deviceQuery;  break;
        case cmd::versionQuery: in.kind = Incoming::Kind::versionQuery; break;
        case cmd::reset:        in.kind = Incoming::Kind::reset;        break;
        default:                in.kind = Incoming::Kind::other;        break;
    }

    return in;
}

Incoming parse (const std::uint8_t* d, int size)
{
    Incoming in;
    if (d == nullptr || size <= 0)
        return in;

    if (d[0] == 0xF0 || (size > 3 && d[0] == manufacturer0 && d[1] == manufacturer1
                                  && d[2] == manufacturer2))
        return parseSysex (d, size);

    const std::uint8_t status = static_cast<std::uint8_t> (d[0] & 0xF0);
    const int channel = d[0] & 0x0F;

    if ((status == 0x90 || status == 0x80) && size >= 3)
    {
        in.kind = Incoming::Kind::led;
        in.position = d[1] & 0x7F;
        in.led = (status == 0x80) ? Led::off : ledFromVelocity (d[2]);
        return in;
    }

    if (status == 0xE0 && size >= 3)
    {
        in.kind = Incoming::Kind::fader;
        in.position = channel;                       // 8 = master
        in.value = (d[1] & 0x7F) | ((d[2] & 0x7F) << 7);
        return in;
    }

    if (status == 0xB0 && size >= 3)
    {
        const int controller = d[1] & 0x7F;
        const int value = d[2] & 0x7F;

        if (controller >= cc::vpotRing && controller < cc::vpotRing + numStrips)
        {
            in.kind = Incoming::Kind::vpotRing;
            in.position = controller - cc::vpotRing;
            in.ringCentreLed = (value & 0x40) != 0;
            in.ring = static_cast<RingMode> ((value >> 4) & 0x03);
            in.ringValue = value & 0x0F;
            return in;
        }

        if (controller >= cc::timeCodeBase && controller < cc::timeCodeBase + 10)
        {
            in.kind = Incoming::Kind::timeCode;
            in.position = controller - cc::timeCodeBase;   // 0 = cifra piu' a destra
            in.value = value;
            return in;
        }

        in.kind = Incoming::Kind::other;
        in.position = controller;
        in.value = value;
        return in;
    }

    if (status == 0xD0 && size >= 2)
    {
        const int value = d[1] & 0x7F;
        in.kind = Incoming::Kind::meter;
        in.position = (value >> 4) & 0x07;
        const int level = value & 0x0F;
        if (level == 0x0E)      { in.overload = true;  in.value = 0; }
        else if (level == 0x0F) { in.overload = false; in.value = 0; }
        else                    { in.value = level; }
        return in;
    }

    in.kind = Incoming::Kind::other;
    return in;
}
} // namespace mcu
