#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>
#include "bookends/BookendsStrip.h"

using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
using namespace tc;

juce::AudioProcessorValueTreeState::ParameterLayout ContraptionProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto knob = [&l] (const char* id, const char* name, float lo, float hi, float step, float def) { l.add (std::make_unique<APF> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi, step), def)); };
    knob ("tempo", "Tempo", 40, 240, 1, 112);
    knob ("swing", "Swing", 0, 1, 0.01f, 0);
    knob ("feel", "Feel", 0, 1, 0.01f, 0.35f);
    knob ("energy", "Energy", 0, 1, 0.01f, 0.5f);
    knob ("tune", "Tune", -6, 6, 0.1f, 0);
    knob ("damp", "Damp", 0, 1, 0.01f, 0);
    knob ("output", "Volume", -40, 12, 0.1f, 0);
    for (auto& d : lanes)
    {
        const juce::String n (d.name), c = juce::String::charToString ((juce::juce_wchar) d.code);
        l.add (std::make_unique<APF> (juce::ParameterID { "level_" + c, 1 }, n + " Level", juce::NormalisableRange<float> (-40, 6, 0.1f, 2.0f), 0.0f));
        l.add (std::make_unique<APB> (juce::ParameterID { "mute_" + c, 1 }, n + " Mute", false));
        l.add (std::make_unique<APB> (juce::ParameterID { "solo_" + c, 1 }, n + " Solo", false));
        l.add (std::make_unique<APF> (juce::ParameterID { "tune_" + c, 1 }, n + " Tune", juce::NormalisableRange<float> (-12, 12, 0.1f), 0.0f));
    }
    return l;
}

ContraptionProcessor::ContraptionProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "STATE", umberfield::Bookends::with (createLayout()))
{
    for (int i = 0; i < numLanes; ++i)
    {
        const auto c = juce::String::charToString ((juce::juce_wchar) lanes[i].code);
        level[(size_t) i] = apvts.getRawParameterValue ("level_" + c); mute[(size_t) i] = apvts.getRawParameterValue ("mute_" + c); solo[(size_t) i] = apvts.getRawParameterValue ("solo_" + c); pitch[(size_t) i] = apvts.getRawParameterValue ("tune_" + c);
    }
    tune = apvts.getRawParameterValue ("tune"); damp = apvts.getRawParameterValue ("damp"); output = apvts.getRawParameterValue ("output");
    for (auto* id : { "tempo", "swing", "feel", "energy" }) apvts.addParameterListener (id, this);
    loadStyle (0);
    loadKit ("The Ballroom");
}

ContraptionProcessor::~ContraptionProcessor()
{
    cancelPendingUpdate();
    for (auto* id : { "tempo", "swing", "feel", "energy" }) apvts.removeParameterListener (id, this);
    loading.removeAllJobs (true, 10000); filing.removeAllJobs (true, 10000);
}

void ContraptionProcessor::set (const juce::String& id, float v)
{
    auto* p = apvts.getParameter (id); const float to = p->convertTo0to1 (v);
    if (! juce::approximatelyEqual (to, p->getValue())) { p->beginChangeGesture(); p->setValueNotifyingHost (to); p->endChangeGesture(); }
}

bool ContraptionProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

// ------------------------------------------------------------------------------------------------------------ sounds
juce::StringArray ContraptionProcessor::builtInKits() { return { "The Ballroom", "The Studio", "The Barn", "The Wireless", "The Machine" }; }

juce::File ContraptionProcessor::home()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Umberfield Audio").getChildFile ("The Contraption");
}

namespace
{
    // f (kit, "Kick 1a", data, size) for every sound inside the program
    template <typename F> void eachSound (F&& f)
    {
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        {
            const auto file = juce::String (BinaryData::originalFilenames[i]);
            if (! file.endsWith (".ogg")) continue;
            int size = 0; const auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
            f (file.upToFirstOccurrenceOf (" - ", false, false), file.fromFirstOccurrenceOf (" - ", false, false).upToLastOccurrenceOf (".", false, false), data, size);
        }
    }
}

