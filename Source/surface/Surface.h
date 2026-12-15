#pragma once

// Dal Push 2 al programma di montaggio e ritorno.
//
// Il Push non ha fader motorizzati ne' schermini sopra ogni canale: ha otto
// rotativi, due file di tasti intorno al display, 64 pad a colori e un display
// solo. La Mackie Control si aspetta otto strisce complete, quindi il lavoro di
// questa classe e' far combaciare le due forme:
//
//   gli otto rotativi in alto  -> i V-Pot 1..8
//   i tasti sopra il display   -> Select 1..8
//   i tasti sotto il display   -> Mute 1..8
//   le quattro file di pad in basso -> Rec, Solo, Mute, Select
//   le quattro file in alto    -> assegnazioni, F1..F8, automazione, vista
//   la striscia a sinistra     -> la rotella dello scrub
//   play, stop, record         -> gli stessi tasti della Mackie
//
// Niente JUCE: si prova con un compilatore e basta.

#include "mcu/Mcu.h"
#include "mcu/Mixer.h"

#include <string>
#include <vector>

namespace surface
{
enum class Profile { logic, finalCut, resolve };

std::string profileName (Profile);
Profile nextProfile (Profile);

// Cosa e' successo sul Push.
struct PushEvent
{
    enum class Type { pad, button, encoder, encoderTouch, strip, stripTouch };

    Type type = Type::button;
    int row = 0, column = 0;   // pad
    int cc = 0;                // tasto o rotativo: il CC del Push
    int index = 0;             // rotativo 0..7, 8 = master
    int delta = 0;             // scatti del rotativo, con il segno
    int value = 0;             // striscia: 0..16383
    bool down = false;
};

// Come si accende un pad: spento, acceso piano, acceso, lampeggiante.
struct PadLight
{
    int colour = 0;            // indice nella tavolozza del Push
    bool blink = false;
};

class Surface
{
public:
    explicit Surface (Profile p = Profile::logic);

    void setProfile (Profile);
    Profile profile() const noexcept { return current; }

    // Il Push ha mosso qualcosa: ecco cosa mandare al programma.
    std::vector<mcu::Bytes> fromPush (const PushEvent&);

    // Il programma ha parlato: aggiorna lo stato. true se va ridisegnato.
    bool fromDaw (const std::uint8_t* data, int size);

    const mcu::Mixer& mixer() const noexcept { return state; }
    mcu::Mixer& mixer() noexcept { return state; }

    // Luci
    PadLight padLight (int row, int column) const;
    mcu::Led buttonLight (int pushCC) const;

    // Le otto etichette sotto il display, una per rotativo.
    std::vector<std::string> encoderLabels() const;

    // Flip: i rotativi muovono il fader invece del V-Pot, come sulla Mackie.
    void setFlip (bool);
    bool isFlipped() const noexcept { return flipped; }

    // Quale nota della Mackie risponde a un tasto del Push, -1 se nessuna.
    int noteForButton (int pushCC) const;
    // Quale nota risponde a un pad, -1 se quel pad non fa niente.
    int noteForPad (int row, int column) const;

private:
    Profile current = Profile::logic;
    mcu::Mixer state;
    bool flipped = false;
    int lastStrip = -1;        // ultimo tocco della striscia, per lo scrub
};

// La tavolozza che Beyond26 carica sul Push: indici fissi, cosi' il codice
// parla di colori e non di numeri.
namespace palette
{
constexpr int spento   = 0;
constexpr int grigio   = 1;
constexpr int blu      = 2;
constexpr int celeste  = 3;
constexpr int verde    = 4;
constexpr int ambra    = 5;
constexpr int rosso    = 6;
constexpr int bianco   = 7;
constexpr int bluScuro = 8;
constexpr int magenta  = 9;
constexpr int count    = 10;

// r, g, b di ogni voce: i colori del pannello MBStudio.
void rgb (int index, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b);

// Il colore che il comando 72 chiama 0..7, tradotto nella nostra tavolozza.
int fromStripColour (std::uint8_t);
} // namespace palette
} // namespace surface
