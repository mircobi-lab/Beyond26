#pragma once

// Protocollo Mackie Control, la parte che serve a noi.
//
// Mackie non ha mai pubblicato la specifica: i byte qui sotto vengono da tre
// descrizioni indipendenti messe a confronto, e le discordanze sono scritte in
// docs/protocollo-mcu.md. Niente JUCE qui dentro, cosi' si prova con un
// compilatore e basta.

#include <cstdint>
#include <string>
#include <vector>

namespace mcu
{
using Bytes = std::vector<std::uint8_t>;

// ---------------------------------------------------------------- sysex
constexpr std::uint8_t manufacturer0 = 0x00, manufacturer1 = 0x00, manufacturer2 = 0x66;

enum class Device : std::uint8_t
{
    hui            = 0x05,
    logicControl   = 0x10,
    logicControlXT = 0x11,
    mackieControl  = 0x14,   // quello che usiamo
    mackieXT       = 0x15,
};

namespace cmd
{
constexpr std::uint8_t deviceQuery   = 0x00;
constexpr std::uint8_t hostQuery     = 0x01;
constexpr std::uint8_t hostReply     = 0x02;
constexpr std::uint8_t hostConfirm   = 0x03;
constexpr std::uint8_t hostError     = 0x04;
constexpr std::uint8_t transportClick= 0x0A;
constexpr std::uint8_t backlight     = 0x0B;
constexpr std::uint8_t touchlessFader= 0x0C;
constexpr std::uint8_t touchSense    = 0x0E;
constexpr std::uint8_t goOffline     = 0x0F;
constexpr std::uint8_t timeCode      = 0x10;
constexpr std::uint8_t assignment    = 0x11;
constexpr std::uint8_t lcd           = 0x12;
constexpr std::uint8_t versionQuery  = 0x13;
constexpr std::uint8_t versionReply  = 0x14;
constexpr std::uint8_t meterMode     = 0x20;
constexpr std::uint8_t globalMeter   = 0x21;
constexpr std::uint8_t fadersToZero  = 0x61;
constexpr std::uint8_t allLedsOff    = 0x62;
constexpr std::uint8_t reset         = 0x63;
constexpr std::uint8_t stripColour   = 0x72; // non documentato: lo manda Logic 11.2
} // namespace cmd

constexpr int numStrips = 8;

// Il display della Mackie: due righe da 56 caratteri, sette per striscia.
constexpr int lcdColumns      = 56;
constexpr int lcdStripWidth   = 7;
constexpr int lcdLowerOffset  = 56;  // da 0x38 in poi e' la riga di sotto
constexpr int lcdMaxPosition  = 0x6F;

// ---------------------------------------------------------------- note
namespace note
{
constexpr int recBase    = 0;    // 0..7
constexpr int soloBase   = 8;
constexpr int muteBase   = 16;
constexpr int selectBase = 24;
constexpr int vpotBase   = 32;   // pressione del rotativo
constexpr int assignTrack = 40, assignSend = 41, assignPan = 42,
              assignPlugin = 43, assignEq = 44, assignInstrument = 45;
constexpr int bankLeft = 46, bankRight = 47, channelLeft = 48, channelRight = 49;
constexpr int flip = 50, globalView = 51, nameValue = 52, smpteBeats = 53;
constexpr int fBase = 54;        // F1..F8 = 54..61
constexpr int shift = 70, option = 71, control = 72, alt = 73;
constexpr int readOff = 74, write = 75, trim = 76, touch = 77, latch = 78;
constexpr int group = 79;
constexpr int save = 80, undo = 81, cancel = 82, enter = 83;
constexpr int marker = 84, nudge = 85, cycle = 86, drop = 87,
              replace = 88, click = 89, soloAll = 90;
constexpr int rewind = 91, forward = 92, stop = 93, play = 94, record = 95;
constexpr int cursorUp = 96, cursorDown = 97, cursorLeft = 98, cursorRight = 99;
constexpr int zoom = 100, scrub = 101;
constexpr int userA = 102, userB = 103;
constexpr int faderTouchBase = 104;   // 104..111, master 112
constexpr int faderTouchMaster = 112;
constexpr int ledSmpte = 113, ledBeats = 114, ledRudeSolo = 115;
constexpr int relayClick = 116;
} // namespace note

// ---------------------------------------------------------------- CC
namespace cc
{
constexpr int vpotTurn = 16;   // 16..23
constexpr int vpotRing = 48;   // 48..55
constexpr int jogWheel = 60;
constexpr int timeCodeBase = 64; // 64..73, il 64 e' la cifra piu' a destra
constexpr int assignBase = 74;
} // namespace cc

// Lo stato di un LED come lo manda il DAW.
enum class Led { off, blink, on };
Led ledFromVelocity (int velocity);
int velocityForLed (Led);

// Il disegno dell'anello intorno al rotativo.
enum class RingMode { single = 0, boostCut = 1, fill = 2, spread = 3 };

// ---------------------------------------------------------------- noi verso il DAW
Bytes sysex (Device, std::uint8_t command, const Bytes& data = {});

// Quello che manda una superficie quando la si tocca.
Bytes buttonMessage (int noteNumber, bool down);
Bytes faderTouch (int strip, bool down);          // strip 0..7, 8 = master
Bytes faderMove (int strip, int value14);         // 0..16383
Bytes vpotTurn (int strip, int ticks);            // positivo = orario
Bytes jogTurn (int ticks);

// Il valore relativo dei rotativi: sei bit di scatti, il settimo e' il verso.
std::uint8_t relativeValue (int ticks);
int ticksFromRelative (int ccValue);

// ---------------------------------------------------------------- DAW verso noi
struct Incoming
{
    enum class Kind
    {
        nothing, lcd, timeCode, assignment, led, fader, vpotRing,
        meter, stripColour, deviceQuery, versionQuery, reset, other
    };

    Kind kind = Kind::nothing;

    int position = 0;          // lcd: posizione di partenza; led: la nota; fader/ring/meter: la striscia
    std::string text;          // lcd, time code, assignment
    Led led = Led::off;
    int value = 0;             // fader 0..16383, meter 0..12
    RingMode ring = RingMode::single;
    int ringValue = 0;         // 0..11
    bool ringCentreLed = false;
    bool overload = false;
    std::uint8_t colours[numStrips] = {};
};

// Legge un messaggio MIDI completo (anche sysex con o senza F0/F7).
Incoming parse (const std::uint8_t* data, int size);

// I sette caratteri di una striscia dentro una riga del display.
int lcdStripForPosition (int position);
} // namespace mcu