std::shared_ptr<Kit> KitLoader::builtIn (const juce::String& name)
{
    auto k = std::make_shared<Kit>(); k->name = name;
    eachSound ([&] (const juce::String& kitName, const juce::String& sound, const char* data, int size)
    {
        if (kitName == name) place (*k, laneForName (sound), sound, read (std::make_unique<juce::MemoryInputStream> (data, (size_t) size, false)));
    });
    tidy (*k);
    return k;
}

bool ContraptionProcessor::fillFolders (const juce::File& where)
{
    const auto mark = where.getChildFile ("Read me first.txt");
    const juce::String text = "The Contraption " JucePlugin_VersionString "\r\n\r\n"
        "Sounds\r\n  Every folder in here is a drum kit. Make a folder of your own, put WAV, AIFF, FLAC, OGG or MP3 files in it with the drum in the\r\n"
        "  name (Kick.wav, Snare.wav, Closed Hat.wav, Open Hat.wav ...) and it shows up under Load Sounds.\r\n"
        "  Several strengths of one drum: Kick 1, Kick 2, Kick 3, softest first.\r\n\r\n"
        "MIDI Patterns\r\n  Every folder in here is a style, and every MIDI file in it is a part. Your own folders show up under Load MIDI Patterns.\r\n"
        "  You can also drag these files straight from here into your DAW.\r\n\r\n"
        "The folders that came with The Contraption are copies. It keeps the originals inside, so you can't break anything here.\r\n"
        "The real drums are from Virtuosity Drums by Versilian Studios, given to the public domain (CC0). Thank you!\r\n";
    if (mark.loadFileAsString().startsWith (text.upToFirstOccurrenceOf ("\r\n", true, false))) return true;
    if (! where.createDirectory()) return false;
    bool good = true;
    for (int i = 0; i < numStyles; ++i)
    {
        const auto s = makeStyle (i); int n = 0;
        for (auto& p : s.parts)
        {
            std::vector<Note> notes; Playing k; k.bpm = s.bpm; k.swing16 = s.swing16; k.swing = s.swing;
            play (p, 0, p.bars, 0, 0, k, notes);
            const auto file = where.getChildFile ("MIDI Patterns").getChildFile (s.name).getChildFile (juce::String (++n) + " " + p.name + " - " + juce::String (juce::roundToInt (s.bpm)) + " BPM.mid");
            if (! file.existsAsFile()) good = writeMidi (file, s.name + " " + p.name, notes, p.length(), p.beats, p.group == 6, s.bpm) && good;
        }
    }
    KitLoader load; juce::WavAudioFormat wav;
    eachSound ([&] (const juce::String& kitName, const juce::String& sound, const char* data, int size)
    {
        const auto file = where.getChildFile ("Sounds").getChildFile (kitName).getChildFile (sound + ".wav");
        if (file.existsAsFile()) return;
        const auto s = load.read (std::make_unique<juce::MemoryInputStream> (data, (size_t) size, false));
        file.getParentDirectory().createDirectory();
        auto f = std::make_unique<juce::FileOutputStream> (file);
        if (s == nullptr || ! f->openedOk()) { good = false; return; }
        std::unique_ptr<juce::OutputStream> o (std::move (f));
        const auto w = wav.createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (s->rate).withNumChannels (2).withBitsPerSample (16));
        if (w == nullptr) { good = false; return; }
        good = w->writeFromAudioSampleBuffer (s->audio, 0, s->audio.getNumSamples() - 4) && good;
    });
    return good && mark.replaceWithText (text);                          // last, so an interrupted copy is finished next time
}

juce::String ContraptionProcessor::kitName() const { return juce::File::isAbsolutePath (kitChoice) ? juce::File (kitChoice).getFileName() : kitChoice; }

