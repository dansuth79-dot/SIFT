#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "StudioControls.h"

class SiftEditor;

//==============================================================================
class WaveView : public juce::Component, private juce::ChangeListener
{
public:
    explicit WaveView (SiftProcessor&);
    ~WaveView() override;
    void setSound (const SoundInfo* s);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

    std::function<void()> onDragOut;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }

    struct DragKey : public StudioKey
    {
        DragKey() : StudioKey ("DRAG TO TRACK", StudioKey::Style::small) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (! started && e.getDistanceFromDragStart() > 5) { started = true; if (onDrag) onDrag(); }
        }
        void mouseDown (const juce::MouseEvent& e) override { started = false; StudioKey::mouseDown (e); }
        std::function<void()> onDrag;
        bool started = false;
    };

    SiftProcessor& proc;
    juce::AudioThumbnailCache cache { 8 };
    juce::AudioThumbnail thumb;
    juce::File current;
    juce::String title, durText;
    DragKey dragKey;
};

//==============================================================================
class OverlayPanel : public juce::Component
{
public:
    enum class Mode { welcome, waiting, account, code };

    explicit OverlayPanel (SiftProcessor&);
    void show (Mode m);
    Mode getMode() const { return mode; }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Rectangle<int> card() const;

    SiftProcessor& proc;
    Mode mode = Mode::welcome;
    juce::TextEditor codeBox;
    StudioKey loginKey { "LOG IN WITH FREESOUND", StudioKey::Style::accent }, signupKey { "CREATE A FREE ACCOUNT" },
              cancelKey { "CANCEL" }, closeKey { "CLOSE" }, logoutKey { "LOG OUT" },
              finishKey { "FINISH LOGIN", StudioKey::Style::accent };

    // download folder (account panel)
    StudioKey changeFolderKey { "CHANGE...", StudioKey::Style::small }, openFolderKey { "OPEN", StudioKey::Style::small },
              defaultFolderKey { "USE DEFAULT", StudioKey::Style::small };
    StudioToggle subfolderToggle { "NEW FOLDER FOR EACH SEARCH" };
    juce::Rectangle<int> folderBox;
    std::unique_ptr<juce::FileChooser> chooser;
};

//==============================================================================
class SiftEditor : public juce::AudioProcessorEditor,
                   private juce::ListBoxModel,
                   private juce::ChangeListener,
                   private juce::Timer
{
public:
    explicit SiftEditor (SiftProcessor&);
    ~SiftEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseUp (const juce::MouseEvent&) override;

    void rowClicked (int row);
    void dragOut (int row);
    void getRow (int row);
    SiftProcessor& getProcessor() { return proc; }

private:
    int getNumRows() override;
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}
    juce::Component* refreshComponentForRow (int, bool, juce::Component*) override;
    void selectedRowsChanged (int lastRowSelected) override;
    void returnKeyPressed (int row) override { getRow (row); }

    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override;
    void refresh();
    void doSearch();
    void saveFilters();
    SearchFilters currentFilters() const;

    SiftProcessor& proc;

    StudioKey settingsKey { "", StudioKey::Style::normal }, searchKey { "SEARCH", StudioKey::Style::accent },
              clearKey { "CLEAR", StudioKey::Style::small };
    StudioKey typeKeys[3] { { "ANY", StudioKey::Style::normal, true }, { "LOOP", StudioKey::Style::normal, true },
                            { "ONE-SHOT", StudioKey::Style::normal, true } };
    StudioKnob lengthKnob { "LENGTH", StudioKnob::Mode::steps, 54 },
               bpmMinKnob { "BPM MIN", StudioKnob::Mode::bpmMin, 40 },
               bpmMaxKnob { "BPM MAX", StudioKnob::Mode::bpmMax, 40 },
               outputKnob { "OUTPUT", StudioKnob::Mode::db, 58 };
    StudioSelector keySel, noteSel;
    StudioToggle losslessToggle { "LOSSLESS ONLY" }, commercialToggle { "COMMERCIAL-SAFE" };
    juce::TextEditor searchBox;
    juce::ListBox list;
    WaveView wave;
    StudioKey playKey { "PLAY", StudioKey::Style::normal, true }, autoKey { "AUTO", StudioKey::Style::normal, true },
              getKey { "GET", StudioKey::Style::accent };
    OverlayPanel overlay;

    int typeIndex = 0;
    bool syncing = false, autoplay = true;

    // layout
    juce::Rectangle<int> filtersR, resultsR, waveR, infoR, searchR, footerR, pillR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SiftEditor)
};
