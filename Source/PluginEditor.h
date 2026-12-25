#pragma once

#include "PluginProcessor.h"
#include "UserPresets.h"

// The face of The Contraption: a dance band's drum corner from the 1930s. The trap kit stands on its stage, the parts of the song are
// cards you drag into your DAW, and the song is a strip of tickets. All drawn in code.
namespace tc
{
struct Fonts
{
    juce::Typeface::Ptr title, caps, label;
    Fonts();
    static juce::Font of (const juce::Typeface::Ptr& t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
};

struct Look final : public juce::LookAndFeel_V4
{
    explicit Look (const Fonts&);
    juce::Font getComboBoxFont (juce::ComboBox&) override               { return Fonts::of (fonts.label, 16.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override      { return Fonts::of (fonts.label, 16.0f); }
    juce::Font getPopupMenuFont() override                              { return Fonts::of (fonts.label, 17.0f); }
    const Fonts& fonts;
};

class Knob final : public juce::Slider
{
public:
    Knob (const juce::String& name, const juce::String& help, const Fonts&);
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent& e) override { over = true;  repaint(); juce::Slider::mouseEnter (e); }
    void mouseExit (const juce::MouseEvent& e) override  { over = false; repaint(); juce::Slider::mouseExit (e); }
    bool lent = false;                   // the DAW is turning this one
private:
    const Fonts& fonts; bool over = false;
};

// plate: Load Sounds and Load MIDI Patterns, with what is loaded now. play: the two play buttons. plain: small words in a frame.
class Push final : public juce::Button
{
public:
    enum Kind { plate, play, plain, lamp };
    Push (const juce::String& text, const juce::String& help, Kind, const Fonts&);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void say (const juce::String& w) { if (w != loaded) { loaded = w; repaint(); } }
private:
    const Kind kind; juce::String loaded; const Fonts& fonts;
};

class Stage final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Stage (ContraptionProcessor&, const Fonts&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (laneAt (e.position) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    juce::String getTooltip() override;
    void tick();
    static int laneAt (juce::Point<float>);
    std::array<float, numLanes> glow {};
private:
    ContraptionProcessor& p; const Fonts& fonts;
};

struct DragSource : juce::Component, juce::SettableTooltipClient      // drags a MIDI file out of the window
{
    explicit DragSource (ContraptionProcessor& proc) : p (proc) {}
    void send (int part);                // -1 is the whole song
    static juce::File outbox() { return juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("The Contraption"); }
    ContraptionProcessor& p; bool sent = false; std::function<void (juce::String)> tell;
};

class Cards final : public DragSource
{
public:
    Cards (ContraptionProcessor& pr, const Fonts& f) : DragSource (pr), fonts (f) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { const int i = cardAt (e.position); if (i != over) { over = i; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    juce::String getTooltip() override;
    juce::Rectangle<float> card (int i) const;
    juce::Rectangle<float> plus (int i) const { auto r = card (i); return { r.getRight() - 27, r.getY() + 7, 20, 20 }; }
private:
    int cardAt (juce::Point<float>) const;
    void menu (int i);
    const Fonts& fonts; int over = -1, held = -1; std::unique_ptr<juce::FileChooser> chooser;
};

class Grid final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Grid (ContraptionProcessor& pr, const Fonts& f) : p (pr), fonts (f) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void tick();
    int laneAt (float y) const { return juce::jlimit (0, numLanes - 1, (int) (y / rowH())); }
    float rowH() const { return (float) getHeight() / (float) numLanes; }
    juce::Rectangle<float> cell (int step, int lane) const;
    int bar = 0, playStep = -1, dropLane = -1; bool follow = true;
    std::array<float, numLanes> glow {};
    static constexpr float left = 236;       // lamp, name, solo, mute, level, tuning, and then the steps
private:
    juce::String id (const char* what, int lane) const { return juce::String (what) + "_" + juce::String::charToString ((juce::juce_wchar) lanes[lane].code); }
    static constexpr float nameX = 25, soloX = 82, muteX = 99, levelX = 122, levelW = 48, tuneFrom = 178, tuneX = 189;
    int buttonAt (float x) const { return x >= soloX - 1 && x < soloX + 16 ? 1 : x >= muteX - 1 && x < muteX + 17 ? 2 : 0; }      // 1 solo, 2 mute
    juce::RangedAudioParameter* held() const { return p.apvts.getParameter (id (tuning ? "tune" : "level", sliding)); }
    int stepAt (float x) const;
    ContraptionProcessor& p; const Fonts& fonts; int sliding = -1, lastStep = -1, lastLane = -1, paintVel = 0; bool painting = false, tuning = false; float seen = 0, heldFrom = 0;
};

class SongStrip final : public DragSource
{
public:
    SongStrip (ContraptionProcessor& pr, const Fonts& f) : DragSource (pr), fonts (f) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void tick();
    juce::Rectangle<float> handle() const { return getLocalBounds().toFloat().removeFromRight (152).reduced (2); }
    bool wanted = false;                 // a card is being dragged over us
private:
    std::vector<juce::Rectangle<float>> tickets() const;
    int ticketAt (juce::Point<float>) const;
    const Fonts& fonts; float at = -1; int held = -1, target = -1;
};
}

class ContraptionEditor final : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::ChangeListener, private juce::Timer
{
public:
    explicit ContraptionEditor (ContraptionProcessor&);
    ~ContraptionEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    static constexpr int baseW = 1120, baseH = 720;

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int x, int y) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override;
    void refresh();
    void paintBack (juce::Graphics&);
    void soundsMenu();
    void patternsMenu();
    void tell (const juce::String& s) { news = s; newsLeft = 180; }
    static juce::Array<juce::File> foldersIn (const juce::File&, const juce::StringArray& except);

    struct Back final : juce::Component
    {
        ContraptionEditor* owner = nullptr;
        void paint (juce::Graphics& g) override { owner->paintBack (g); }
    };

    ContraptionProcessor& processor;
    tc::Fonts fonts;                  // before everything that draws with them
    tc::Look look { fonts };
    juce::Component content;             // laid out at baseW x baseH and scaled to the window
    Back back;
    juce::Path emblem;
    std::unique_ptr<ufx::PresetBar> presets;
    tc::Stage stage; tc::Cards cards; tc::Grid grid; tc::SongStrip strip;
    tc::Push sounds, patterns, playPart, playSong, earlier, later, follow, clear;
    std::vector<std::unique_ptr<tc::Knob>> knobs;
    juce::Label says, barWords, gridTitle;
    juce::String news; int newsLeft = 0; double lastTempo = 0;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tips { this, 700 };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<SA>> attachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContraptionEditor)
};
