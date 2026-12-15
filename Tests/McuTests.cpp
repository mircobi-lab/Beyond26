#include "mcu/Mcu.h"
#include "mcu/Mixer.h"

#include <juce_core/juce_core.h>

// I byte della Mackie Control: quelli che mandiamo e quelli che leggiamo.
// Ogni prova nasce da uno dei tre documenti messi a confronto, non da come mi
// ricordo che funzioni: vedi docs/protocollo-mcu.md.
class McuTests final : public juce::UnitTest
{
public:
    McuTests() : juce::UnitTest ("Protocollo Mackie Control", "beyond26") {}

    void runTest() override
    {
        using namespace mcu;

        beginTest ("intestazione del sysex");
        {
            const auto s = sysex (Device::mackieControl, cmd::lcd, { 0x00, 'C', 'I', 'A', 'O' });
            expectEquals ((int) s.size(), 12);
            expectEquals ((int) s[0], 0xF0);
            expectEquals ((int) s[1], 0x00);
            expectEquals ((int) s[2], 0x00);
            expectEquals ((int) s[3], 0x66);
            expectEquals ((int) s[4], 0x14);
            expectEquals ((int) s[5], 0x12);
            expectEquals ((int) s.back(), 0xF7);
        }

        beginTest ("i rotativi mandano scatti relativi");
        {
            expectEquals ((int) relativeValue (1), 0x01);
            expectEquals ((int) relativeValue (-1), 0x41);
            expectEquals ((int) relativeValue (7), 0x07);
            expectEquals ((int) relativeValue (-7), 0x47);
            expectEquals (ticksFromRelative (0x01), 1);
            expectEquals (ticksFromRelative (0x41), -1);
            expectEquals (ticksFromRelative (0x0A), 10);
            expectEquals (ticksFromRelative (0x4A), -10);
        }

        beginTest ("il fader e' un pitch bend a 14 bit, uno per canale");
        {
            auto f = faderMove (2, 16383);
            expectEquals ((int) f[0], 0xE2);
            expectEquals ((int) f[1], 0x7F);
            expectEquals ((int) f[2], 0x7F);

            f = faderMove (8, 8192);              // il canale 9 e' il generale
            expectEquals ((int) f[0], 0xE8);
            expectEquals ((int) f[1], 0x00);
            expectEquals ((int) f[2], 0x40);

            const std::uint8_t back[] = { 0xE3, 0x00, 0x40 };
            const auto in = parse (back, 3);
            expect (in.kind == Incoming::Kind::fader);
            expectEquals (in.position, 3);
            expectEquals (in.value, 8192);
        }

        beginTest ("l'anello del rotativo: modo, valore e puntino");
        {
            const std::uint8_t ring[] = { 0xB0, 48 + 5, 0x40 | 0x10 | 6 };
            const auto in = parse (ring, 3);
            expect (in.kind == Incoming::Kind::vpotRing);
            expectEquals (in.position, 5);
            expect (in.ring == RingMode::boostCut);
            expectEquals (in.ringValue, 6);
            expect (in.ringCentreLed);
        }

        beginTest ("il meter arriva come pressione di canale");
        {
            const std::uint8_t m[] = { 0xD0, 0x7C };     // striscia 7 a 0 dB
            const auto in = parse (m, 2);
            expect (in.kind == Incoming::Kind::meter);
            expectEquals (in.position, 7);
            expectEquals (in.value, 12);

            const std::uint8_t over[] = { 0xD0, 0x2E };  // striscia 2, sovraccarico
            const auto o = parse (over, 2);
            expectEquals (o.position, 2);
            expect (o.overload);
        }

        beginTest ("i LED dei tasti: 0 spento, 1 lampeggia, 127 acceso");
        {
            const std::uint8_t on[] = { 0x90, note::play, 127 };
            expect (parse (on, 3).led == Led::on);
            const std::uint8_t blink[] = { 0x90, note::record, 1 };
            expect (parse (blink, 3).led == Led::blink);
            const std::uint8_t off[] = { 0x90, note::stop, 0 };
            expect (parse (off, 3).led == Led::off);
        }

        beginTest ("il colore delle strisce, comando 72");
        {
            const auto col = sysex (Device::mackieControl, cmd::stripColour,
                                    { 0x02, 0x02, 0x05, 0x04, 0x07, 0x07, 0x07, 0x07 });
            const auto in = parse (col.data(), (int) col.size());
            expect (in.kind == Incoming::Kind::stripColour);
            expectEquals ((int) in.colours[0], 2);
            expectEquals ((int) in.colours[2], 5);
            expectEquals ((int) in.colours[3], 4);
            expectEquals ((int) in.colours[7], 7);
        }

        beginTest ("il display a due righe finisce nelle strisce giuste");
        {
            Mixer mix;
            const auto upper = sysex (Device::mackieControl, cmd::lcd,
                                      { 0x00, 'K','i','c','k',' ',' ',' ',
                                              'S','n','a','r','e',' ',' ' });
            expect (mix.handle (upper.data(), (int) upper.size()));
            expectEquals (juce::String (mix.strip (0).name), juce::String ("Kick   "));
            expectEquals (juce::String (mix.strip (1).name), juce::String ("Snare  "));

            const auto lower = sysex (Device::mackieControl, cmd::lcd,
                                      { 0x38, '-','1','2','.','0',' ',' ' });
            expect (mix.handle (lower.data(), (int) lower.size()));
            expectEquals (juce::String (mix.strip (0).value), juce::String ("-12.0  "));
            expectEquals (juce::String (mix.strip (0).name), juce::String ("Kick   "));
        }

        beginTest ("il sysex senza F0 e F7, come lo passa JUCE");
        {
            const auto full = sysex (Device::mackieControl, cmd::lcd,
                                     { 0x00, 'V','o','c','e',' ',' ',' ' });
            const std::vector<std::uint8_t> nude (full.begin() + 1, full.end() - 1);
            Mixer mix;
            expect (mix.handle (nude.data(), (int) nude.size()));
            expectEquals (juce::String (mix.strip (0).name), juce::String ("Voce   "));
        }

        beginTest ("il time code: il CC 64 e' la cifra piu' a destra");
        {
            Mixer mix;
            for (int i = 0; i < 10; ++i)
            {
                const std::uint8_t tc[] = { 0xB0, (std::uint8_t) (cc::timeCodeBase + i),
                                            (std::uint8_t) ('0' + i) };
                mix.handle (tc, 3);
            }
            expectEquals (juce::String (mix.timeCode()), juce::String ("9876543210"));

            bool dot = false;
            expectEquals (timeCodeChar (0x40 | '3', dot), '3');
            expect (dot);
            expectEquals (timeCodeChar ('7', dot), '7');
            expect (! dot);
        }

        beginTest ("i LED delle strisce vanno sulla striscia giusta");
        {
            Mixer mix;
            const std::uint8_t mute[] = { 0x90, (std::uint8_t) (note::muteBase + 3), 127 };
            mix.handle (mute, 3);
            expect (mix.strip (3).mute == Led::on);
            expect (mix.strip (2).mute == Led::off);

            const std::uint8_t solo[] = { 0x90, (std::uint8_t) (note::soloBase), 1 };
            mix.handle (solo, 3);
            expect (mix.strip (0).solo == Led::blink);

            const std::uint8_t rec[] = { 0x90, (std::uint8_t) (note::recBase + 7), 127 };
            mix.handle (rec, 3);
            expect (mix.strip (7).rec == Led::on);
        }

        beginTest ("l'azzeramento spegne tutto");
        {
            Mixer mix;
            const std::uint8_t mute[] = { 0x90, (std::uint8_t) (note::muteBase + 3), 127 };
            mix.handle (mute, 3);
            const auto rst = sysex (Device::mackieControl, cmd::reset);
            mix.handle (rst.data(), (int) rst.size());
            expect (mix.strip (3).mute == Led::off);
            expectEquals ((int) mix.strip (0).colour, 7);
        }

        beginTest ("prima che il programma parli non diciamo che parla");
        {
            Mixer mix;
            expect (! mix.anySignOfLife());
            const std::uint8_t on[] = { 0x90, note::play, 127 };
            mix.handle (on, 3);
            expect (mix.anySignOfLife());
        }

        beginTest ("i messaggi storti non fanno danni");
        {
            Mixer mix;
            expect (! mix.handle (nullptr, 0));
            const std::uint8_t corto[] = { 0xF0, 0x00, 0xF7 };
            mix.handle (corto, 3);
            const std::uint8_t altroCostruttore[] = { 0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01, 0xF7 };
            expect (! mix.handle (altroCostruttore, 7));
            const auto fuori = sysex (Device::mackieControl, cmd::lcd, { 0x7F, 'X' });
            mix.handle (fuori.data(), (int) fuori.size());   // posizione oltre il display
        }
    }
};

static McuTests mcuTests;
