# The Contraption

A simple beatbox: real drums, ready-made patterns in 16 styles, and cards you drag straight onto a track in your DAW as MIDI files.
VST3 and Audio Unit instrument, and a standalone app (with ASIO on Windows). The name comes from the "contraption" kits, or trap kits, of the dance bands.

![The Contraption](docs/TheContraption.png)

## Use it

1. Put The Contraption on an instrument track.
2. Press **Load MIDI Patterns** and pick a style, then click the cards to hear the parts.
3. Drag a card onto the track. Or drag **Whole Song** and have a complete drum track to play along with.

| Part of the panel | What it does |
|---|---|
| Load Sounds | Five kits: The Ballroom (as it was played), The Studio (close and dry), The Barn (big), The Wireless (one old microphone), The Machine (electronic). Or a folder of your own |
| Load MIDI Patterns | 16 styles of seven parts: Intro, Verse, Chorus, Bridge, two Fills and an Ending. Or a folder of your own MIDI files |
| The stage | Click a drum to hear it. Drop a sound file on a drum to use your own |
| Cards | Click to hear, drag to the DAW, + adds the part to the song, right click for more. Drop a MIDI file on the window for a new card |
| The grid | Click to add or remove hits, right click for louder or softer. Each drum has solo and mute buttons (Ctrl click solo to hear one drum alone; solo a drum and bounce the track to get it as its own audio), a level and a tuning dial: an octave up or down, drag with Shift for fine steps, double click for 0 |
| The song | Click a ticket for once, twice or four times, drag to move it, right click to take it out. A fill replaces the last bar before it |
| Tempo, Swing, Feel, Energy | These change the notes, both what you hear and what you drag out. In a DAW the DAW sets the tempo |
| Tune, Damp, Volume | These change the sound of the whole kit |

Play follows the DAW's transport. When the DAW's own track starts sending notes, the built-in player stops, so nothing plays twice.
Incoming notes follow General MIDI, so other drum MIDI files work too.

## Its own folder

Everything is built into the program. The first time it opens it also puts a copy in `Documents/Umberfield Audio/The Contraption`:
`Sounds` (WAV files, a folder for each kit) and `MIDI Patterns` (a folder for each style). Folders you add there show up in the two menus.

## The sounds

The four acoustic kits are mixed from [Virtuosity Drums](https://github.com/sfzinstruments/virtuosity_drums) by Versilian Studios, released to the public
domain (CC0). `tools/make_kits.py` mixes them and synthesises The Machine. The patterns were written for The Contraption.

## Build

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release

Every push builds the Windows, Mac and Linux installers on GitHub. Download them from the run under **Actions**. They are not signed, so Windows and
macOS warn the first time.

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor and a Fetzer Valve JFET stage after the instrument, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
