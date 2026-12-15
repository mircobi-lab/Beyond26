#pragma once

// Il display del Push 2 come pannello del mixer: 960x160, otto strisce.
//
// Sopra c'e' la fascia con il nome, il profilo e il tempo che manda il
// programma; sotto, una colonna per ogni striscia con il nome della traccia,
// il valore del rotativo, l'anello, il livello e le quattro spie.

#include "mcu/Mixer.h"

#include <juce_graphics/juce_graphics.h>

namespace beyond26
{
juce::Image renderMixerScreen (const mcu::Mixer& mixer,
                               const juce::String& profile,
                               const juce::String& notice,
                               juce::Typeface::Ptr font);
} // namespace beyond26
