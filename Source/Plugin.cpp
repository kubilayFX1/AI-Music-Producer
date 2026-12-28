#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Model.h"
#include "PianoRoll.h"

using ui::T;

// VST3 Instrument/Generator: MIDI enters this processor and audio leaves it.
// The actual sound engine is not implemented yet, so the output is silent.
class Processor : public juce::AudioProcessor
{
public:
    Processor()
        : AudioProcessor (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo()))
    {
    }

    Project project;
    OfflineEngine engine;
    std::atomic<double> hostBpm { 0.0 };

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}

    void processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override
    {
        juce::ignoreUnused (midi);
        // An instrument must not pass through or alter another track's input.
        // Until a sound engine is added, produce silence safely.
        audio.clear();

        double bpm = 0.0;
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition())
                if (auto b = pos->getBpm())
                    bpm = *b;
        hostBpm = bpm;
    }

    const juce::String getName() const override { return "AI Music Producer"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& data) override
    {
        if (auto xml = project.save().createXml())
            copyXmlToBinary (*xml, data);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            project.load (juce::ValueTree::fromXml (*xml));
    }
};

struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::TextButton::buttonColourId, ui::raised);
        setColour (juce::TextButton::textColourOffId, ui::text);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool over, bool) override
    {
        auto r = button.getLocalBounds().toFloat().reduced (1);
        const bool on = button.getToggleState();
        if (button.getRadioGroupId() == 0 || on || over)
        {
            g.setColour (on ? ui::raised : ui::raised.withAlpha (button.isEnabled() ? 1.0f : 0.45f));
            g.fillRoundedRectangle (r, 4);
        }
        if (on)
        {
            g.setGradientFill ({ ui::cyan, 0, 0, ui::violet, r.getWidth(), 0, false });
            g.fillRect (r.removeFromBottom (2));
        }
    }
};

struct Splitter : juce::Component
{
    int& width;
    int direction, start = 0, low, high;
    std::function<void()> changed;

    Splitter (int& w, int dir, int lo, int hi)
        : width (w), direction (dir), low (lo), high (hi)
    {
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (isMouseOverOrDragging() ? ui::violet : ui::line);
    }

