#include "surface/Surface.h"

#include "push2/Push2Protocol.h"

#include <algorithm>

namespace surface
{
namespace
{
// Tasti del Push che il manuale di Ableton non numera nell'intestazione che
// usiamo: i numeri vengono dalla tabella gia' collaudata in Old Machine
// Rebirth, dove sono stati provati uno per uno sul Push vero.
constexpr int recordCC = 86, automateCC = 89, newCC = 87, duplicateCC = 88,
              fixedLengthCC = 90, convertCC = 35, eraseCC = 118, undoCC = 119,
              timingCC = 116, doubleCC = 117, pageLeftCC = 62, pageRightCC = 63,
              selectCC = 48, setupCC = 30, layoutCC = 31, noteCC = 50,
              sessionCC = 51, addEffectCC = 52, addTrackCC = 53,
              noteRepeatCC = 56, userCC = 59, deviceCC = 110, browseCC = 111,
              mixCC = 112, clipCC = 113;

struct ButtonLink { int pushCC; int mcuNote; };

// La corrispondenza fra i tasti del Push e quelli della Mackie Control.
// I quattro modificatori stanno vicini, come sulla macchina vera.
const ButtonLink logicButtons[] =
{
    { push2::playCC,    mcu::note::play },
    { recordCC,         mcu::note::record },
    { push2::stopCC,    mcu::note::stop },
    { pageLeftCC,       mcu::note::rewind },
    { pageRightCC,      mcu::note::forward },

    { push2::leftCC,    mcu::note::bankLeft },
    { push2::rightCC,   mcu::note::bankRight },
    { push2::upCC,      mcu::note::channelLeft },
    { push2::downCC,    mcu::note::channelRight },

    { push2::shiftCC,   mcu::note::shift },
    { selectCC,         mcu::note::option },
    { push2::muteCC,    mcu::note::control },
    { push2::soloCC,    mcu::note::alt },

    { push2::metronomeCC, mcu::note::click },
    { noteRepeatCC,     mcu::note::cycle },
    { undoCC,           mcu::note::undo },
    { eraseCC,          mcu::note::cancel },
    { convertCC,        mcu::note::save },
    { automateCC,       mcu::note::readOff },
    { newCC,            mcu::note::replace },
    { duplicateCC,      mcu::note::drop },
    { fixedLengthCC,    mcu::note::nudge },
    { addTrackCC,       mcu::note::marker },
    { addEffectCC,      mcu::note::group },
    { timingCC,         mcu::note::enter },
    { doubleCC,         mcu::note::soloAll },
    { push2::octaveDownCC, mcu::note::zoom },
    { push2::octaveUpCC,   mcu::note::scrub },
    { deviceCC,         mcu::note::nameValue },
    { browseCC,         mcu::note::globalView },
    { clipCC,           mcu::note::smpteBeats },
    { userCC,           mcu::note::userA },
    { sessionCC,        mcu::note::userB },
};

// Le quattro file di pad in alto. La Mackie Control non ha 64 funzioni, quindi
// qui ci sta quello che avanza e il resto resta spento: i pad vuoti sono il
// posto dove andranno le scorciatoie di Final Cut e di Resolve, che di tasti
// ne vogliono tanti. Riga 0 e' in alto, -1 vuol dire pad spento.
const int padRows[4][8] =
{
    // vista globale: MIDI, ingressi, audio, strumenti, aux, bus, uscite, utente
    { 62, 63, 64, 65, 66, 67, 68, 69 },
    // automazione
    { mcu::note::write, mcu::note::trim, mcu::note::touch, mcu::note::latch,
      -1, -1, -1, -1 },
    { -1, -1, -1, -1, -1, -1, -1, -1 },
    { -1, -1, -1, -1, -1, -1, -1, -1 },
};
}  // namespace

namespace
{

int trimmed (const std::string& s)
{
    int last = -1;
    for (int i = 0; i < static_cast<int> (s.size()); ++i)
        if (s[static_cast<std::size_t> (i)] != ' ')
            last = i;
    return last + 1;
}
} // namespace

std::string profileName (Profile p)
{
    switch (p)
    {
        case Profile::logic:    return "LOGIC";
        case Profile::finalCut: return "FINAL CUT";
        case Profile::resolve:  return "RESOLVE";
    }
    return "LOGIC";
}

Profile nextProfile (Profile p)
{
    switch (p)
    {
        case Profile::logic:    return Profile::finalCut;
        case Profile::finalCut: return Profile::resolve;
        case Profile::resolve:  return Profile::logic;
    }
    return Profile::logic;
}

Surface::Surface (Profile p) : current (p) {}

void Surface::setProfile (Profile p)
{
    current = p;
    state.clear();
}

void Surface::setFlip (bool f) { flipped = f; }

int Surface::noteForButton (int pushCC) const
{
    // Gli otto tasti subito sotto i rotativi: premere il V-Pot.
    if (pushCC >= push2::upperDisplayButtonCC && pushCC < push2::upperDisplayButtonCC + 8)
        return mcu::note::vpotBase + (pushCC - push2::upperDisplayButtonCC);

    // Gli otto sotto il display: cosa comandano i rotativi, con la scritta che
    // compare sopra ognuno. E' il mestiere della fila di assegnazione.
    if (pushCC >= push2::lowerDisplayButtonCC && pushCC < push2::lowerDisplayButtonCC + 8)
    {
        static const int assign[8] =
        {
            mcu::note::assignTrack, mcu::note::assignSend, mcu::note::assignPan,
            mcu::note::assignPlugin, mcu::note::assignEq, mcu::note::assignInstrument,
            mcu::note::flip, -1
        };
        return assign[pushCC - push2::lowerDisplayButtonCC];
    }

    // La colonna a destra dei pad: F1..F8, con il CC 43 in alto.
    for (int row = 0; row < push2::numSceneButtons; ++row)
        if (push2::sceneButtonCC (row) == pushCC)
            return mcu::note::fBase + row;

    for (const auto& link : logicButtons)
        if (link.pushCC == pushCC)
            return link.mcuNote;

    return -1;
}

int Surface::noteForPad (int row, int column) const
{
    if (row < 0 || row > 7 || column < 0 || column > 7)
        return -1;

    if (row >= 4)
    {
        // Le quattro file in basso sono le strisce: Rec, Solo, Mute, Select.
        static const int base[4] = { mcu::note::recBase, mcu::note::soloBase,
                                     mcu::note::muteBase, mcu::note::selectBase };
        return base[row - 4] + column;
    }

    return padRows[row][column];
}

std::vector<mcu::Bytes> Surface::fromPush (const PushEvent& e)
{
    std::vector<mcu::Bytes> out;

    switch (e.type)
    {
        case PushEvent::Type::button:
        {
            const int n = noteForButton (e.cc);
            if (n >= 0)
                out.push_back (mcu::buttonMessage (n, e.down));
            break;
        }

        case PushEvent::Type::pad:
        {
            const int n = noteForPad (e.row, e.column);
            if (n >= 0)
                out.push_back (mcu::buttonMessage (n, e.down));
            break;
        }

        case PushEvent::Type::encoder:
        {
            if (e.delta == 0)
                break;

            if (e.index >= mcu::numStrips)
            {
                // Il rotativo grande: il fader generale. La Mackie manda una
                // posizione assoluta, quindi partiamo da dove siamo.
                const int step = 128;
                const int now = std::clamp (state.masterFader() + e.delta * step, 0, 16383);
                out.push_back (mcu::faderTouch (mcu::numStrips, true));
                out.push_back (mcu::faderMove (mcu::numStrips, now));
                out.push_back (mcu::faderTouch (mcu::numStrips, false));
                break;
            }

            if (flipped)
            {
                // Con Flip i rotativi muovono i fader. Il tocco va finto:
                // senza, Logic non registra il movimento.
                const int step = 128;
                const int now = std::clamp (state.strip (e.index).fader + e.delta * step, 0, 16383);
                out.push_back (mcu::faderTouch (e.index, true));
                out.push_back (mcu::faderMove (e.index, now));
                out.push_back (mcu::faderTouch (e.index, false));
            }
            else
            {
                out.push_back (mcu::vpotTurn (e.index, e.delta));
            }
            break;
        }

        case PushEvent::Type::encoderTouch:
            if (e.index >= 0 && e.index < mcu::numStrips && flipped)
                out.push_back (mcu::faderTouch (e.index, e.down));
            break;

        case PushEvent::Type::stripTouch:
            if (! e.down)
                lastStrip = -1;
            break;

        case PushEvent::Type::strip:
        {
            // La striscia a sinistra fa da rotella: conta gli scatti dal punto
            // in cui il dito si e' posato, cosi' lo scrub va avanti e indietro.
            const int ticks = e.value / 512;
            if (lastStrip < 0)
            {
                lastStrip = ticks;
                break;
            }
            const int delta = ticks - lastStrip;
            if (delta != 0)
            {
                lastStrip = ticks;
                out.push_back (mcu::jogTurn (delta));
            }
            break;
        }
    }

    return out;
}

bool Surface::fromDaw (const std::uint8_t* data, int size)
{
    return state.handle (data, size);
}

PadLight Surface::padLight (int row, int column) const
{
    PadLight light;
    const int n = noteForPad (row, column);
    if (n < 0)
        return light;

    if (row >= 4)
    {
        const mcu::Strip s = state.strip (column);
        const mcu::Led led = row == 4 ? s.rec
                           : row == 5 ? s.solo
                           : row == 6 ? s.mute
                                      : s.select;

        // Una striscia senza nome e' una traccia che non c'e': pad spento.
        if (trimmed (s.name) == 0 && led == mcu::Led::off)
            return light;

        const int bright = row == 4 ? palette::rosso
                         : row == 5 ? palette::ambra
                         : row == 6 ? palette::blu
                                    : palette::fromStripColour (s.colour);
        const int dim = row == 7 ? palette::bluScuro : palette::grigio;

        light.colour = led == mcu::Led::off ? dim : bright;
        light.blink = led == mcu::Led::blink;
        return light;
    }

    // Le file in alto seguono il LED che manda il programma.
    const mcu::Led led = state.transport (n);
    light.colour = led == mcu::Led::off ? palette::bluScuro : palette::celeste;
    light.blink = led == mcu::Led::blink;
    return light;
}

mcu::Led Surface::buttonLight (int pushCC) const
{
    const int n = noteForButton (pushCC);
    if (n < 0)
        return mcu::Led::off;
    return state.transport (n);
}

std::vector<std::string> Surface::encoderLabels() const
{
    std::vector<std::string> out;
    const auto all = state.strips();
    for (const auto& s : all)
    {
        std::string name = s.name.substr (0, static_cast<std::size_t> (trimmed (s.name)));
        std::string value = s.value.substr (0, static_cast<std::size_t> (trimmed (s.value)));
        if (name.empty() && value.empty())
            out.push_back ("");
        else
            out.push_back (name + "|" + value);
    }
    return out;
}

namespace palette
{
void rgb (int index, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b)
{
    switch (index)
    {
        case grigio:   r = 0x9b; g = 0x9d; b = 0xa2; break;
        case blu:      r = 0x3d; g = 0x8b; b = 0xff; break;
        case celeste:  r = 0x7f; g = 0xe0; b = 0xff; break;
        case verde:    r = 0x1f; g = 0x8a; b = 0x4c; break;
        case ambra:    r = 0xff; g = 0xb0; b = 0x20; break;
        case rosso:    r = 0xff; g = 0x3b; b = 0x30; break;
        case bianco:   r = 0xf3; g = 0xf3; b = 0xf1; break;
        case bluScuro: r = 0x16; g = 0x30; b = 0x7a; break;
        case magenta:  r = 0xc0; g = 0x60; b = 0xff; break;
        default:       r = 0x00; g = 0x00; b = 0x00; break;
    }
}

int fromStripColour (std::uint8_t c)
{
    switch (static_cast<mcu::StripColour> (c & 0x07))
    {
        case mcu::StripColour::off:     return bluScuro;
        case mcu::StripColour::red:     return rosso;
        case mcu::StripColour::green:   return verde;
        case mcu::StripColour::yellow:  return ambra;
        case mcu::StripColour::blue:    return blu;
        case mcu::StripColour::magenta: return magenta;
        case mcu::StripColour::cyan:    return celeste;
        case mcu::StripColour::white:   return bianco;
    }
    return bianco;
}
} // namespace palette
} // namespace surface
