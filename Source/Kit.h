#pragma once
// Drum kits: the five built in, or any folder of sounds. And the voices that play them.
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include "Groove.h"

namespace tc
{
struct Sample { juce::AudioBuffer<float> audio; double rate = 44100; };
struct Kit
{
    juce::String name;
    // [lane][layer][take]; layer 0 is the softest
    std::array<std::vector<std::vector<std::shared_ptr<const Sample>>>, numLanes> drums;
};

// which drum a file is, from its name; -1 if there is no telling
inline int laneForName (const juce::String& fileName)
{
    const auto n = " " + fileName.toLowerCase().replaceCharacters ("_-.", "   ") + " ";
    auto has = [&n] (std::initializer_list<const char*> words) { for (auto* w : words) if (n.contains (w)) return true; return false; };
    if (has ({ "cowbell", "clave", "block" })) return cowbell;
    if (has ({ "shaker", "tamb", "maraca", "cabasa" })) return shaker;
    if (has ({ "side", "rim", "xstick", "cross" })) return sideStick;
    if (has ({ "hat", "hh" })) return has ({ "pedal", "foot" }) ? pedalHat : has ({ "open", " oh", "ohh" }) ? openHat : closedHat;
    if (has ({ "tom" })) return has ({ "low", "floor", "mid", " lo" }) ? lowTom : highTom;
    if (has ({ "ride" })) return ride;
    if (has ({ "crash", "cymbal", "splash", "china" })) return crash;
    if (has ({ "kick", "bass drum", "bassdrum", " bd" })) return kick;
    if (has ({ "snare", "clap", " sd", " sn" })) return snare;
    return -1;
}

struct KitLoader
{
    KitLoader() { formats.registerBasicFormats(); }

    std::shared_ptr<const Sample> read (std::unique_ptr<juce::InputStream> in)
    {
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (std::move (in)));
        if (r == nullptr || r->lengthInSamples <= 0 || r->sampleRate <= 0) return {};
        auto s = std::make_shared<Sample>(); s->rate = r->sampleRate;
        const int n = (int) juce::jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * 12));      // a drum hit, not a song
        s->audio.setSize (2, n + 4); s->audio.clear();                                                 // room to look ahead of the last sample
        r->read (&s->audio, 0, n, 0, true, true);
        if (r->numChannels == 1) s->audio.copyFrom (1, 0, s->audio, 0, 0, n);
        return s;
    }

    // "Kick 2b" is layer 2, take b. A name without a number is layer 1.
    static void place (Kit& kit, int lane, const juce::String& name, std::shared_ptr<const Sample> s)
    {
        if (lane < 0 || s == nullptr) return;
        auto t = name.trim(); if (t.length() > 1 && juce::CharacterFunctions::isLetter (t.getLastCharacter()) && juce::CharacterFunctions::isDigit (t[t.length() - 2])) t = t.dropLastCharacters (1);
        const int layer = juce::jlimit (1, 32, t.getTrailingIntValue()) - 1;
        auto& d = kit.drums[(size_t) lane]; if ((int) d.size() <= layer) d.resize ((size_t) layer + 1);
        d[(size_t) layer].push_back (std::move (s));
    }
    static void tidy (Kit& kit)
    {
        for (auto& d : kit.drums) d.erase (std::remove_if (d.begin(), d.end(), [] (auto& l) { return l.empty(); }), d.end());
    }

    std::shared_ptr<Kit> builtIn (const juce::String& name);          // in PluginProcessor.cpp, next to the sounds themselves

    std::shared_ptr<Kit> folder (const juce::File& dir)
    {
        auto k = std::make_shared<Kit>(); k->name = dir.getFileName();
        auto files = dir.findChildFiles (juce::File::findFiles, true, formats.getWildcardForAllFormats());
        std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
        if (files.size() > 400) files.resize (400);
        for (auto& f : files) if (const int l = laneForName (f.getFileNameWithoutExtension()); l >= 0) place (*k, l, f.getFileNameWithoutExtension(), read (f.createInputStream()));
        tidy (*k);
        return k;
    }
    juce::AudioFormatManager formats;
};