void ContraptionProcessor::loadKit (const juce::String& nameOrPath)
{
    kitChoice = nameOrPath;
    const int order = ++kitOrder; const auto own = ownSounds;
    loading.addJob ([this, nameOrPath, order, own]
    {
        if (order != kitOrder.load()) return;
        const juce::File dir (juce::File::isAbsolutePath (nameOrPath) ? juce::File (nameOrPath) : juce::File());
        auto k = dir != juce::File() ? loader.folder (dir) : loader.builtIn (nameOrPath);
        for (auto& [lane, path] : own)
            if (auto s = loader.read (juce::File (path).createInputStream())) k->drums[(size_t) lane] = { { s } };
        bool missing = false; for (auto& d : k->drums) missing = missing || d.empty();
        if (missing)                                                    // a folder with only a few drums borrows the others
        {
            const auto b = loader.builtIn ("The Ballroom");
            for (size_t i = 0; i < k->drums.size(); ++i) if (k->drums[i].empty()) k->drums[i] = b->drums[i];
        }
        if (order == kitOrder.load()) useKit (k);
    });
    sendChangeMessage();
}

void ContraptionProcessor::useKit (std::shared_ptr<Kit> k)
{
    { const juce::SpinLock::ScopedLockType hold (lock); voices.stop(); std::swap (kit, k); }
}                                                                       // the old one is freed here, outside the lock

bool ContraptionProcessor::loadSound (int lane, const juce::File& file)
{
    if (lane < 0 || lane >= numLanes) return false;
    KitLoader check; std::unique_ptr<juce::AudioFormatReader> r (check.formats.createReaderFor (file));
    if (r == nullptr || r->lengthInSamples <= 0) return false;
    // a copy goes into our folder, so the session still finds it when the original moves
    auto keep = soundsFolder().getChildFile ("My Sounds").getChildFile (juce::String (lanes[lane].name) + " (" + file.getFileNameWithoutExtension() + ")" + file.getFileExtension());
    if (! file.isAChildOf (soundsFolder())) { keep.getParentDirectory().createDirectory(); if (! file.copyFileTo (keep)) keep = file; } else keep = file;
    ownSounds[lane] = keep.getFullPathName();
    loadKit (kitChoice);
    return true;
}

void ContraptionProcessor::waitForSounds() { for (int i = 0; i < 1000 && loading.getNumJobs() > 0; ++i) juce::Thread::sleep (5); }

// ------------------------------------------------------------------------------------------------------------ patterns
void ContraptionProcessor::loadStyle (int i)
{
    style = makeStyle (juce::jlimit (0, numStyles - 1, i)); part = 1; song = starterSong();
    set ("tempo", (float) style.bpm); set ("swing", style.swing);
    refresh();
}

bool ContraptionProcessor::loadStyle (const juce::File& folder)
{
    auto files = folder.findChildFiles (juce::File::findFiles, false, "*.mid;*.midi");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    Style s; s.name = folder.getFileName(); s.words = "From your own folder"; s.bpm = 0;
    for (auto& f : files)
    {
        Part p; double bpm = 0;
        if ((int) s.parts.size() < maxParts && readMidi (f, p, &bpm)) { s.parts.push_back (p); if (s.bpm <= 0) s.bpm = bpm; }
    }
    if (s.parts.empty()) return false;
    if (s.bpm > 0) set ("tempo", (float) juce::jlimit (40.0, 240.0, s.bpm)); else s.bpm = get ("tempo");
    style = s; part = 0; song.clear(); set ("swing", 0);                 // these files have their own feel already
    for (int i = 0; i < (int) style.parts.size(); ++i) song.push_back ({ i, 1 });
    refresh();
    return true;
}

int ContraptionProcessor::addMidiFile (const juce::File& f)
{
    Part p; if ((int) style.parts.size() >= maxParts || ! readMidi (f, p)) return -1;
    style.parts.push_back (p); part = (int) style.parts.size() - 1; refresh();
    return part;
}

void ContraptionProcessor::choosePart (int i) { if (juce::isPositiveAndBelow (i, (int) style.parts.size())) { part = i; refresh(); } }

