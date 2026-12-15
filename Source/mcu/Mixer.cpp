#include "mcu/Mixer.h"

#include <algorithm>

namespace mcu
{
char timeCodeChar (int ccValue, bool& dot)
{
    dot = (ccValue & 0x40) != 0;
    int c = ccValue & 0x3F;
    if (c < 0x20)
        c |= 0x40;                  // 0x00..0x1F sono le lettere da @ a _
    return static_cast<char> (c);
}

void Mixer::writeLcd (int position, const std::string& text)
{
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const int at = position + static_cast<int> (i);
        if (at < 0 || at > lcdMaxPosition)
            continue;

        const bool lower = at >= lcdLowerOffset;
        const int column = at - (lower ? lcdLowerOffset : 0);
        const int index = column / lcdStripWidth;
        const int inStrip = column % lcdStripWidth;
        if (index < 0 || index >= numStrips)
            continue;

        std::string& target = lower ? items[static_cast<std::size_t> (index)].value
                                    : items[static_cast<std::size_t> (index)].name;
        if (target.size() < static_cast<std::size_t> (lcdStripWidth))
            target.resize (static_cast<std::size_t> (lcdStripWidth), ' ');
        target[static_cast<std::size_t> (inStrip)] = text[i];
    }
}

bool Mixer::handle (const std::uint8_t* data, int size)
{
    const Incoming in = parse (data, size);
    if (in.kind == Incoming::Kind::nothing)
        return false;

    const std::lock_guard<std::mutex> guard (lock);
    heard = true;

    switch (in.kind)
    {
        case Incoming::Kind::lcd:
            writeLcd (in.position, in.text);
            return true;

        case Incoming::Kind::timeCode:
            if (! in.text.empty())
            {
                // Il sysex scrive da destra a sinistra, come dice il manuale.
                for (std::size_t i = 0; i < in.text.size() && i < digits.size(); ++i)
                {
                    bool dot = false;
                    digits[i] = timeCodeChar (static_cast<std::uint8_t> (in.text[i]), dot);
                    dots[i] = dot;
                }
            }
            else if (in.position >= 0 && in.position < static_cast<int> (digits.size()))
            {
                bool dot = false;
                digits[static_cast<std::size_t> (in.position)] = timeCodeChar (in.value, dot);
                dots[static_cast<std::size_t> (in.position)] = dot;
            }
            return true;

        case Incoming::Kind::assignment:
            assign = in.text;
            return true;

        case Incoming::Kind::stripColour:
            for (int i = 0; i < numStrips; ++i)
                items[static_cast<std::size_t> (i)].colour = in.colours[i];
            return true;

        case Incoming::Kind::fader:
            if (in.position >= numStrips)
                master = in.value;
            else
                items[static_cast<std::size_t> (in.position)].fader = in.value;
            return true;

        case Incoming::Kind::vpotRing:
        {
            Strip& s = items[static_cast<std::size_t> (in.position)];
            s.ringMode = in.ring;
            s.ringValue = in.ringValue;
            s.ringCentre = in.ringCentreLed;
            return true;
        }

        case Incoming::Kind::meter:
        {
            Strip& s = items[static_cast<std::size_t> (in.position)];
            if (in.overload)
                s.overload = true;
            else if (in.value == 0 && ! in.overload)
                s.overload = false;
            s.meter = in.value;
            return true;
        }

        case Incoming::Kind::led:
        {
            const int n = in.position;
            if (n >= 0 && n < static_cast<int> (leds.size()))
                leds[static_cast<std::size_t> (n)] = in.led;

            const auto within = [n] (int base) { return n >= base && n < base + numStrips; };
            if (within (note::recBase))         items[static_cast<std::size_t> (n - note::recBase)].rec = in.led;
            else if (within (note::soloBase))   items[static_cast<std::size_t> (n - note::soloBase)].solo = in.led;
            else if (within (note::muteBase))   items[static_cast<std::size_t> (n - note::muteBase)].mute = in.led;
            else if (within (note::selectBase)) items[static_cast<std::size_t> (n - note::selectBase)].select = in.led;
            return true;
        }

        case Incoming::Kind::reset:
        {
            items = {};
            for (auto& s : items)
                s.colour = 7;
            digits.fill (' ');
            dots.fill (false);
            leds.fill (Led::off);
            return true;
        }

        default:
            return false;
    }
}

Strip Mixer::strip (int index) const
{
    const std::lock_guard<std::mutex> guard (lock);
    if (index < 0 || index >= numStrips)
        return {};
    return items[static_cast<std::size_t> (index)];
}

std::array<Strip, numStrips> Mixer::strips() const
{
    const std::lock_guard<std::mutex> guard (lock);
    return items;
}

std::string Mixer::timeCode() const
{
    const std::lock_guard<std::mutex> guard (lock);
    // Il CC 64 e' la cifra piu' a destra, quindi si legge all'incontrario.
    std::string out;
    for (int i = static_cast<int> (digits.size()) - 1; i >= 0; --i)
    {
        out += digits[static_cast<std::size_t> (i)];
        if (dots[static_cast<std::size_t> (i)])
            out += '.';
    }
    return out;
}

std::string Mixer::assignment() const
{
    const std::lock_guard<std::mutex> guard (lock);
    return assign;
}

Led Mixer::transport (int noteNumber) const
{
    const std::lock_guard<std::mutex> guard (lock);
    if (noteNumber < 0 || noteNumber >= static_cast<int> (leds.size()))
        return Led::off;
    return leds[static_cast<std::size_t> (noteNumber)];
}

int Mixer::masterFader() const
{
    const std::lock_guard<std::mutex> guard (lock);
    return master;
}

bool Mixer::anySignOfLife() const
{
    const std::lock_guard<std::mutex> guard (lock);
    return heard;
}

void Mixer::clear()
{
    const std::lock_guard<std::mutex> guard (lock);
    items = {};
    for (auto& s : items)
        s.colour = 7;
    digits.fill (' ');
    dots.fill (false);
    assign.clear();
    leds.fill (Led::off);
    master = 0;
    heard = false;
}
} // namespace mcu
