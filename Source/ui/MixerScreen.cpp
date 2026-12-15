#include "ui/MixerScreen.h"

#include "surface/Surface.h"

namespace beyond26
{
namespace
{
const juce::Colour fondo      { 0xff050506 };
const juce::Colour incisione  { 0xff1f2023 };
const juce::Colour stampa     { 0xfff3f3f1 };
const juce::Colour stampaGiu  { 0xff9b9da2 };
const juce::Colour ledSpento  { 0xff1b1d1f };
const juce::Colour ledBlu     { 0xff3d8bff };
const juce::Colour ledVerde   { 0xff3ee05c };
const juce::Colour ledAmbra   { 0xffffb020 };
const juce::Colour ledRosso   { 0xffff3b30 };
const juce::Colour celeste    { 0xff7fe0ff };

constexpr int larghezza = 960, altezza = 160;
constexpr int testata = 26;
constexpr int colonne = mcu::numStrips;

juce::Font withFont (juce::Typeface::Ptr tf, float height)
{
    if (tf != nullptr)
        return juce::Font (juce::FontOptions (tf).withHeight (height));
    return juce::Font (juce::FontOptions (height));
}

juce::String pulita (const std::string& s)
{
    return juce::String (s).trim().toUpperCase();
}

juce::Colour coloreStriscia (std::uint8_t c)
{
    std::uint8_t r = 0, g = 0, b = 0;
    surface::palette::rgb (surface::palette::fromStripColour (c), r, g, b);
    return juce::Colour (r, g, b);
}

void spia (juce::Graphics& g, juce::Rectangle<int> area, mcu::Led led,
           juce::Colour acceso, const juce::String& etichetta, juce::Typeface::Ptr font)
{
    const auto quadrato = area.removeFromLeft (9).reduced (1, 2);
    g.setColour (led == mcu::Led::off ? ledSpento : acceso);
    g.fillRect (quadrato);
    if (led == mcu::Led::on)
    {
        g.setColour (acceso.withAlpha (0.35f));
        g.drawRect (quadrato.expanded (1), 1);
    }
    g.setColour (led == mcu::Led::off ? stampaGiu : stampa);
    g.setFont (withFont (font, 11.0f));
    g.drawFittedText (etichetta, area.withTrimmedLeft (2), juce::Justification::centredLeft, 1, 0.7f);
}

// I quattro modi dell'anello della Mackie, disegnati come undici puntini.
void anello (juce::Graphics& g, juce::Rectangle<int> area,
             mcu::RingMode mode, int valore, bool centro)
{
    constexpr int luci = 11;
    const int passo = area.getWidth() / luci;
    const int diametro = juce::jmin (passo - 2, area.getHeight());
    const int y = area.getCentreY() - diametro / 2;

    for (int i = 0; i < luci; ++i)
    {
        bool acceso = false;
        const int posizione = i + 1;            // 1..11, come il valore della Mackie
        switch (mode)
        {
            case mcu::RingMode::single:   acceso = posizione == valore; break;
            case mcu::RingMode::boostCut: acceso = valore >= 6 ? (posizione >= 6 && posizione <= valore)
                                                               : (posizione <= 6 && posizione >= valore); break;
            case mcu::RingMode::fill:     acceso = posizione <= valore; break;
            case mcu::RingMode::spread:   acceso = std::abs (posizione - 6) <= std::abs (valore - 6); break;
        }
        if (valore <= 0)
            acceso = false;

        g.setColour (acceso ? celeste : ledSpento);
        g.fillEllipse ((float) (area.getX() + i * passo + 1), (float) y,
                       (float) diametro, (float) diametro);
    }

    if (centro)
    {
        g.setColour (ledAmbra);
        g.fillEllipse ((float) (area.getCentreX() - 2), (float) (area.getBottom() - 3), 4.0f, 4.0f);
    }
}

void livello (juce::Graphics& g, juce::Rectangle<int> area, int meter, bool overload)
{
    constexpr int tacche = 12;
    const int passo = area.getWidth() / tacche;
    for (int i = 0; i < tacche; ++i)
    {
        const bool acceso = i < meter;
        const juce::Colour colore = i >= 11 ? ledRosso : i >= 8 ? ledAmbra : ledVerde;
        g.setColour (acceso ? colore : ledSpento);
        g.fillRect (area.getX() + i * passo, area.getY(), passo - 1, area.getHeight());
    }
    if (overload)
    {
        g.setColour (ledRosso);
        g.fillRect (area.getRight() - 3, area.getY() - 2, 3, area.getHeight() + 4);
    }
}
} // namespace

juce::Image renderMixerScreen (const mcu::Mixer& mixer,
                               const juce::String& profile,
                               const juce::String& notice,
                               juce::Typeface::Ptr font)
{
    juce::Image image (juce::Image::RGB, larghezza, altezza, true);
    juce::Graphics g (image);

    g.fillAll (fondo);

    // ---------------------------------------------------------------- testata
    auto header = juce::Rectangle<int> (0, 0, larghezza, testata);
    {
        auto chip = header.reduced (6, 5).removeFromLeft (108);
        g.setColour (stampa);
        g.fillRect (chip);
        g.setColour (juce::Colour (0xff0b0b0c));
        g.setFont (withFont (font, 16.0f));
        g.drawText ("BEYOND26", chip, juce::Justification::centred, false);

        g.setColour (stampaGiu);
        g.setFont (withFont (font, 15.0f));
        g.drawText (profile, header.withTrimmedLeft (124).removeFromLeft (160),
                    juce::Justification::centredLeft, false);

        const juce::String tempo = juce::String (mixer.timeCode()).trim();
        g.setColour (stampa);
        g.setFont (withFont (font, 20.0f));
        g.drawText (tempo, header.withTrimmedRight (8), juce::Justification::centredRight, false);

        if (notice.isNotEmpty())
        {
            g.setColour (celeste);
            g.setFont (withFont (font, 14.0f));
            g.drawText (notice, header.withTrimmedLeft (290).withTrimmedRight (240),
                        juce::Justification::centred, false);
        }
    }

    g.setColour (juce::Colours::black);
    g.fillRect (0, testata, larghezza, 1);
    g.setColour (incisione);
    g.fillRect (0, testata + 1, larghezza, 1);

    // ---------------------------------------------------------------- colonne
    const auto strips = mixer.strips();
    const int passo = larghezza / colonne;

    for (int i = 0; i < colonne; ++i)
    {
        const mcu::Strip& s = strips[static_cast<std::size_t> (i)];
        auto area = juce::Rectangle<int> (i * passo, testata + 3, passo, altezza - testata - 5);

        if (i > 0)
        {
            g.setColour (juce::Colours::black);
            g.fillRect (area.getX() - 1, area.getY(), 1, area.getHeight());
            g.setColour (incisione);
            g.fillRect (area.getX(), area.getY(), 1, area.getHeight());
        }

        area = area.reduced (6, 0);

        const juce::String nome = pulita (s.name);
        const juce::String valore = pulita (s.value);
        const bool viva = nome.isNotEmpty() || valore.isNotEmpty();

        // il filetto del colore della traccia
        g.setColour (viva ? coloreStriscia (s.colour) : ledSpento);
        g.fillRect (area.getX(), area.getY() + 1, area.getWidth(), 2);

        auto riga = area.withTrimmedTop (5);

        g.setColour (viva ? stampa : juce::Colour (0xff3a3c40));
        g.setFont (withFont (font, 22.0f));
        g.drawFittedText (viva ? nome : "--", riga.removeFromTop (24),
                          juce::Justification::centredLeft, 1, 0.8f);

        g.setColour (stampaGiu);
        g.setFont (withFont (font, 17.0f));
        g.drawFittedText (valore, riga.removeFromTop (19),
                          juce::Justification::centredLeft, 1, 0.8f);

        anello (g, riga.removeFromTop (14), s.ringMode, s.ringValue, s.ringCentre);
        riga.removeFromTop (3);
        livello (g, riga.removeFromTop (7), s.meter, s.overload);
        riga.removeFromTop (3);

        // Le tre spie strette stanno in fila, a SEL resta il posto che avanza:
        // e' la scritta piu' lunga e va letta tutta.
        auto spie = riga.removeFromTop (13);
        const int stretta = 22;
        spia (g, spie.removeFromLeft (stretta), s.rec,    ledRosso, "R", font);
        spia (g, spie.removeFromLeft (stretta), s.solo,   ledAmbra, "S", font);
        spia (g, spie.removeFromLeft (stretta), s.mute,   ledBlu,   "M", font);
        spia (g, spie,                          s.select, celeste,  "SEL", font);
    }

    return image;
}
} // namespace beyond26