struct LaneKnobs { float gain = 1; bool on = true; };

class Voices
{
public:
    void prepare (double sampleRate) { rate = sampleRate; stop(); }
    void stop() { for (auto& v : voices) v.s = nullptr; }

    void hush (int lane) { for (auto& v : voices) if (v.s != nullptr && v.lane == lane) v.stopAt (0, rate, 0.02); }      // muted while it rings

    // damp: 0 lets the drums ring, 1 stops them short. tune: semitones
    void hit (const Kit& kit, int lane, int vel, float gain, float tune, int offset)
    {
        const auto& d = kit.drums[(size_t) lane]; if (d.empty() || vel <= 0) return;
        const float v = (float) vel / 127.0f;
        const int layer = juce::jlimit (0, (int) d.size() - 1, (int) (v * (float) d.size() * 0.999f));
        const auto& takes = d[(size_t) layer];
        auto& turn = turns[(size_t) lane]; turn = (turn + 1) % 64;
        const Sample* s = takes[(size_t) turn % takes.size()].get();

        if (lane == closedHat || lane == pedalHat || lane == openHat) for (auto& o : voices) if (o.s != nullptr && o.lane == openHat) o.stopAt (offset, rate, 0.02);
        int ringing = 0; Voice* free = nullptr; Voice* oldest = nullptr; Voice* oldestHere = nullptr;
        for (auto& o : voices)
        {
            if (o.s == nullptr) { if (free == nullptr) free = &o; continue; }
            if (oldest == nullptr || o.born < oldest->born) oldest = &o;
            if (o.lane == lane && o.fadeStep == 0) { ++ringing; if (oldestHere == nullptr || o.born < oldestHere->born) oldestHere = &o; }
        }
        if (ringing >= 6) oldestHere->stopAt (offset, rate, 0.03);
        auto& n = free != nullptr ? *free : *oldest;
        n = {}; n.s = s; n.lane = lane; n.born = ++clock; n.wait = offset;
        n.step = s->rate / rate * std::pow (2.0, tune / 12.0); n.gain = std::pow (v, 1.55f) * gain;
    }

    void render (float* l, float* r, int num, float damp)
    {
        const float hold = damp > 0.001f ? (float) std::exp (-1.0 / (rate * (0.02 + 0.6 * std::pow (1.0 - damp, 2.0)))) : 1.0f;
        for (auto& v : voices)
        {
            if (v.s == nullptr) continue;
            const float *a = v.s->audio.getReadPointer (0), *b = v.s->audio.getReadPointer (1); const int last = v.s->audio.getNumSamples() - 3;
            for (int i = v.wait; i < num; ++i)
            {
                const int k = (int) v.pos; if (k >= last) { v.s = nullptr; break; }
                if (v.fadeStep > 0 && i >= v.fadeFrom) { v.fade -= v.fadeStep; if (v.fade <= 0) { v.s = nullptr; break; } }
                const float f = (float) (v.pos - k), g = v.gain * v.env * v.fade;
                l[i] += cubic (a, k, f) * g; r[i] += cubic (b, k, f) * g;
                v.pos += v.step; v.env *= hold;
            }
            v.wait = 0; v.fadeFrom = 0;
            if (v.env < 0.0001f) v.s = nullptr;
        }
    }

private:
    struct Voice
    {
        const Sample* s = nullptr; int lane = 0, wait = 0, fadeFrom = 0; double pos = 0, step = 1; float gain = 1, env = 1, fade = 1, fadeStep = 0; juce::int64 born = 0;
        void stopAt (int offset, double rate, double seconds) { if (fadeStep == 0) { fadeFrom = offset; fadeStep = (float) (1.0 / (rate * seconds)); } }
    };
    static float cubic (const float* x, int k, float f)
    {
        const float m = k > 0 ? x[k - 1] : 0.0f, a = x[k], b = x[k + 1], c = x[k + 2];
        return a + 0.5f * f * (b - m + f * (2 * m - 5 * a + 4 * b - c + f * (3 * (a - b) + c - m)));
    }
    std::array<Voice, 64> voices; std::array<int, numLanes> turns {}; juce::int64 clock = 0; double rate = 48000;
};
}
