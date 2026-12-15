#include "surface/Surface.h"
#include "push2/Push2Protocol.h"

#include <juce_core/juce_core.h>

// La mappa fra il Push e la Mackie: che ogni tasto vada dove deve, e che non ci
// siano due tasti che fanno la stessa cosa senza che nessuno se ne accorga.
class SurfaceTests final : public juce::UnitTest
{
public:
    SurfaceTests() : juce::UnitTest ("Mappa del Push 2", "beyond26") {}

    void runTest() override
    {
        using namespace surface;

        beginTest ("i tasti intorno al display");
        {
            Surface s;
            expectEquals (s.noteForButton (push2::upperDisplayButtonCC), mcu::note::vpotBase);
            expectEquals (s.noteForButton (push2::upperDisplayButtonCC + 7), mcu::note::vpotBase + 7);
            expectEquals (s.noteForButton (push2::lowerDisplayButtonCC), mcu::note::assignTrack);
            expectEquals (s.noteForButton (push2::lowerDisplayButtonCC + 5), mcu::note::assignInstrument);
            expectEquals (s.noteForButton (push2::lowerDisplayButtonCC + 6), mcu::note::flip);
            expectEquals (s.noteForButton (push2::lowerDisplayButtonCC + 7), -1);
        }

        beginTest ("la colonna delle scene fa F1..F8, con F1 in alto");
        {
            Surface s;
            expectEquals (s.noteForButton (push2::sceneButtonCC (0)), mcu::note::fBase);
            expectEquals (s.noteForButton (push2::sceneButtonCC (7)), mcu::note::fBase + 7);
        }

        beginTest ("trasporto e modificatori");
        {
            Surface s;
            expectEquals (s.noteForButton (push2::playCC), mcu::note::play);
            expectEquals (s.noteForButton (push2::stopCC), mcu::note::stop);
            expectEquals (s.noteForButton (86), mcu::note::record);
            expectEquals (s.noteForButton (push2::shiftCC), mcu::note::shift);
            expectEquals (s.noteForButton (48), mcu::note::option);
            expectEquals (s.noteForButton (push2::muteCC), mcu::note::control);
            expectEquals (s.noteForButton (push2::soloCC), mcu::note::alt);
            expectEquals (s.noteForButton (7), -1);
        }

        beginTest ("le quattro file di pad in basso sono le strisce");
        {
            Surface s;
            expectEquals (s.noteForPad (4, 0), mcu::note::recBase);
            expectEquals (s.noteForPad (5, 3), mcu::note::soloBase + 3);
            expectEquals (s.noteForPad (6, 7), mcu::note::muteBase + 7);
            expectEquals (s.noteForPad (7, 2), mcu::note::selectBase + 2);
            expectEquals (s.noteForPad (-1, 0), -1);
            expectEquals (s.noteForPad (0, 9), -1);
        }

        beginTest ("nessuna funzione della Mackie sta in due posti");
        {
            Surface s;
            int volte[128] = {};
            for (int cc = 0; cc < 128; ++cc)
            {
                const int n = s.noteForButton (cc);
                if (n >= 0 && n < 128)
                    ++volte[n];
            }
            for (int row = 0; row < 8; ++row)
                for (int col = 0; col < 8; ++col)
                {
                    const int n = s.noteForPad (row, col);
                    if (n >= 0 && n < 128)
                        ++volte[n];
                }

            juce::StringArray doppioni;
            for (int n = 0; n < 128; ++n)
                if (volte[n] > 1)
                    doppioni.add (juce::String (n));

            expectEquals (doppioni.joinIntoString (", "), juce::String());
        }

        beginTest ("premere un pad manda la nota, lasciarlo la spegne");
        {
            Surface s;
            PushEvent e;
            e.type = PushEvent::Type::pad;
            e.row = 6; e.column = 2; e.down = true;
            auto msgs = s.fromPush (e);
            expectEquals ((int) msgs.size(), 1);
            expectEquals ((int) msgs[0][0], 0x90);
            expectEquals ((int) msgs[0][1], mcu::note::muteBase + 2);
            expectEquals ((int) msgs[0][2], 127);

            e.down = false;
            msgs = s.fromPush (e);
            expectEquals ((int) msgs[0][2], 0);
        }

        beginTest ("un rotativo muove il V-Pot");
        {
            Surface s;
            PushEvent e;
            e.type = PushEvent::Type::encoder;
            e.index = 3; e.delta = -2;
            const auto msgs = s.fromPush (e);
            expectEquals ((int) msgs.size(), 1);
            expectEquals ((int) msgs[0][0], 0xB0);
            expectEquals ((int) msgs[0][1], mcu::cc::vpotTurn + 3);
            expectEquals ((int) msgs[0][2], 0x42);
        }

        beginTest ("con Flip il rotativo muove il fader, col tocco finto intorno");
        {
            Surface s;
            s.setFlip (true);
            PushEvent e;
            e.type = PushEvent::Type::encoder;
            e.index = 3; e.delta = 2;
            const auto msgs = s.fromPush (e);
            expectEquals ((int) msgs.size(), 3);
            expectEquals ((int) msgs[0][1], mcu::note::faderTouchBase + 3);
            expectEquals ((int) msgs[0][2], 127);
            expectEquals ((int) (msgs[1][0] & 0xF0), 0xE0);
            expectEquals ((int) (msgs[1][0] & 0x0F), 3);
            expectEquals ((int) msgs[2][2], 0);
        }

        beginTest ("il rotativo grande muove il generale");
        {
            Surface s;
            PushEvent e;
            e.type = PushEvent::Type::encoder;
            e.index = mcu::numStrips; e.delta = 1;
            const auto msgs = s.fromPush (e);
            expectEquals ((int) msgs.size(), 3);
            expectEquals ((int) (msgs[1][0] & 0x0F), 8);
        }

        beginTest ("la striscia fa da rotella, e il primo tocco non salta");
        {
            Surface s;
            PushEvent e;
            e.type = PushEvent::Type::strip;
            e.value = 8192;
            expect (s.fromPush (e).empty());

            e.value = 8192 + 512 * 3;
            const auto msgs = s.fromPush (e);
            expectEquals ((int) msgs.size(), 1);
            expectEquals ((int) msgs[0][1], mcu::cc::jogWheel);
            expectEquals ((int) msgs[0][2], 3);
        }

        beginTest ("i pad senza traccia restano spenti");
        {
            Surface s;
            expectEquals (s.padLight (7, 0).colour, palette::spento);

            const auto lcd = mcu::sysex (mcu::Device::mackieControl, mcu::cmd::lcd,
                                         { 0x00, 'B','a','s','s',' ',' ',' ' });
            s.fromDaw (lcd.data(), (int) lcd.size());
            expect (s.padLight (7, 0).colour != palette::spento);

            const std::uint8_t mute[] = { 0x90, (std::uint8_t) mcu::note::muteBase, 127 };
            s.fromDaw (mute, 3);
            expectEquals (s.padLight (6, 0).colour, palette::blu);
            expect (! s.padLight (6, 0).blink);

            const std::uint8_t blink[] = { 0x90, (std::uint8_t) mcu::note::soloBase, 1 };
            s.fromDaw (blink, 3);
            expect (s.padLight (5, 0).blink);
        }

        beginTest ("le etichette dei rotativi");
        {
            Surface s;
            const auto upper = mcu::sysex (mcu::Device::mackieControl, mcu::cmd::lcd,
                                           { 0x00, 'B','a','s','s',' ',' ',' ' });
            const auto lower = mcu::sysex (mcu::Device::mackieControl, mcu::cmd::lcd,
                                           { 0x38, '-','6','.','0',' ',' ',' ' });
            s.fromDaw (upper.data(), (int) upper.size());
            s.fromDaw (lower.data(), (int) lower.size());

            const auto labels = s.encoderLabels();
            expectEquals ((int) labels.size(), 8);
            expectEquals (juce::String (labels[0]), juce::String ("Bass|-6.0"));
            expect (labels[4].empty());
        }

        beginTest ("la tavolozza ha un colore per ogni voce");
        {
            for (int i = 1; i < palette::count; ++i)
            {
                std::uint8_t r = 0, g = 0, b = 0;
                palette::rgb (i, r, g, b);
                expect (r + g + b > 0, "la voce " + juce::String (i) + " e' nera");
            }
            std::uint8_t r = 1, g = 1, b = 1;
            palette::rgb (palette::spento, r, g, b);
            expectEquals ((int) (r + g + b), 0);

            for (std::uint8_t c = 1; c < 8; ++c)
                expect (palette::fromStripColour (c) != palette::spento);
        }

        beginTest ("i tre profili girano in tondo");
        {
            expect (nextProfile (Profile::logic) == Profile::finalCut);
            expect (nextProfile (Profile::finalCut) == Profile::resolve);
            expect (nextProfile (Profile::resolve) == Profile::logic);
            expectEquals (juce::String (profileName (Profile::logic)), juce::String ("LOGIC"));
        }
    }
};

static SurfaceTests surfaceTests;
