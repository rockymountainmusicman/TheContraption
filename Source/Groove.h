#pragma once
// Grooves: what a pattern is, how it is played with swing and feel, and MIDI files in and out. The built-in player and the files you
// drag out go through the same play(), so what you hear is what lands in your DAW.
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace tc
{
enum Lane { kick, snare, sideStick, closedHat, pedalHat, openHat, ride, crash, highTom, lowTom, shaker, cowbell, numLanes };
struct LaneInfo { const char* name; char code; int note; };
inline constexpr LaneInfo lanes[numLanes] = {
    { "Kick", 'K', 36 }, { "Snare", 'S', 38 }, { "Side Stick", 'R', 37 }, { "Closed Hat", 'H', 42 }, { "Pedal Hat", 'P', 44 }, { "Open Hat", 'O', 46 },
    { "Ride", 'Y', 51 }, { "Crash", 'C', 49 }, { "High Tom", 'T', 50 }, { "Low Tom", 'L', 43 }, { "Shaker", 'A', 70 }, { "Cowbell", 'B', 56 } };

// every General MIDI drum lands on the nearest drum we have; -1 for notes that are not drums
inline int laneForNote (int n)
{
    switch (n)
    {
        case 35: case 36: return kick;
        case 38: case 39: case 40: return snare;
        case 37: return sideStick;
        case 42: return closedHat;
        case 44: return pedalHat;
        case 46: return openHat;
        case 51: case 53: case 59: return ride;
        case 49: case 52: case 55: case 57: return crash;
        case 47: case 48: case 50: case 60: case 62: return highTom;
        case 41: case 43: case 45: case 61: case 63: case 64: return lowTom;
        case 54: case 69: case 70: case 82: return shaker;
        case 56: case 75: case 76: case 77: return cowbell;
        default: return -1;
    }
}

struct Hit { int step = 0, lane = 0, vel = 100; float late = 0; };     // late: in steps, for files that were played by hand

struct Part
{
    juce::String name;
    int bars = 1, steps = 16, group = 4;                               // steps in a bar, and how many make a beat
    double beats = 4;                                                  // quarter notes in a bar
    std::vector<Hit> hits;
    bool isFill() const { return bars == 1 && name.startsWithIgnoreCase ("Fill"); }
    double length() const { return bars * beats; }
    int find (int step, int lane) const { for (size_t i = 0; i < hits.size(); ++i) if (hits[i].step == step && hits[i].lane == lane) return (int) i; return -1; }

    juce::String toString() const
    {
        juce::String s; s << name.replaceCharacters ("|\n", "  ") << "|" << bars << "|" << steps << "|" << group << "|" << beats << "|";
        for (auto& h : hits) s << h.step << "," << h.lane << "," << h.vel << (std::abs (h.late) > 0.001f ? "," + juce::String (h.late, 3) : juce::String()) << " ";
        return s.trimEnd();
    }
    static bool fromString (const juce::String& s, Part& p)
    {
        const auto f = juce::StringArray::fromTokens (s, "|", "");
        if (f.size() < 6) return false;
        p = {}; p.name = f[0]; p.bars = juce::jlimit (1, 64, f[1].getIntValue()); p.steps = juce::jlimit (1, 32, f[2].getIntValue());
        p.group = juce::jlimit (1, 8, f[3].getIntValue()); p.beats = juce::jlimit (0.5, 16.0, f[4].getDoubleValue());
        for (auto& t : juce::StringArray::fromTokens (f[5], " ", ""))
        {
            const auto v = juce::StringArray::fromTokens (t, ",", ""); if (v.size() < 3) continue;
            Hit h { v[0].getIntValue(), v[1].getIntValue(), juce::jlimit (1, 127, v[2].getIntValue()), juce::jlimit (-1.0f, 1.0f, v[3].getFloatValue()) };
            if (h.step >= 0 && h.step < p.bars * p.steps && h.lane >= 0 && h.lane < numLanes) p.hits.push_back (h);
        }
        return true;
    }
};

struct Style { juce::String name, words; double bpm = 120; bool swing16 = false; float swing = 0; std::vector<Part> parts; };

struct Playing { float swing = 0, feel = 0.35f, energy = 0.5f; double bpm = 120; bool swing16 = false; };   // the knobs, 0 to 1
struct Note { double beat; int lane, vel; };

inline float chance (int a, int b, int c)       // the same three numbers always give the same answer, -1 to 1
{
    auto h = (juce::uint32) (a * 73856093) ^ (juce::uint32) (b * 19349663) ^ (juce::uint32) (c * 83492791);
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; h *= 0x27d4eb2du; h ^= h >> 13;
    return (float) (h & 0xffffff) / 8388607.5f - 1.0f;
}

inline double swung (double beat, const Playing& k)
{
    const double unit = k.swing16 ? 0.5 : 1.0, whole = std::floor (beat / unit) * unit, f = (beat - whole) / unit;
    const double s = 0.5 + juce::jlimit (0.0f, 1.0f, k.swing) * (1.0 / 6.0);      // all the way up is a full triplet shuffle
    return whole + unit * (f < 0.5 ? f * 2 * s : s + (f - 0.5) * 2 * (1 - s));
}

// one bar range of a part, as notes starting at beat "at"
inline void play (const Part& p, int firstBar, int numBars, double at, int barInSong, const Playing& k, std::vector<Note>& out)
{
    const double stepBeats = p.beats / p.steps;
    for (auto& h : p.hits)
    {
        const int bar = h.step / p.steps - firstBar;
        if (bar < 0 || bar >= numBars) continue;
        double b = (h.step - firstBar * p.steps + h.late) * stepBeats;
        if (p.steps % 4 == 0 && p.group == 4) b = swung (b, k);          // a triplet grid swings already
        // people are steadier on the kick and the snare than between them
        const float ms = (h.lane == kick || h.lane == snare ? 7.0f : 10.0f) * k.feel * (chance (h.step, h.lane, barInSong * 7 + 1) + chance (h.step, h.lane, barInSong * 7 + 2)) * 0.8f;
        b += ms * 0.001 * k.bpm / 60.0;
        const float v = (float) h.vel * (0.55f + 0.9f * k.energy) * (1.0f + 0.16f * k.feel * chance (h.step, h.lane, barInSong * 7 + 3));
        out.push_back ({ juce::jmax (at, at + b), h.lane, juce::jlimit (1, 127, juce::roundToInt (v)) });
    }
}

struct Slot { int part = 0, times = 1; };

// The song: a fill takes the place of the last bar before it, as a drummer would do. Returns the length in beats.
inline double playSong (const std::vector<Part>& parts, const std::vector<Slot>& song, const Playing& k, std::vector<Note>& out)
{
    double at = 0; int barNo = 0;
    for (size_t i = 0; i < song.size(); ++i)
    {
        if (! juce::isPositiveAndBelow (song[i].part, (int) parts.size())) continue;
        const auto& p = parts[(size_t) song[i].part];
        const bool fillNext = i + 1 < song.size() && juce::isPositiveAndBelow (song[i + 1].part, (int) parts.size()) && parts[(size_t) song[i + 1].part].isFill() && ! p.isFill();
        for (int t = 0; t < juce::jmax (1, song[i].times); ++t)
        {
            const bool cut = fillNext && t == song[i].times - 1 && p.bars * song[i].times > 1;
            const int n = p.bars - (cut ? 1 : 0);
            play (p, 0, n, at, barNo, k, out);
            at += n * p.beats; barNo += n;
        }
    }
    std::stable_sort (out.begin(), out.end(), [] (const Note& a, const Note& b) { return a.beat < b.beat; });
    return at;
}

// ------------------------------------------------------------------------------------------------------------ MIDI files
inline bool writeMidi (const juce::File& file, const juce::String& name, const std::vector<Note>& notes, double length, double beatsPerBar, bool eighths, double bpm)
{
    constexpr int ppq = 960;
    juce::MidiMessageSequence s;
    s.addEvent (juce::MidiMessage::textMetaEvent (3, name), 0);
    s.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)), 0);
    s.addEvent (eighths ? juce::MidiMessage::timeSignatureMetaEvent (juce::roundToInt (beatsPerBar * 2), 8) : juce::MidiMessage::timeSignatureMetaEvent (juce::roundToInt (beatsPerBar), 4), 0);
    const double end = std::round (length * ppq);
    for (auto& n : notes)
    {
        const double on = juce::jlimit (0.0, end - 1, std::round (n.beat * ppq)), off = juce::jmin (end, on + ppq / 8);
        s.addEvent (juce::MidiMessage::noteOn (10, lanes[n.lane].note, (juce::uint8) n.vel), on);
        s.addEvent (juce::MidiMessage::noteOff (10, lanes[n.lane].note), off);
    }
    // two hits of one drum closer than a note's length: end the first where the second starts
    s.sort(); s.updateMatchedPairs();
    s.addEvent (juce::MidiMessage::endOfTrack(), end);
    juce::MidiFile f; f.setTicksPerQuarterNote (ppq); f.addTrack (s);
    file.getParentDirectory().createDirectory(); file.deleteFile();
    juce::FileOutputStream o (file);
    return o.openedOk() && f.writeTo (o, 0);
}