void ContraptionProcessor::cycleHit (int step, int lane, int vel)
{
    auto& p = style.parts[(size_t) part]; const int i = p.find (step, lane);
    if (i >= 0) { if (vel > 0) p.hits[(size_t) i].vel = vel; else p.hits.erase (p.hits.begin() + i); }
    else if (vel > 0) p.hits.push_back ({ step, lane, vel });
    refresh();
}

void ContraptionProcessor::clearPart() { style.parts[(size_t) part].hits.clear(); refresh(); }

void ContraptionProcessor::removePart (int i)
{
    if (style.parts.size() < 2 || ! juce::isPositiveAndBelow (i, (int) style.parts.size())) return;
    style.parts.erase (style.parts.begin() + i);
    song.erase (std::remove_if (song.begin(), song.end(), [i] (const Slot& s) { return s.part == i; }), song.end());
    for (auto& s : song) if (s.part > i) --s.part;
    if (part >= i && part > 0) --part;
    refresh();
}

Playing ContraptionProcessor::knobs() const { return { get ("swing"), get ("feel"), get ("energy"), tempo(), style.swing16 }; }
void ContraptionProcessor::refresh() { makeSequences(); sendChangeMessage(); }

void ContraptionProcessor::makeSequences()
{
    const auto k = knobs(); seqBpm = k.bpm;
    auto a = std::make_shared<Sequence>(), b = std::make_shared<Sequence>();
    if (juce::isPositiveAndBelow (part, (int) style.parts.size())) { const auto& p = style.parts[(size_t) part]; play (p, 0, p.bars, 0, 0, k, a->notes); a->length = p.length(); }
    std::stable_sort (a->notes.begin(), a->notes.end(), [] (const Note& x, const Note& y) { return x.beat < y.beat; });
    b->length = tc::playSong (style.parts, song, k, b->notes);
    { const juce::SpinLock::ScopedLockType hold (lock); std::swap (partNotes, a); std::swap (songNotes, b); }
}

juce::File ContraptionProcessor::writePart (int i, const juce::File& folder)
{
    if (! juce::isPositiveAndBelow (i, (int) style.parts.size())) return {};
    const auto& p = style.parts[(size_t) i]; std::vector<Note> notes; play (p, 0, p.bars, 0, 0, knobs(), notes);
    const auto name = style.name + " - " + p.name;
    const auto f = folder.getChildFile (juce::File::createLegalFileName (name + " - " + juce::String (juce::roundToInt (tempo())) + " BPM") + ".mid");
    return writeMidi (f, name, notes, p.length(), p.beats, p.group == 6, tempo()) ? f : juce::File();
}

juce::File ContraptionProcessor::writeSong (const juce::File& folder)
{
    std::vector<Note> notes; const double length = tc::playSong (style.parts, song, knobs(), notes);
    if (length <= 0) return {};
    const auto& p = style.parts[(size_t) song.front().part]; const auto name = style.name + " - Whole Song";
    const auto f = folder.getChildFile (juce::File::createLegalFileName (name + " - " + juce::String (juce::roundToInt (tempo())) + " BPM") + ".mid");
    return writeMidi (f, name, notes, length, p.beats, p.group == 6, tempo()) ? f : juce::File();
}

// ------------------------------------------------------------------------------------------------------------ playing
void ContraptionProcessor::startPlaying (Mode m)
{
    if (std::abs (tempo() - seqBpm) > 0.5) makeSequences();
    mode.store (stopped); position.store (-1); mode.store (m);           // -1: from the top
}

void ContraptionProcessor::prepareToPlay (double sampleRate, int)
{
    bookends.prepare (sampleRate);
    waitForSounds();                                                    // so that the first bar of a bounce is not silent
    const juce::SpinLock::ScopedLockType hold (lock);
    rate = sampleRate; voices.prepare (sampleRate);
    volume.reset (sampleRate, 0.02); volume.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (output->load()));
}

bool ContraptionProcessor::heard (int lane) const
{
    if (mute[(size_t) lane]->load() > 0.5f) return false;
    return solo[(size_t) lane]->load() > 0.5f || std::none_of (solo.begin(), solo.end(), [] (auto* s) { return s->load() > 0.5f; });
}

