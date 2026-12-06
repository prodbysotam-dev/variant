#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// Lecture / écriture audio par Windows (Media Foundation) : lit les m4a / mp3 / aac téléchargés,
// écrit des MP3 sans rien installer. Isolé dans MediaConvert.cpp (en-têtes Windows).
namespace mediaconv
{
    // décode n'importe quel fichier que Windows sait lire ; false + err si échec
    bool decode (const juce::File& in, juce::AudioBuffer<float>& out, double& rate, juce::String& err);
    // encode en MP3 (kbps = 128..320) ; false + err si échec (ex. pas d'encodeur sur ce Windows)
    bool writeMp3 (const juce::File& out, const juce::AudioBuffer<float>& b, double rate, int kbps, juce::String& err);
}
