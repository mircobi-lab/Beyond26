#pragma once

// Quello che il programma di montaggio ci ha detto di se'.
//
// Una Mackie Control non sa niente: il DAW le manda i nomi delle tracce, i
// livelli, i LED e il tempo, e lei li mostra. Questa classe e' la memoria di
// quei messaggi, cosi' il display del Push disegna uno stato invece di
// rincorrere i byte.
//
// Si aggiorna dal thread che legge il MIDI e si legge dal thread che disegna:
// le stringhe stanno dietro un lucchetto, perche' qui non siamo sul thread
// audio e un lucchetto costa meno di uno sbaglio.

#include "mcu/Mcu.h"

#include <array>
#include <mutex>
#include <string>

namespace mcu
{
struct Strip
{
    std::string name;           // riga di sopra, sette caratteri
    std::string value;          // riga di sotto
    int fader = 0;              // 0..16383
    int meter = 0;              // 0..12
    bool overload = false;
    RingMode ringMode = RingMode::single;
    int ringValue = 0;          // 0..11
    bool ringCentre = false;
    Led rec = Led::off, solo = Led::off, mute = Led::off, select = Led::off;
    std::uint8_t colour = 7;    // come lo manda il comando 72: 7 = bianco
};

class Mixer
{
public:
    // Mastica un messaggio MIDI arrivato dal DAW. Torna true se qualcosa e'
    // cambiato e vale la pena ridisegnare.
    bool handle (const std::uint8_t* data, int size);

    Strip strip (int index) const;
    std::array<Strip, numStrips> strips() const;
    std::string timeCode() const;       // dieci cifre, con i punti dove ci sono
    std::string assignment() const;     // le due cifre del display piccolo
    Led transport (int noteNumber) const;
    int masterFader() const;
    bool anySignOfLife() const;         // il DAW ci ha parlato almeno una volta

    void clear();

private:
    void writeLcd (int position, const std::string& text);

    mutable std::mutex lock;
    std::array<Strip, numStrips> items {};
    std::array<char, 10> digits { { ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ' } };
    std::array<bool, 10> dots {};
    std::string assign;
    std::array<Led, 128> leds {};
    int master = 0;
    bool heard = false;
};

// Dal valore di un CC del time code al carattere da scrivere.
// Il bit 6 e' il punto; i sei bit bassi sono il carattere con il bit 0x40
// tolto via, quindi sotto 0x20 e' una lettera e si rimette.
char timeCodeChar (int ccValue, bool& dot);

// Il colore della striscia come lo manda il comando 72.
enum class StripColour : std::uint8_t
{
    off = 0, red = 1, green = 2, yellow = 3,
    blue = 4, magenta = 5, cyan = 6, white = 7
};
} // namespace mcu