void ContraptionProcessor::strike (int lane, int vel, int offset)
{
    if (kit == nullptr) return;
    flash[(size_t) lane].store (vel);
    if (! heard (lane)) return;
    const float db = level[(size_t) lane]->load();
    voices.hit (*kit, lane, vel, db <= -39.9f ? 0.0f : juce::Decibels::decibelsToGain (db), tune->load() + pitch[(size_t) lane]->load(), offset);
}

void ContraptionProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const auto bookended = bookends.around (buffer);
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int n = buffer.getNumSamples();
    const juce::SpinLock::ScopedTryLockType hold (lock);
    if (! hold.isLocked() || n == 0) return;

    for (int i = 0; i < numLanes; ++i) { const bool h = heard (i); if (wasHeard[(size_t) i] && ! h) voices.hush (i); wasHeard[(size_t) i] = h; }

    bool running = false; double ppq = 0, bpm = 0; bool havePpq = false;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
        {
            running = pos->getIsPlaying();
            if (const auto b = pos->getBpm()) bpm = *b;
            if (const auto q = pos->getPpqPosition()) { ppq = *q; havePpq = true; }
        }
    if (wrapperType == wrapperType_Standalone) { bpm = 0; running = false; }
    hostTempo.store (bpm > 0 ? bpm : 0);
    if (bpm <= 0) bpm = apvts.getRawParameterValue ("tempo")->load();
    if (hostWasRunning && ! running) mode.store (stopped);
    hostWasRunning = running;

    for (const auto e : midi)
    {
        const auto m = e.getMessage();
        if (m.isAllNotesOff() || m.isAllSoundOff()) voices.stop();
        if (! m.isNoteOn()) continue;
        if (running) { mode.store (stopped); sinceDaw = 0; }             // the DAW's own track is playing: don't play on top of it
        if (const int l = laneForNote (m.getNoteNumber()); l >= 0) strike (l, m.getVelocity(), juce::jlimit (0, n - 1, e.samplePosition));
    }
    sinceDaw = juce::jmin (sinceDaw + n, 1 << 30); fromDaw.store (running && sinceDaw < rate * 2);
    for (int l = 0; l < numLanes; ++l) if (const int v = taps[(size_t) l].exchange (0); v > 0) strike (l, v, 0);

    const int m = mode.load(); const auto* seq = m == playPart ? partNotes.get() : m == playSong ? songNotes.get() : nullptr;
    if (seq != nullptr && seq->length > 0)
    {
        double left = n / rate * bpm / 60.0; const double perBeat = rate * 60.0 / bpm; double done = 0;
        if (position.load() < 0) beat = 0;
        if (running && havePpq)
        {
            double at = ppq; if (m == playPart) at -= std::floor (at / seq->length) * seq->length;
            if (std::abs (at - beat) > 0.001) beat = at;                 // small differences are only rounding
        }
        while (left > 1e-9)
        {
            const double to = juce::jmin (beat + left, seq->length);
            for (auto i = std::lower_bound (seq->notes.begin(), seq->notes.end(), beat, [] (const Note& x, double b) { return x.beat < b; }); i != seq->notes.end() && i->beat < to; ++i)
                strike (i->lane, i->vel, juce::jlimit (0, n - 1, (int) ((done + i->beat - beat) * perBeat)));
            const double went = to - beat; if (went <= 0 && m == playSong) { if (! running) mode.store (stopped); break; }
            left -= went; done += went; beat = to;
            if (beat >= seq->length - 1e-9) { if (m == playSong) { if (! running) mode.store (stopped); break; } beat = 0; }
        }
        position.store (beat);
    }

    const bool twoSides = buffer.getNumChannels() > 1;
    float* l = buffer.getWritePointer (0); float* r = twoSides ? buffer.getWritePointer (1) : l;
    if (twoSides) voices.render (l, r, n, damp->load());
    else { voices.render (l, l, n, damp->load()); buffer.applyGain (0.5f); }
    volume.setTargetValue (output->load() <= -39.9f ? 0.0f : juce::Decibels::decibelsToGain (output->load()));
    // room for a loud kit all at once; whatever is still over the top is rounded off, never clipped
    auto round = [] (float x) { const float a = std::abs (x); return a <= 0.8f ? x : std::copysign (0.8f + 0.19f * std::tanh ((a - 0.8f) / 0.19f), x); };
    for (int i = 0; i < n; ++i)
    {
        const float g = volume.getNextValue() * 0.7f;
        l[i] = round (l[i] * g); if (twoSides) r[i] = round (r[i] * g);
    }
}

