#pragma once
// The patterns that come with The Contraption, written for it by hand. A bar is one line: a letter for the drum, then a mark for each step.
//   K kick  S snare  R side stick  H closed hat  P pedal hat  O open hat  Y ride  C crash  T high tom  L low tom  A shaker  B cowbell
//   X loud  x normal  o soft  - barely there  . nothing
#include "Groove.h"

namespace tc
{
struct Bars { const char *intro, *v1, *v2, *c1, *c2, *b1, *b2, *fill1, *fill2, *end; };
struct StyleData { const char *name, *words; double bpm; int steps, group; double beats; bool swing16; float swing; Bars bars; };

inline const StyleData styleData[] = {
{ "Rock", "Straight ahead, two and four", 112, 16, 4, 4, false, 0, {
  "H X...X...X...X... K X...............",
  "K X.......X.x..... S ....X.......X... H X.x.X.x.X.x.X.x.",
  "K X.......X.x...x. S ....X.......X... H X.x.X.x.X.x.X...  O ..............x.",
  "K X.....x.X.x..... S ....X.......X... Y X.x.X.x.X.x.X.x.",
  "K X.....x.X.x...x. S ....X.......X..- Y X.x.X.x.X.x.X.x.",
  "K X.........x..... S ....X.......X... L x.x...x.x.x...x.",
  "K X.........x..... S ....X.......X.xx L x.x...x.x.x.....",
  "K X.......x....... S ....X...xxxxX... T ............xx.. L ..............XX H X.x.X.x.........",
  "S X.xxX...x.x..... T ....x.xx........ L ........x.xxX.X. K X...x...x...x...",
  "K X.....X.X....... S ....X..XX....... C X.......X....... H X.x.X.x........." } },
{ "Rock and Roll", "Sock hop, 1957", 164, 16, 4, 4, false, 0.55f, {
  "S x.x.X.x.x.x.X.xx K X.......X.......",
  "K X...x...X...x... S ....X.......X... Y X.x.X.x.X.x.X.x.",
  "K X...x...X...x... S ....X.x.....X... Y X.x.X.x.X.x.X.x.",
  "K X...x...X...x... S ....X.x.....X.x. Y X.x.X.x.X.x.X.x. C X...............",
  "K X...x...X...x... S ....X.x...x.X... Y X.x.X.x.X.x.X.x.",
  "K X...x...X...x... S ....X.......X... L x.x.x.x.x.x.x.x.",
  "K X...x...X...x... S ....X.......X.x. L x.x.x.x.x.x.x...",
  "S X.x.x.x.X.x.x.x. K X...x...X...x...",
  "S X.x.x.x......... T ........x.x..... L ............X.X. K X...x...X...x...",
  "K X.......X....... S X...X.x.X....... C ........X......." } },
{ "Blues Shuffle", "Chicago, with a lazy backbeat", 118, 12, 3, 4, false, 0, {
  "S x.xX.xx.xX.x K X.....X.....",
  "K X.....X..... S ...X.....X.. H X.xX.xX.xX.x",
  "K X.....X.x... S ...X..-..X.. H X.xX.xX.xX.x",
  "K X..x..X..x.. S ..-X.-..-X.- Y X.xX.xX.xX.x",
  "K X..x..X.xx.. S ..-X.-..-X.x Y X.xX.xX.xX.x",
  "K X..x..X..x.. R ...X.....X.. P ...x.....x.. Y X..X..X..X..",
  "K X..x..X..x.. R ...X.....X.x P ...x.....x.. Y X..X..X..X..",
  "K X.....X..... S ...X..x.xX.x H X.xX.x......",
  "S X.xx.x...... T ......xxx... L .........XxX K X..x..X..x..",
  "K X.....X..... S X..X.xX..... C ......X....." } },
{ "Slow Blues", "Twelve eight, after midnight", 60, 12, 3, 4, false, 0, {
  "S .........xxX K X........... H X..x..X.....",
  "K X.......x... S ...X.....X.. H X.xx.xX.xx.x",
  "K X.....x.x... S ...X.....X.- H xxxXxxxxxXxx",
  "K X....xX.x... S ..-X.....X.- Y XxxXxxXxxXxx",
  "K X....xX.x... S ..-X.-...X.x Y XxxXxxXxxXxx",
  "K X.....x..... R ...X.....X.. H xxxxxxxxxxxx",
  "K X.....x.x... R ...X.....X.. H xxxxxxxxxxxx",
  "K X.....x..... S ...X..xxxXxx H xxxXxx......",
  "S X..xxx...... T ......Xxx... L .........Xxx K X..x..x..x..",
  "K X.....X..... S ...X.xX..... C ......X..... H XxxX........" } },
{ "Train Beat", "Country, brushes or sticks", 104, 16, 4, 4, true, 0.12f, {
  "S x-X-x-X-x-X-x-Xx",
  "K X...x...X...x... S x-X-x-X-x-X-x-X- P ..x...x...x...x.",
  "K X...x...X...x... S x-X-x-X-x-X-xxX- P ..x...x...x...x.",
  "K X...x...X...x... S xoXoxoXoxoXoxoXo P ..x...x...x...x. C x...............",
  "K X...x...X...x... S xoXoxoXoxoXxxoXx P ..x...x...x...x.",
  "K X.......X....... R ....X.......X... H x.x.x.x.x.x.x.x.",
  "K X.......X..x.... R ....X.......X... H x.x.x.x.x.x.x.x.",
  "K X...x...X...x... S x-X-x-X-XxxxXxxx",
  "K X...x...X...x... S X.xxX.xx........ T ........X.xx.... L ............X.xx",
  "K X.......X....... S x-X-xxX-X....... C ........X......." } },
{ "Two-Step", "Texas dance hall", 126, 16, 4, 4, false, 0.3f, {
  "R x...X...x...X... K X.......X.......",
  "K X.......X....... R ....X.......X... H X.x.X.x.X.x.X.x.",
  "K X.......X.....x. R ....X.......X... H X.x.X.x.X.x.X.x.",
  "K X.......X....... S ....X.......X... Y X.x.X.x.X.x.X.x.",
  "K X.......X.....x. S ....X.......X.-. Y X.x.X.x.X.x.X.x.",
  "K X.......X....... R ....X.......X... H X...X...X...X...",
  "K X.......X.....x. R ....X.......X... H X...X...X...X...",
  "K X.......X....... S ....X...x.x.X.x. H X.x.X.x.........",
  "K X.......X....... S X.x.x........... T ......x.x.x..... L ............X.x.",
  "K X...X...X....... S X.x.X.x.X....... C ........X......." } },
{ "Big Band Swing", "The ballroom, Saturday night", 172, 12, 3, 4, false, 0, {
  "H X..X.xX..X.x K X..x..X..x..",
  "K o..o..o..o.. P ...x.....x.. Y X..X.xX..X.x",
  "K o..o..o..o.. P ...x.....x.. Y X..X.xX..X.x S .....-.....o",
  "K x..o..x..o.. P ...x.....x.. Y X..X.xX..X.x S ...X.....X..",
  "K x..o..x..o.. P ...x.....x.. Y X..X.xX..X.x S ...X.-..xX..",
  "K o..o..o..o.. H X..X.xX..X.x R .........x..",
  "K o..o..o..o.. H X..X.xX..X.x R .....x...x..",
  "K X..x..X..x.. P ...x.....x.. S ..xX.xx.xX.x Y X...........",
  "K X..x..X..x.. S X.xx.x...... T ......x.x... L ........xX.X P ...x.....x..",
  "K X....X...... S X.xx.X...... C .....X......" } },
{ "Jungle Toms", "Tom-toms up front, 1937", 184, 12, 3, 4, false, 0, {
  "L X..x..X..x.. K X..x..X..x..",
  "K X..x..X..x.. L X.xx.xX.xx.x T ............",
  "K X..x..X..x.. L X.xx.x...x.x T ......X.x...",
  "K X..x..X..x.. L X.xx.xX.xx.x S ...X.....X.. C X...........",
  "K X..x..X..x.. L X.xx.x...x.x T ......X.x... S ...X.....X..",
  "K X..x..X..x.. L x..x.xx..x.x B X..X..X..X..",
  "K X..x..X..x.. L x..x.xx..x.x B X..X.xX..X.x",
  "K X..x..X..x.. S X.xx.xX.xx.x",
  "K X..x..X..x.. S XxxXxx...... T ......Xxx... L .........Xxx",
  "K X..X..X..... L X.xX.xX..... C ......X....." } },
{ "Soul", "Detroit, tambourine and all", 116, 16, 4, 4, true, 0.1f, {
  "S X...X...X...XxxX K X.......X.......",
  "K X..x..x.X..x.... S X...X...X...X... H X.x.X.x.X.x.X.x.",
  "K X..x..x.X..x..x. S X...X...X...X... H X.x.X.x.X.x.X.x.",
  "K X..x..x.X..x.... S X...X...X...X..- H X.x.X.x.X.x.X.x. A ..x...x...x...x.",
  "K X..x..x.X..x..x. S X...X...X...X.xx H X.x.X.x.X.x.X.x. A ..x...x...x...x.",
  "K X.....x.X....... S ....X.......X... Y X.x.X.x.X.x.X.x. A x.x.x.x.x.x.x.x.",
  "K X.....x.X..x.... S ....X..-.-..X... Y X.x.X.x.X.x.X.x. A x.x.x.x.x.x.x.x.",
  "K X.......X....... S X...X...X.xxX.xx H X.x.X.x.........",
  "K X...x...X...x... S X.xxX........... T ......xxX....... L ..........xxX.xx",
  "K X..X..X.X....... S X..X..X.X....... C ........X......." } },
{ "Funk", "On the one, ghosts in between", 98, 16, 4, 4, true, 0.15f, {
  "K X...............  S ............X.xX H X.x.X.x.X.x.....",
  "K X.x....x..x..... S ....X..-.-..X..- H X.x.X.x.X.x.X.x.",
  "K X.x....x..x..x.. S ....X..-.-..X.-. H X.x.X.x.X.x.X... O ..............x.",
  "K X.x....x..x..... S -..-X..-.-.-X..- H xxxxxxxxxxxxxxxx",
  "K X.x....x..x..x.. S -..-X..-.x.-X..- H xxxxxxxxxxxxxx.. O ..............x.",
  "K X.....x...x..... S ....X.......X..- B X...X...X...X... H ..x...x...x...x.",
  "K X.....x...x..x.. S ....X..-.-..X..- B X...X...X...X.x. H ..x...x...x...x.",
  "K X.x.....X....... S ....X..xx.xxX.xx H X.x.X...........",
  "K X.x.x...X...X... S ....X.xx........ T ........X.xx.... L ............X.xx",
  "K X..x..X......... S X..x..X......... C ......X........." } },
{ "One Drop", "Kingston, all on the three", 74, 16, 4, 4, true, 0.3f, {
  "S x.xxx.x.X....... T ..........x.x... L ..............X.",
  "K ........X....... R ........X....... H x.X.x.X.x.X.x.X.",
  "K ........X....... R ...x....X..x.... H x.X.x.X.x.X.x.X.",
  "K X.......X....... S ........X....... H x.X.x.X.x.X.x.X.",
  "K X.......X....... S ........X.....x. H x.X.x.X.x.X.x... O ..............x.",
  "K X...X...X...X... R ........X..x..x. H x.X.x.X.x.X.x.X.",
  "K X...X...X...X... R ...x....X..x..x. H x.X.x.X.x.X.x.X.",
  "K ........X....... S ........X.xxX.xx H x.X.x.X.........",
  "S X.xx............ T ....X.xx........ L ........X.xxX... K X.......X.......",
  "K X.......X....... S x.xxx.x.X....... C ........X......." } },
{ "Bossa Nova", "Soft shoes by the sea", 132, 16, 4, 4, false, 0, {
  "H x.x.x.x.x.x.x.x. R X.....x.....x...",
  "K X.....x.X.....x. R X.....x.....x... H x.x.x.x.x.x.x.x. P ....x.......x...",
  "K X.....x.X.....x. R ....x.....x..... H x.x.x.x.x.x.x.x. P ....x.......x...",
  "K X.....x.X.....x. R X.....x.....x... Y X.x.x.x.X.x.x.x. P ....x.......x...",
  "K X.....x.X.....x. R ....x.....x..... Y X.x.x.x.X.x.x.x. P ....x.......x...",
  "K X.....x.X.....x. A X.x.X.x.X.x.X.x. P ....x.......x...",
  "K X.....x.X.....x. A X.x.X.x.X.x.X.x. R ....x.....x.....",
  "K X.....x.X.....x. R X.....x......... T ........x.x..... L ............x.x.",
  "K X.....x.X.....x. S o.o.x.o.......xx T ........x.x..... L ............x...",
  "K X.....x.X....... R X.....x.X....... C ........o......." } },
{ "Folk Ballad", "Six eight, for a twelve string", 84, 12, 6, 3, false, 0, {
  "H x.x.x.x.x.x. K X...........",
  "K X.........x. R ......X..... H X.x.x.X.x.x.",
  "K X.......x.x. R ......X..... H X.x.x.X.x.x.",
  "K X.........x. S ......X..... Y X.x.x.X.x.x.",
  "K X.......x.x. S ......X....- Y X.x.x.X.x.x.",
  "K X........... L ......x...x. A x.x.x.x.x.x.",
  "K X.........x. L ......x.x.x. A x.x.x.x.x.x.",
  "K X........... S ......X.x.xx H X.x.x.......",
  "K X.....x..... S X.x......... T ....x.x..... L ........x.X.",
  "K X.....X..... S ......o..... C ......x..... H X.x.x......." } },
{ "Waltz", "Three four, once around the floor", 108, 12, 4, 3, false, 0.35f, {
  "K X........... R ....x...x...",
  "K X........... R ....x...x... H X...x...x.x.",
  "K X.........o. R ....x...x... H X...x.x.x.x.",
  "K X........... S ....o...o... Y X...x.x.x.x.",
  "K X.........x. S ....o...o.-. Y X...x.x.x.x.",
  "K X........... P ....x...x... Y X...x...x...",
  "K X........... P ....x...x... Y X...x...x.x.",
  "K X........... S x...x.x.x.x.",
  "K X........... S x.x......... T ....x.x..... L ........x.x.",
  "K X........... S ....o....... C X..........." } },
{ "Dance Floor", "Four on the floor", 120, 16, 4, 4, true, 0, {
  "K X...X...X...X...",
  "K X...X...X...X... S ....X.......X... H x.x.x.x.x.x.x.x.",
  "K X...X...X...X..x S ....X.......X... H x.x.x.x.x.x.x.x.",
  "K X...X...X...X... S ....X.......X... H x.-.x.-.x.-.x.-. O ..X...X...X...X.",
  "K X...X...X...X..x S ....X.......X..x H x.-.x.-.x.-.x.-. O ..X...X...X...X.",
  "S ....X.......X... H x.x.x.x.x.x.x.x. A xxxxxxxxxxxxxxxx",
  "S ....X.......X..x H x.x.x.x.x.x.x.x. A xxxxxxxxxxxxxxxx B ..x..x..x.......",
  "K X...X........... S ....X...x.x.xxxx H x.x.x.x.........",
  "K X...X...X...X... S X..X..X.........  T ........x.xx.... L ............X.xx",
  "K X...X...X....... S ....X...X....... C ........X......." } },
{ "Hip Hop", "Boom bap, laid back", 90, 16, 4, 4, true, 0.55f, {
  "H X.x.X.x.X.x.X.x.",
  "K X......x..x..... S ....X.......X... H X.x.X.x.X.x.X.x.",
  "K X.x....x..x..... S ....X.......X..- H X.x.X.x.X.x.X.xx",
  "K X.x....x.xx..... S ....X..-....X... H X.x.X.x.X.x.X... O ..............x.",
  "K X.x....x..x..x.. S ....X..-.-..X..- H X.x.X.x.X.xxX.x.",
  "K X.........x..... R ....X.......X... A x.x.x.x.x.x.x.x.",
  "K X......x..x..... R ....X.......X..x A x.x.x.x.x.x.x.x.",
  "K X......x........ S ....X.....x.X.xx H X.x.X.x.X.......",
  "K X.x....x........ S ....X...X.x..... L ...........xX.x. H X.x.X.x.........",
  "K X.........X..... S ....X.....X..... C ..........X..... H X.x.X.x.X......." } },
};
inline constexpr int numStyles = (int) (sizeof (styleData) / sizeof (styleData[0]));

// Adds one written bar to a part. Returns false when the writing is wrong (the tests check every bar).
inline bool addBar (Part& p, const char* text)
{
    const auto t = juce::StringArray::fromTokens (text, " ", ""); int lane = -1; bool good = true;
    for (auto& w : t)
    {
        if (w.isEmpty()) continue;
        if (lane < 0)
        {
            for (int l = 0; l < numLanes; ++l) if (w.length() == 1 && w[0] == (juce::juce_wchar) lanes[l].code) lane = l;
            good = good && lane >= 0; continue;
        }
        good = good && w.length() == p.steps;
        for (int i = 0; i < juce::jmin (p.steps, w.length()); ++i)
        {
            const auto c = w[i]; const int vel = c == 'X' ? 112 : c == 'x' ? 88 : c == 'o' ? 60 : c == '-' ? 34 : 0;
            if (vel > 0) p.hits.push_back ({ p.bars * p.steps + i, lane, vel }); else good = good && c == '.';
        }
        lane = -1;
    }
    ++p.bars;
    return good && lane < 0;
}

inline Style makeStyle (int index, bool* good = nullptr)
{
    const auto& d = styleData[index]; const auto& b = d.bars;
    Style s; s.name = d.name; s.words = d.words; s.bpm = d.bpm; s.swing16 = d.swing16; s.swing = d.swing;
    auto part = [&] (const char* name, std::initializer_list<const char*> bars, bool crashFirst)
    {
        Part p; p.name = name; p.bars = 0; p.steps = d.steps; p.group = d.group; p.beats = d.beats;
        for (auto* t : bars) { const bool ok = addBar (p, t); if (good != nullptr) *good = *good && ok; }
        if (crashFirst && p.find (0, crash) < 0) p.hits.push_back ({ 0, crash, 100 });
        s.parts.push_back (p);
    };
    part ("Intro",  { b.intro, b.fill1 }, false);
    part ("Verse",  { b.v1, b.v2, b.v1, b.v2 }, false);
    part ("Chorus", { b.c1, b.c2, b.c1, b.c2 }, true);
    part ("Bridge", { b.b1, b.b2, b.b1, b.b2 }, false);
    part ("Fill 1", { b.fill1 }, false);
    part ("Fill 2", { b.fill2 }, false);
    part ("Ending", { b.c1, b.end }, false);
    return s;
}

// a whole song to start from
inline std::vector<Slot> starterSong() { return { { 0, 1 }, { 1, 2 }, { 4, 1 }, { 2, 2 }, { 5, 1 }, { 1, 2 }, { 4, 1 }, { 2, 2 }, { 5, 1 }, { 3, 1 }, { 4, 1 }, { 2, 2 }, { 6, 1 } }; }
}
