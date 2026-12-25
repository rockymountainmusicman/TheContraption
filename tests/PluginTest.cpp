// Checks the patterns, the MIDI files, the kits, playing with a DAW and sessions, and draws the panel to PNG.   PluginTest <folder>, or no folder to skip the drawing
#include "PluginEditor.h"
#include <cstdio>
#include <set>

using namespace tc;
using CP = ContraptionProcessor;
static int fails = 0;
#define CHECK(c, m) do { if (! (c)) { std::printf ("FAIL: %s\n", juce::String (m).toRawUTF8()); ++fails; } } while (0)

struct Host : juce::AudioPlayHead      // a DAW's transport
{
    double ppq = 0, bpm = 100; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setIsPlaying (playing); return i; }
};

static juce::AudioBuffer<float> run (CP& p, double seconds, Host* host = nullptr, const juce::MidiMessageSequence* notes = nullptr, double bpm = 0, int block = 441)
{
    juce::AudioBuffer<float> all (2, (int) (seconds * 44100) / block * block), b (2, block); int next = 0;
    for (int at = 0; at < all.getNumSamples(); at += block)
    {
        juce::MidiBuffer midi;
        while (notes != nullptr && next < notes->getNumEvents()) { const auto& m = notes->getEventPointer (next)->message; const int s = (int) (m.getTimeStamp() / 960 * 60 / bpm * 44100); if (s >= at + block) break; if (m.isNoteOn()) midi.addEvent (m, s - at); ++next; }
        p.processBlock (b, midi); for (int c = 0; c < 2; ++c) all.copyFrom (c, at, b, c, 0, block);
        if (host != nullptr && host->playing) host->ppq += block / 44100.0 * host->bpm / 60;
    }
    return all;
}
static void ready (CP& p) { p.setPlayConfigDetails (0, 2, 44100, 512); p.prepareToPlay (44100, 512); }
static float db (float x) { return juce::Decibels::gainToDecibels (x); }
static void save (const juce::AudioBuffer<float>& a, const juce::File& f)
{
    f.deleteFile(); std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::FileOutputStream> (f); juce::WavAudioFormat w;
    if (auto r = w.createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (44100).withNumChannels (2).withBitsPerSample (16))) r->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File(); if (argc > 1) dir.createDirectory();
    const auto tmp = juce::File::createTempFile ("contraption"); tmp.createDirectory();

    std::set<juce::String> bars; int written = 0;
    for (int i = 0; i < numStyles; ++i)
    {
        bool good = true; const auto s = makeStyle (i, &good); CHECK (good, s.name + " is written correctly"); CHECK (s.parts.size() == 7, s.name + " has seven parts");
        for (auto& p : s.parts)
        {
            std::set<std::pair<int, int>> seen; for (auto& h : p.hits) CHECK (seen.insert ({ h.step, h.lane }).second, s.name + " " + p.name + " has a drum twice at once");
            bars.insert (p.toString()); ++written;
            Part q; CHECK (Part::fromString (p.toString(), q) && q.toString() == p.toString(), "a part survives as text");
            // out to a MIDI file and in again, without feel: the same pattern
            std::vector<Note> n; Playing k; k.feel = 0; k.bpm = s.bpm; play (p, 0, p.bars, 0, 0, k, n); const auto f = tmp.getChildFile (p.name + ".mid");
            double bpm = 0; CHECK (writeMidi (f, p.name, n, p.length(), p.beats, p.group == 6, s.bpm) && readMidi (f, q, &bpm), "MIDI file");
            CHECK (std::abs (bpm - s.bpm) < 0.01, "the tempo is in the file"); CHECK (q.bars == p.bars && juce::approximatelyEqual (q.beats, p.beats), s.name + " " + p.name + ": bars");
            CHECK (q.steps == p.steps, s.name + " " + p.name + ": grid");
            auto a = p.hits, b = q.hits; auto by = [] (const Hit& x, const Hit& y) { return std::pair (x.step, x.lane) < std::pair (y.step, y.lane); }; std::sort (a.begin(), a.end(), by); std::sort (b.begin(), b.end(), by);
            CHECK (a.size() == b.size() && std::equal (a.begin(), a.end(), b.begin(), [] (const Hit& x, const Hit& y) { return x.step == y.step && x.lane == y.lane && std::abs (x.vel - y.vel) <= 1; }), s.name + " " + p.name + " comes back the same");
        }
    }
    std::printf ("%d parts, %d of them different\n", written, (int) bars.size());

    {   // everything built in, copied to a folder, and read back as if it were the user's own
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); const auto where = tmp.getChildFile ("home"); CHECK (CP::fillFolders (where), "the folders are filled");
        std::printf ("Folders filled in %.0f ms: %d MIDI files, %d sounds, %.1f MB\n", juce::Time::getMillisecondCounterHiRes() - t0, where.findChildFiles (2, true, "*.mid").size(), where.findChildFiles (2, true, "*.wav").size(), [&] { double b = 0; for (auto& f : where.findChildFiles (2, true)) b += (double) f.getSize(); return b / 1e6; }());
        CHECK (where.findChildFiles (2, true, "*.mid").size() == numStyles * 7, "all the MIDI files are there");
        CP p; CHECK (p.loadStyle (where.getChildFile ("MIDI Patterns/Blues Shuffle")), "a folder of MIDI files loads"); CHECK (p.getStyle().parts.size() == 7 && p.getStyle().parts[1].group == 3 && std::abs (p.get ("tempo") - 118) < 0.5f, "as a shuffle, at its tempo");
        KitLoader l; const auto k = l.folder (where.getChildFile ("Sounds/The Studio")); const auto b = l.builtIn ("The Studio");
        for (size_t i = 0; i < numLanes; ++i) { CHECK (k->drums[i].size() == b->drums[i].size() && ! b->drums[i].empty(), juce::String (lanes[i].name) + " from a folder"); }
        CHECK (! p.loadStyle (where.getChildFile ("Sounds")), "a folder without MIDI files is refused");
        for (auto& [n, w] : { std::pair<const char*, int> { "BD_01", kick }, { "My Snare", snare }, { "hh_open", openHat }, { "Hi-Hat closed", closedHat }, { "Floor Tom", lowTom }, { "Rack tom 1", highTom }, { "rimshot", sideStick }, { "Crash 16", crash }, { "vocal", -1 } }) CHECK (laneForName (n) == w, juce::String ("the name ") + n);
    }
    for (auto& kit : CP::builtInKits())      // how loud each drum is, hit hard
    {
        CP p; p.loadKit (kit); ready (p); juce::String line = kit.paddedRight (' ', 14);
        for (int l = 0; l < numLanes; ++l) { p.tap (l, 120); const auto a = run (p, 1.0); const float m = a.getMagnitude (0, a.getNumSamples()); CHECK (m > 0.01f && m < 0.95f, kit + " " + lanes[l].name); line << juce::String (db (m), 1).paddedLeft (' ', 7); run (p, 4.5); }
        std::printf ("%s\n", line.toRawUTF8());
    }
    {   // what you hear is what you drag: the song played inside, and its MIDI file played back by a DAW, sound the same
        CP a, b; a.loadStyle (9); b.loadStyle (0); ready (a); ready (b);
        const auto f = a.writeSong (tmp); juce::MidiFile m; juce::FileInputStream in (f); CHECK (m.readFrom (in), "the song file reads"); double len = m.getLastTimestamp() / 960;
        a.startPlaying (CP::playSong); const auto x = run (a, 20), y = run (b, 20, nullptr, m.getTrack (0), 98);
        double xy = 0, xx = 0, yy = 0; for (int i = 0; i + 441 <= x.getNumSamples(); i += 441) { const double u = x.getRMSLevel (0, i, 441), v = y.getRMSLevel (0, i, 441); xy += u * v; xx += u * u; yy += v * v; }
        std::printf ("Song: %.0f beats. Inside against its MIDI file: %.4f alike\n", len, xy / std::sqrt (xx * yy)); CHECK (xy / std::sqrt (xx * yy) > 0.995, "heard and dragged are the same");
    }
    {   // with a DAW: locked to its bars, silent when it stops, and out of the way when the track plays the notes
        CP p; ready (p); Host h; p.setPlayHead (&h); h.ppq = 8; h.bpm = 100; p.loadStyle (0); p.set ("feel", 0); p.choosePart (4);
        p.startPlaying (CP::playPart); run (p, 1.0, &h); CHECK (std::abs (p.position.load() - std::fmod (h.ppq, 4.0)) < 0.05, "follows the DAW's bars");
        CHECK (std::abs (p.tempo() - 100) < 0.01, "takes the DAW's tempo");
        juce::MidiMessageSequence s; s.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 100), 0); run (p, 0.1, &h, &s, 100); CHECK (p.mode.load() == CP::stopped && p.fromDaw.load(), "steps aside for the DAW's own notes");
        p.startPlaying (CP::playPart); h.playing = false; run (p, 0.1, &h); CHECK (p.mode.load() == CP::playPart || p.mode.load() == CP::stopped, "stop"); p.stopPlaying(); run (p, 6, &h);
        CHECK (run (p, 0.5, &h).getMagnitude (0, 20000) < 1e-5f, "silence afterwards"); p.setPlayHead (nullptr);
    }
    {   // each drum has its own tuning, on top of the whole kit's
        auto pitch = [] (float whole, float own, float other)      // of The Machine's bass drum, which is a plain tone: how often it crosses zero as it rings
        {
            CP p; p.loadKit ("The Machine"); ready (p); p.set ("tune", whole); p.set ("tune_K", own); p.set ("tune_S", other); p.tap (kick, 110); const auto a = run (p, 0.4); int n = 0, first = -1, last = 0;
            for (int i = 4411; i < a.getNumSamples(); ++i) if (a.getSample (0, i - 1) < 0 && a.getSample (0, i) >= 0) { if (first < 0) first = i; else ++n; last = i; }
            return n > 0 ? (double) n / (last - first) * 44100 : 0.0;
        };
        const double as = pitch (0, 0, 0), up = pitch (0, 12, 0), down = pitch (0, -5, 0), both = pitch (5, 7, 0), other = pitch (0, 0, 12);
        std::printf ("Bass drum %.1f Hz, an octave up %.1f, a fourth down %.1f\n", as, up, down);
        CHECK (as > 20 && up / as > 1.8 && up / as < 2.2 && down / as > 0.68 && down / as < 0.82, "a drum's own tuning"); CHECK (std::abs (both - up) < 0.5, "adds to the kit's"); CHECK (std::abs (other - as) < 0.01, "and leaves the other drums alone");
    }
    {   // solo and mute
        CP p; ready (p); auto loud = [&] (int lane) { p.tap (lane, 110); const float m = run (p, 0.3).getMagnitude (0, 13000); p.stopPlaying(); run (p, 5); return m > 0.01f; };
        CHECK (loud (kick) && loud (snare), "all on at first"); p.set ("mute_K", 1); CHECK (! loud (kick) && loud (snare), "mute"); p.set ("mute_K", 0);
        p.set ("solo_S", 1); CHECK (! loud (kick) && loud (snare) && ! loud (ride), "solo"); p.set ("solo_K", 1); CHECK (loud (kick) && loud (snare) && ! loud (ride), "two soloed"); p.set ("mute_S", 1); CHECK (loud (kick) && ! loud (snare), "a muted drum stays quiet when it is soloed");
        p.set ("mute_S", 0); p.set ("solo_S", 0); p.set ("solo_K", 0); CHECK (loud (kick) && loud (snare) && loud (ride), "and all back");
        {   // a bounce of the DAW's track with the kick soloed is the kick's own notes and nothing else, to the last sample
            juce::MidiMessageSequence all, kicks;
            for (int i = 0; i < 16; ++i) for (int note : { 36, 38, 42 }) if (note == 42 || (i % 4 == (note == 36 ? 0 : 2))) { const auto m = juce::MidiMessage::noteOn (10, note, (juce::uint8) (70 + i * 3)); all.addEvent (m, i * 480); if (note == 36) kicks.addEvent (m, i * 480); }
            CP a, b; for (auto* c : { &a, &b }) { c->setNonRealtime (true); ready (*c); } a.set ("solo_K", 1); const auto x = run (a, 6, nullptr, &all, 100), y = run (b, 6, nullptr, &kicks, 100);
            float most = 0; for (int i = 0; i < x.getNumSamples(); ++i) most = juce::jmax (most, std::abs (x.getSample (0, i) - y.getSample (0, i)), std::abs (x.getSample (1, i) - y.getSample (1, i)));
            CHECK (x.getMagnitude (0, x.getNumSamples()) > 0.05f && most < 1e-6f, "a soloed kick bounces alone");
        }
        p.tap (crash, 120); run (p, 0.3); p.set ("solo_K", 1); run (p, 0.05); CHECK (run (p, 0.3).getMagnitude (0, 13000) < 1e-5f, "a ringing cymbal stops when another drum is soloed");
    }
    {   // sessions
        CP a; a.loadStyle (12); a.choosePart (2); a.cycleHit (5, cowbell, 77); a.song = { { 1, 4 }, { 4, 1 }, { 2, 2 } }; a.songChanged(); a.set ("level_S", -9); a.set ("tune_T", -3.5f); a.set ("solo_K", 1); a.set ("mute_H", 1); a.set ("tempo", 77); a.loadKit ("The Wireless");
        juce::MemoryBlock s; a.getStateInformation (s); CP b; b.setStateInformation (s.getData(), (int) s.getSize());
        CHECK (b.getStyle().name == "Folk Ballad" && b.getPart() == 2 && b.kitName() == "The Wireless" && std::abs (b.get ("tempo") - 77) < 0.1f && std::abs (b.get ("level_S") + 9) < 0.1f && b.get ("mute_H") > 0.5f && b.get ("solo_K") > 0.5f && b.get ("solo_S") < 0.5f && std::abs (b.get ("tune_T") + 3.5f) < 0.05f, "a session comes back");
        CHECK (b.song.size() == 3 && b.song[0].times == 4 && b.getStyle().parts[2].find (5, cowbell) >= 0, "with its song and its own notes"); juce::MemoryBlock t; b.getStateInformation (t); CHECK (s == t, "exactly");
        b.setStateInformation ("nonsense", 8); a.removePart (1); CHECK (a.song.size() == 2 && a.song[0].part == 3, "removing a part takes it out of the song"); a.clearPart();
    }
    if (dir != juce::File())
    {
        juce::AudioBuffer<float> clip (2, 0); float loud = 0;
        const int kitFor[] = { 1, 0, 0, 0, 0, 0, 0, 0, 3, 1, 1, 0, 0, 0, 4, 2 }; // the kit that suits each style
        for (int i = 0; i < numStyles; ++i)
        {
            CP p; p.loadStyle (i); p.loadKit (CP::builtInKits()[kitFor[i]]); ready (p); p.startPlaying (CP::playSong);
            const auto a = run (p, 24); save (a, dir.getChildFile (juce::String (i + 1) + " " + p.getStyle().name + ".wav")); const float m = a.getMagnitude (0, a.getNumSamples()); loud = juce::jmax (loud, m);
            std::printf ("%-16s peak %.1f dB, rms %.1f dB\n", p.getStyle().name.toRawUTF8(), db (m), db (a.getRMSLevel (0, 0, a.getNumSamples()))); CHECK (m < 0.995f, "no clipping");
        }
        CP p; ready (p); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->setSize (1120, 720);
        {   // the dials beside the grid, turned with the mouse
            Grid* grid = nullptr; std::function<void (juce::Component&)> look = [&] (juce::Component& c) { if (auto* it = dynamic_cast<Grid*> (&c)) grid = it; for (auto* k : c.getChildren()) look (*k); }; look (*ed); CHECK (grid != nullptr, "the grid is there");
            auto at = [&] (float x, float y, juce::Point<float> from, bool moved) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), { x, y }, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, grid, grid, juce::Time(), from, juce::Time(), moved ? 1 : 2, moved); };
            const juce::Point<float> k (189, grid->rowH() * ((float) snare + 0.5f)); auto turn = [&] (float dy) { grid->mouseDown (at (k.x, k.y, k, false)); if (dy != 0) grid->mouseDrag (at (k.x, k.y - dy, k, true)); grid->mouseUp (at (k.x, k.y - dy, k, dy != 0)); };
            turn (0); CHECK (std::abs (p.get ("tune_S")) < 0.01f, "a click leaves the tuning alone"); turn (50); CHECK (std::abs (p.get ("tune_S") - 6) < 0.06f, "dragging up tunes up"); turn (-25); CHECK (std::abs (p.get ("tune_S") - 3) < 0.06f, "and down");
            CHECK (std::abs (p.get ("level_S")) < 0.01f && std::abs (p.get ("tune_K")) < 0.01f, "and nothing else moves"); turn (999); CHECK (std::abs (p.get ("tune_S") - 12) < 0.01f, "an octave at most");
            grid->mouseDown (at (k.x, k.y, k, false)); grid->mouseDoubleClick (at (k.x, k.y, k, false)); grid->mouseUp (at (k.x, k.y, k, false)); CHECK (std::abs (p.get ("tune_S")) < 0.01f, "a double click puts it back");
            auto click = [&] (float x) { grid->mouseDown (at (x, k.y, { x, k.y }, false)); grid->mouseUp (at (x, k.y, { x, k.y }, false)); };
            click (89); CHECK (p.get ("solo_S") > 0.5f && p.get ("mute_S") < 0.5f, "the S button"); click (89); click (106); CHECK (p.get ("solo_S") < 0.5f && p.get ("mute_S") > 0.5f, "the M button"); click (106); CHECK (p.get ("mute_S") < 0.5f, "and off again"); run (p, 3);
        }
        auto shot = [&] (const char* name, float scale, int wait = 300) { juce::MessageManager::getInstance()->runDispatchLoopUntil (wait); auto f = dir.getChildFile (juce::String (name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, scale), o); };
        for (auto& [id, v] : { std::pair<const char*, float> { "tune_K", -2 }, { "tune_S", 3 }, { "tune_T", -4.5f }, { "tune_C", 11.5f } }) p.set (id, v);
        shot ("rock", 1.5f); p.set ("solo_K", 1); p.set ("solo_S", 1); p.set ("mute_C", 1); shot ("solo", 1.5f); p.set ("solo_K", 0); p.set ("solo_S", 0); p.set ("mute_C", 0); p.loadStyle (2); p.loadKit ("The Barn"); p.startPlaying (CP::playPart); run (p, 1.53); shot ("shuffle-playing", 1.5f, 80);
        p.startPlaying (CP::playSong); run (p, 19); shot ("song-playing", 1.0f, 80); p.loadStyle (12); p.stopPlaying(); shot ("ballad", 1.0f);
        ed->setSize (728, 468); shot ("small", 1.0f);
    }
    tmp.deleteRecursively();
    std::printf (fails ? "%d FAILURES\n" : "All tests passed\n", fails);
    return fails ? 1 : 0;
}