// Reads the drums of a MIDI file, all tracks together. The grid that fits best is chosen, and each hit keeps the time it was played.
inline bool readMidi (const juce::File& file, Part& p, double* tempo = nullptr)
{
    juce::FileInputStream in (file); juce::MidiFile f;
    if (! in.openedOk() || ! f.readFrom (in) || f.getTimeFormat() <= 0) return false;
    const double ppq = f.getTimeFormat();
    struct Raw { double beat; int lane, vel; }; std::vector<Raw> raw, onTen;
    double end = 0; int num = 4, den = 4; bool haveTempo = false;
    for (int t = 0; t < f.getNumTracks(); ++t)
        for (auto* e : *f.getTrack (t))
        {
            const auto& m = e->message; const double b = m.getTimeStamp() / ppq;
            if (m.isTimeSignatureMetaEvent() && b < 0.01) m.getTimeSignatureInfo (num, den);
            if (m.isTempoMetaEvent() && ! haveTempo) { haveTempo = true; if (tempo != nullptr) *tempo = 60.0 / m.getTempoSecondsPerQuarterNote(); }
            if (m.isEndOfTrackMetaEvent()) end = juce::jmax (end, b);
            if (! m.isNoteOn()) continue;
            if (const int l = laneForNote (m.getNoteNumber()); l >= 0) { raw.push_back ({ b, l, m.getVelocity() }); if (m.getChannel() == 10) onTen.push_back (raw.back()); }
        }
    if (! onTen.empty()) raw = onTen;                                   // a whole song: only its drum channel
    if (raw.empty()) return false;
    p = {}; p.name = file.getFileNameWithoutExtension();
    p.beats = juce::jlimit (0.5, 16.0, num * 4.0 / juce::jmax (1, den));
    double last = 0; for (auto& r : raw) last = juce::jmax (last, r.beat);
    p.bars = juce::jlimit (1, 64, (int) std::ceil (juce::jmax (last + 0.05, end - 0.05) / p.beats));
    auto off = [&raw] (double perBeat) { double e = 0; for (auto& r : raw) e += std::abs (r.beat * perBeat - std::round (r.beat * perBeat)) / perBeat; return e; };
    const bool triplets = den == 4 && off (3) < off (4) * 0.7;
    p.group = triplets ? 3 : (den == 8 && num % 3 == 0) ? 6 : 4;
    p.steps = juce::jlimit (1, 32, juce::roundToInt (p.beats * (triplets ? 3 : 4)));
    const double perStep = p.beats / p.steps;
    for (auto& r : raw)
    {
        int s = juce::roundToInt (r.beat / perStep); float late = (float) (r.beat / perStep - s);
        if (s >= p.bars * p.steps) { if (r.beat >= p.length()) continue; s = p.bars * p.steps - 1; late = juce::jmin (0.99f, (float) (r.beat / perStep - s)); }
        if (const int i = p.find (s, r.lane); i >= 0) { p.hits[(size_t) i].vel = juce::jmax (p.hits[(size_t) i].vel, r.vel); continue; }
        p.hits.push_back ({ s, r.lane, juce::jmax (1, r.vel), std::abs (late) < 0.01f ? 0.0f : late });
    }
    return true;
}
}