// ------------------------------------------------------------------------------------------------------------ sessions
void ContraptionProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto t = apvts.copyState(); juce::ValueTree d ("DRUMS");
    d.setProperty ("kit", kitChoice, nullptr);
    d.setProperty ("style", style.name, nullptr); d.setProperty ("words", style.words, nullptr); d.setProperty ("bpm", style.bpm, nullptr); d.setProperty ("swing16", style.swing16, nullptr);
    d.setProperty ("part", part, nullptr);
    juce::StringArray slots; for (auto& s : song) slots.add (juce::String (s.part) + "x" + juce::String (s.times));
    d.setProperty ("song", slots.joinIntoString (" "), nullptr);
    for (auto& p : style.parts) { juce::ValueTree c ("PART"); c.setProperty ("hits", p.toString(), nullptr); d.appendChild (c, nullptr); }
    for (auto& [lane, path] : ownSounds) { juce::ValueTree c ("SOUND"); c.setProperty ("lane", lane, nullptr); c.setProperty ("file", path, nullptr); d.appendChild (c, nullptr); }
    if (const auto old = t.getChildWithName ("DRUMS"); old.isValid()) t.removeChild (old, nullptr);
    t.appendChild (d, nullptr);
    if (auto xml = t.createXml()) copyXmlToBinary (*xml, dest);
}

void ContraptionProcessor::setStateInformation (const void* data, int size)
{
    bookends.off();   // songs from before Bookends open without it
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto t = juce::ValueTree::fromXml (*xml); const auto d = t.getChildWithName ("DRUMS");
    if (d.isValid()) t.removeChild (d, nullptr);
    apvts.replaceState (t);
    if (! d.isValid()) return;
    Style s; s.name = d["style"].toString(); s.words = d["words"].toString(); s.bpm = d["bpm"]; s.swing16 = d["swing16"];
    ownSounds.clear();
    for (const auto c : d)
    {
        Part p;
        if (c.hasType ("PART") && Part::fromString (c["hits"].toString(), p) && (int) s.parts.size() < maxParts) s.parts.push_back (p);
        if (c.hasType ("SOUND") && juce::isPositiveAndBelow ((int) c["lane"], (int) numLanes)) ownSounds[(int) c["lane"]] = c["file"].toString();
    }
    if (! s.parts.empty())
    {
        style = s; part = juce::jlimit (0, (int) s.parts.size() - 1, (int) d["part"]); song.clear();
        for (auto& w : juce::StringArray::fromTokens (d["song"].toString(), " ", ""))
            if (const int p = w.upToFirstOccurrenceOf ("x", false, false).getIntValue(); w.isNotEmpty() && juce::isPositiveAndBelow (p, (int) s.parts.size())) song.push_back ({ p, juce::jlimit (1, 8, w.fromFirstOccurrenceOf ("x", false, false).getIntValue()) });
    }
    const auto wanted = d["kit"].toString();
    loadKit (wanted.isNotEmpty() && (builtInKits().contains (wanted) || (juce::File::isAbsolutePath (wanted) && juce::File (wanted).isDirectory())) ? wanted : juce::String ("The Ballroom"));
    refresh();
}

juce::AudioProcessorEditor* ContraptionProcessor::createEditor() { return umberfield::withBookends (new ContraptionEditor (*this), apvts); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ContraptionProcessor(); }