    void mouseDown (const juce::MouseEvent&) override { start = width; }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        width = juce::jlimit (low, high, start + direction * event.getDistanceFromDragStartX());
        if (changed)
            changed();
    }
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor& processor)
        : AudioProcessorEditor (processor),
          proc (processor),
          roll (processor.project),
          leftSplit (processor.project.leftW, 1, 170, 320),
          rightSplit (processor.project.rightW, -1, 200, 360)
    {
        setLookAndFeel (&look);

        const char* names[] = { "ANALYZER", "STEMS", "MELODY", "DRUMS", "BASS", "ARRANGEMENT", "AI ASSISTANT" };
        for (int i = 0; i < 7; ++i)
        {
            tabs[i].setButtonText (names[i]);
            tabs[i].setRadioGroupId (1);
            tabs[i].setClickingTogglesState (true);
            tabs[i].onClick = [this, i]
            {
                if (tabs[i].getToggleState())
                    select (i);
            };
            addAndMakeVisible (tabs[i]);
        }

        for (auto* button : { &load, &play, &stop, &send })
        {
            button->setEnabled (false);
            addAndMakeVisible (button);
        }

        addAndMakeVisible (addNote);
        addNote.setButtonText (T ("Nota Ekle"));
        addNote.onClick = [this] { roll.addNote(); };

        load.setButtonText (T ("Referans yükle (Faz 2’de)"));
        play.setButtonText (T ("Çal"));
        stop.setButtonText ("Durdur");
        send.setButtonText (T ("Gönder"));

        roll.onHover = [this] (const juce::String& message)
        {
            hover = message;
            repaint();
        };

        leftSplit.changed = rightSplit.changed = [this]
        {
            resized();
            repaint();
        };

        addChildComponent (roll);
        addAndMakeVisible (leftSplit);
        addAndMakeVisible (rightSplit);

        select (proc.project.tab);
        setResizable (true, true);
        setResizeLimits (980, 600, 1920, 1200);
        setSize (1200, 720);
        startTimerHz (4);
    }

    ~Editor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        using namespace ui;
        g.fillAll (panel);
        g.setColour (ink);
        g.fillRect (0, 0, getWidth(), 48);
        g.fillRect (0, getHeight() - 52, getWidth(), 52);
        g.setGradientFill ({ violet, 0, 0, cyan.withAlpha (0.0f), (float) getWidth(), 0, false });
        g.fillRect (0, 47, getWidth(), 1);
        g.fillRect (0, getHeight() - 52, getWidth(), 1);

        g.setColour (text);
        g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
        g.drawText ("AI Music Producer", 16, 0, 180, 48, juce::Justification::centredLeft);

        heading (g, "Referans", left.withHeight (36));
        g.setColour (dim);
        g.setFont (13.0f);
        g.drawFittedText (T ("Henüz referans dosyası yok.\n\nDosya yükleme ve analiz katmanları Faz 2’de eklenecek."),
                          left.reduced (14).withTrimmedTop (80), juce::Justification::topLeft, 8, 1.0f);

        heading (g, "AI Assistant", right.withHeight (36));
        g.setColour (proc.engine.isConnected() ? cyan : violet);
        g.fillEllipse ((float) right.getX() + 14, (float) right.getY() + 49, 7, 7);
        g.setColour (text);
        g.setFont (13.0f);
        g.drawText (T ("AI motoru bağlı değil"), right.getX() + 28, right.getY() + 42,
                    right.getWidth() - 36, 20, juce::Justification::centredLeft);

        g.setColour (dim);
        g.drawFittedText (T ("Öneriler, motor ve analiz eklendiğinde burada görünecek."),
                          right.reduced (14).withTrimmedTop (66), juce::Justification::topLeft, 6, 1.0f);

        heading (g, layerTitle, centre.withHeight (36));
        g.setFont (13.0f);
        if (roll.isVisible())
        {
            g.setColour (hover.isEmpty() ? dim : cyan);
            g.drawText (hover.isEmpty()
                            ? T ("Çift tık: ekle · Sağ tık: sil · Ctrl+tekerlek: yakınlaştır · Shift+tekerlek: kaydır")
                            : hover,
                        centre.withHeight (36).withTrimmedLeft (110).reduced (10, 0),
                        juce::Justification::centredRight);
        }
        else
        {
            g.setColour (dim);
            g.drawFittedText (emptyText, centre.reduced (40), juce::Justification::centred, 5);
        }

        const double bpm = proc.hostBpm;
        g.setColour (text);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawText (bpm > 0 ? juce::String (bpm, 1) + " BPM" : T ("— BPM"),
                    190, getHeight() - 52, 120, 52, juce::Justification::centredLeft);
        g.setColour (dim);
        g.setFont (13.0f);
        g.drawText (T ("Ton: analiz yok      Ses motoru henüz eklenmedi"),
                    320, getHeight() - 52, 400, 52, juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto bounds = getLocalBounds();
        auto top = bounds.removeFromTop (48).withTrimmedLeft (200);
        const int widths[] = { 100, 76, 84, 76, 66, 128, 120 };
        for (int i = 0; i < 7; ++i)
            tabs[i].setBounds (top.removeFromLeft (widths[i]).reduced (0, 8));

        auto bottom = bounds.removeFromBottom (52).reduced (12, 11);
        play.setBounds (bottom.removeFromLeft (70));
        bottom.removeFromLeft (6);
        stop.setBounds (bottom.removeFromLeft (80));

        left = bounds.removeFromLeft (proc.project.leftW);
        leftSplit.setBounds (bounds.removeFromLeft (4));
        right = bounds.removeFromRight (proc.project.rightW);
        rightSplit.setBounds (bounds.removeFromRight (4));
        centre = bounds;

        load.setBounds (left.reduced (12, 0).withY (left.getY() + 44).withHeight (32));
        send.setBounds (right.reduced (12).removeFromBottom (32));
        roll.setBounds (centre.withTrimmedTop (36));

        addNote.setVisible (shownTab >= 2 && shownTab <= 4);
        addNote.setBounds (centre.getRight() - 110, centre.getY() + 2, 98, 30);
    }

private:
    Processor& proc;
    Look look;
    PianoRoll roll;
    Splitter leftSplit, rightSplit;
    juce::TextButton tabs[7], load, play, stop, send, addNote;
    juce::Rectangle<int> left, centre, right;
    juce::String layerTitle, emptyText, hover;
    int shownTab = -1;

    static void heading (juce::Graphics& g, const juce::String& title, juce::Rectangle<int> area)
    {
        g.setColour (ui::text);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (title, area.reduced (14, 0), juce::Justification::centredLeft);
        g.setColour (ui::line);
        g.fillRect (area.removeFromBottom (1));
    }

    void select (int index)
    {
        proc.project.tab = shownTab = index;
        tabs[index].setToggleState (true, juce::dontSendNotification);

        const char* titles[] = { "Analiz", "Stem’ler", "Melodi", "Davul", "Bass", "Düzenleme", "AI Assistant" };
        const char* empty[] = {
            "Ses analizi henüz yok.\nBPM, ton ve akor tespiti Faz 2 ve 3’te eklenecek.",
            "Stem ayırma henüz yok.\nFaz 8’de eklenecek.",
            "", "", "",
            "Arrangement araçları henüz yok.\nFaz 10’da eklenecek.",
            "AI sohbeti henüz yok.\nÖnce yerel motor bağlantısı kurulacak."
        };

        layerTitle = T (titles[index]);
        emptyText = T (empty[index]);
        hover = {};
        roll.setVisible (index >= 2 && index <= 4);
        roll.layer = juce::jlimit (0, 2, index - 2);
        repaint();
    }

    void timerCallback() override
    {
        if (shownTab != proc.project.tab)
        {
            select (proc.project.tab);
            resized();
        }
        repaint (0, getHeight() - 52, getWidth(), 52);
    }
};

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
