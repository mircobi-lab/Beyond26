#include "ui/MixerScreen.h"

#include <juce_graphics/juce_graphics.h>

// Lo schermo del Push: che abbia la misura giusta, che una striscia viva si
// veda e che una vuota resti spenta. Alla fine salva un PNG, cosi' si guarda
// com'e' venuto invece di fidarsi.
class ScreenTests final : public juce::UnitTest
{
public:
    ScreenTests() : juce::UnitTest ("Schermo del mixer", "beyond26") {}

    static int lit (const juce::Image& image, juce::Rectangle<int> area)
    {
        int count = 0;
        for (int y = area.getY(); y < area.getBottom(); ++y)
            for (int x = area.getX(); x < area.getRight(); ++x)
                if (image.getPixelAt (x, y).getPerceivedBrightness() > 0.35f)
                    ++count;
        return count;
    }

    void runTest() override
    {
        beginTest ("la misura e' quella del display del Push");
        mcu::Mixer vuoto;
        const auto spento = beyond26::renderMixerScreen (vuoto, "LOGIC", {}, nullptr);
        expectEquals (spento.getWidth(), 960);
        expectEquals (spento.getHeight(), 160);

        beginTest ("con le tracce dentro, le colonne si accendono");
        mcu::Mixer mix;
        const auto nomi = mcu::sysex (mcu::Device::mackieControl, mcu::cmd::lcd,
                                      { 0x00,
                                        'K','i','c','k',' ',' ',' ',
                                        'S','n','a','r','e',' ',' ',
                                        'B','a','s','s',' ',' ',' ',
                                        'V','o','c','e',' ',' ',' ' });
        const auto valori = mcu::sysex (mcu::Device::mackieControl, mcu::cmd::lcd,
                                        { 0x38,
                                          '-','6','.','0',' ',' ',' ',
                                          '-','1','2','.','0',' ',' ',
                                          ' ','0','.','0',' ',' ',' ',
                                          '-','3','.','5',' ',' ',' ' });
        mix.handle (nomi.data(), (int) nomi.size());
        mix.handle (valori.data(), (int) valori.size());

        const auto colori = mcu::sysex (mcu::Device::mackieControl, mcu::cmd::stripColour,
                                        { 0x02, 0x04, 0x05, 0x06, 0x07, 0x07, 0x07, 0x07 });
        mix.handle (colori.data(), (int) colori.size());

        for (int i = 0; i < 4; ++i)
        {
            const std::uint8_t ring[] = { 0xB0, (std::uint8_t) (mcu::cc::vpotRing + i),
                                          (std::uint8_t) (0x10 | (3 + i * 2)) };
            mix.handle (ring, 3);
            const std::uint8_t meter[] = { 0xD0, (std::uint8_t) ((i << 4) | (4 + i * 2)) };
            mix.handle (meter, 2);
        }

        const std::uint8_t mute[] = { 0x90, (std::uint8_t) (mcu::note::muteBase + 1), 127 };
        const std::uint8_t solo[] = { 0x90, (std::uint8_t) (mcu::note::soloBase + 2), 127 };
        const std::uint8_t rec[]  = { 0x90, (std::uint8_t) (mcu::note::recBase + 0), 127 };
        const std::uint8_t sel[]  = { 0x90, (std::uint8_t) (mcu::note::selectBase + 3), 127 };
        mix.handle (mute, 3);
        mix.handle (solo, 3);
        mix.handle (rec, 3);
        mix.handle (sel, 3);

        for (int i = 0; i < 10; ++i)
        {
            const std::uint8_t tc[] = { 0xB0, (std::uint8_t) (mcu::cc::timeCodeBase + i),
                                        (std::uint8_t) ("0010304020"[9 - i]) };
            mix.handle (tc, 3);
        }

        const auto image = beyond26::renderMixerScreen (mix, "LOGIC", "FLIP", nullptr);

        const juce::Rectangle<int> prima { 0, 26, 120, 134 };
        const juce::Rectangle<int> quinta { 480, 26, 120, 134 };
        const int accesiPrima = lit (image, prima);
        const int accesiQuinta = lit (image, quinta);

        expect (accesiPrima > 200, "la prima colonna e' quasi spenta: " + juce::String (accesiPrima));
        expect (accesiPrima > accesiQuinta * 2,
                "la colonna vuota e' accesa quanto quella piena: "
                  + juce::String (accesiPrima) + " contro " + juce::String (accesiQuinta));

        beginTest ("la testata scrive il tempo");
        expect (lit (image, { 700, 0, 260, 26 }) > 40);

        beginTest ("il PNG per guardarlo");
        {
            auto file = juce::File::getCurrentWorkingDirectory().getChildFile ("schermo-mixer.png");
            file.deleteFile();                      // createOutputStream accoda
            if (auto stream = file.createOutputStream())
            {
                juce::PNGImageFormat png;
                expect (png.writeImageToStream (image, *stream));
                stream->flush();
            }
            expect (file.existsAsFile());
            logMessage ("scritto " + file.getFullPathName());
        }
    }
};

static ScreenTests screenTests;
