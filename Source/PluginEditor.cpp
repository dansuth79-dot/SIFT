#include "PluginEditor.h"

using namespace juce;

namespace
{
    const char* gearSvg = "M19.4 15a1.7 1.7 0 0 0 .3 1.8l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.7 1.7 0 0 0-1.8-.3 1.7 1.7 0 0 0-1 1.5V21a2 2 0 1 1-4 0v-.1a1.7 1.7 0 0 0-1.1-1.5 1.7 1.7 0 0 0-1.8.3l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1a1.7 1.7 0 0 0 .3-1.8 1.7 1.7 0 0 0-1.5-1H3a2 2 0 1 1 0-4h.1a1.7 1.7 0 0 0 1.5-1.1 1.7 1.7 0 0 0-.3-1.8l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1a1.7 1.7 0 0 0 1.8.3H9a1.7 1.7 0 0 0 1-1.5V3a2 2 0 1 1 4 0v.1a1.7 1.7 0 0 0 1 1.5 1.7 1.7 0 0 0 1.8-.3l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1a1.7 1.7 0 0 0-.3 1.8V9a1.7 1.7 0 0 0 1.5 1H21a2 2 0 1 1 0 4h-.1a1.7 1.7 0 0 0-1.5 1zM15 12a3 3 0 1 1-6 0 3 3 0 0 1 6 0z";

    StringArray keyNames()
    {
        StringArray k { "ANY" };
        for (auto n : { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" })
        {
            k.add (String (n) + " MAJ");
            k.add (String (n) + " MIN");
        }
        return k;
    }

    StringArray noteNames() { return { "ANY", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; }

    void styleEditor (TextEditor& te, float size)
    {
        te.setColour (TextEditor::backgroundColourId, Colours::transparentBlack);
        te.setColour (TextEditor::outlineColourId, Colours::transparentBlack);
        te.setColour (TextEditor::focusedOutlineColourId, Colours::transparentBlack);
        te.setColour (TextEditor::textColourId, Studio::scr);
        te.setColour (TextEditor::highlightColourId, Studio::accentScr.withAlpha (0.35f));
        te.setColour (CaretComponent::caretColourId, Studio::accentScr);
        te.setFont (Studio::ui (size));
        te.setJustification (Justification::centredLeft);
        te.setIndents (4, 0);
    }

    String secondsText (double d) { return String (d, d < 10 ? 2 : 1); }
}

//==============================================================================
class ResultRow : public Component
{
public:
    ResultRow (SiftEditor& e) : owner (e)
    {
        getKey.onClick = [this] { owner.getRow (row); };
        addChildComponent (getKey);
    }

    void update (int r, bool sel)
    {
        row = r;
        selected = sel;
        auto& sounds = owner.getProcessor().getSounds();
        const bool show = isPositiveAndBelow (row, sounds.size()) && ! sounds[row].hasOriginal() && ! sounds[row].downloading;
        getKey.setVisible (show);
        repaint();
    }

    void resized() override
    {
        getKey.setBounds (getWidth() - 14 - 52, (getHeight() - 26) / 2, 52, 26);
    }

    void paint (Graphics& g) override
    {
        auto& proc = owner.getProcessor();
        auto& sounds = proc.getSounds();
        if (! isPositiveAndBelow (row, sounds.size()))
            return;
        const auto& s = sounds.getReference (row);
        auto r = getLocalBounds().toFloat();

        if (selected)
        {
            g.setGradientFill (ColourGradient (Studio::accentScr.withAlpha (0.20f), 0.0f, 0.0f,
                                               Studio::accentScr.withAlpha (0.04f), r.getWidth(), 0.0f, false));
            g.fillRect (r);
            g.setColour (Studio::accentScr);
            g.fillRect (0.0f, 0.0f, 3.0f, r.getHeight());
        }
        else if (row % 2)
        {
            g.setColour (Colours::white.withAlpha (0.02f));
            g.fillRect (r);
        }

        auto area = getLocalBounds().reduced (14, 0);

        // play state
        auto icon = area.removeFromLeft (22).toFloat();
        g.setColour (selected ? Studio::accentScr : Studio::scrDim);
        if (selected && proc.isPreviewing())
        {
            const float cx = icon.getCentreX(), cy = icon.getCentreY();
            g.fillRoundedRectangle (cx - 7, cy - 2, 3, 8, 1);
            g.fillRoundedRectangle (cx - 1.5f, cy - 6, 3, 12, 1);
            g.fillRoundedRectangle (cx + 4, cy, 3, 6, 1);
        }
        else
        {
            Path tri;
            const float cx = icon.getCentreX(), cy = icon.getCentreY();
            tri.addTriangle (cx - 4, cy - 6, cx - 4, cy + 6, cx + 6, cy);
            g.fillPath (tri);
        }
        area.removeFromLeft (10);

        // mini waveform from the preview
        auto wr = area.removeFromLeft (80).toFloat().withSizeKeepingCentre (80.0f, 28.0f);
        g.setColour (selected ? Studio::accentScr : Colour (0xff5f646a));
        if (s.peaks.size() > 0)
        {
            const int n = s.peaks.size();
            for (int i = 0; i < n; ++i)
            {
                const float x = wr.getX() + 1.0f + i * (wr.getWidth() - 2.0f) / (float) (n - 1);
                const float h = jmax (1.4f, s.peaks[i] * (wr.getHeight() * 0.5f - 1.0f));
                g.fillRoundedRectangle (x - 0.8f, wr.getCentreY() - h, 1.6f, h * 2.0f, 0.8f);
            }
        }
        else
        {
            g.setColour (Studio::scrDim.withAlpha (0.4f));
            g.fillRect (wr.getX(), wr.getCentreY() - 0.5f, wr.getWidth(), 1.0f);
        }
        area.removeFromLeft (10);

        // status column
        auto status = area.removeFromRight (76);
        if (s.hasOriginal())
        {
            Studio::drawLed (g, Rectangle<float> (6, 6).withCentre ({ (float) status.getRight() - 50.0f, (float) status.getCentreY() }), true);
            g.setFont (Studio::ui (9.5f, true).withExtraKerningFactor (0.14f));
            g.setColour (Studio::accentScr);
            g.drawText ("READY", status, Justification::centredRight, false);
        }
        else if (s.downloading)
        {
            g.setFont (Studio::ui (9.0f, true).withExtraKerningFactor (0.14f));
            g.setColour (Studio::scrDim);
            g.drawText ("GETTING", status.withTrimmedBottom (14), Justification::bottomRight, false);
            auto bar = Rectangle<float> (60, 3).withPosition ((float) status.getRight() - 60.0f, (float) status.getCentreY() + 4.0f);
            g.setColour (Colours::white.withAlpha (0.08f));
            g.fillRoundedRectangle (bar, 1.5f);
            const float t = (float) (Time::getMillisecondCounter() % 1200) / 1200.0f;
            g.setColour (Studio::accentScr);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (0.25f + 0.75f * t)), 1.5f);
        }
        area.removeFromRight (10);

        // licence badge
        auto lic = area.removeFromRight (62).toFloat();
        const auto licText = s.licenceShort();
        const bool nc = licText == "BY-NC";
        g.setFont (Studio::mono (9.5f, true));
        auto badge = lic.withSizeKeepingCentre (Studio::textWidth (Studio::mono (9.5f, true), licText) + 12.0f, 18.0f).withX (lic.getX());
        g.setColour (nc ? Studio::accentScr : Colours::white.withAlpha (0.2f));
        g.drawRoundedRectangle (badge, 4.0f, 1.0f);
        g.setColour (nc ? Studio::accentScr : Studio::scrDim);
        g.drawText (licText, badge, Justification::centred, false);
        area.removeFromRight (8);

        // name + details
        auto text = area.toFloat();
        g.setFont (Studio::ui (13.0f, true));
        g.setColour (Studio::scr);
        g.drawText (s.name, text.removeFromTop (text.getHeight() * 0.52f).withTrimmedBottom (1.0f), Justification::bottomLeft, true);
        String meta = s.user + "  " + secondsText (s.duration) + " s  " + s.formatText();
        if (s.bpm > 0)            meta << "  " << (int) std::round (s.bpm) << " BPM";
        if (s.tonality.isNotEmpty()) meta << "  " << s.tonality;
        g.setFont (Studio::mono (10.5f));
        g.setColour (Studio::scrDim);
        g.drawText (meta, text.withTrimmedTop (3.0f), Justification::topLeft, true);
    }

    void mouseDown (const MouseEvent&) override  { dragging = false; owner.rowClicked (row); }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging && e.getDistanceFromDragStart() > 6) { dragging = true; owner.dragOut (row); }
    }
    void mouseDoubleClick (const MouseEvent&) override { owner.getRow (row); }

private:
    SiftEditor& owner;
    StudioKey getKey { "GET", StudioKey::Style::small };
    int row = -1;
    bool selected = false, dragging = false;
};

//==============================================================================
WaveView::WaveView (SiftProcessor& p) : proc (p), thumb (256, p.formatManager, cache)
{
    thumb.addChangeListener (this);
    dragKey.onDrag = [this] { if (onDragOut) onDragOut(); };
    Path grip;
    for (int x = 0; x < 2; ++x)
        for (int y = 0; y < 3; ++y)
            grip.addEllipse (x * 4.0f, y * 4.0f, 2.2f, 2.2f);
    addAndMakeVisible (dragKey);
}

WaveView::~WaveView() { thumb.removeChangeListener (this); }

void WaveView::setSound (const SoundInfo* s)
{
    auto f = s != nullptr ? s->playable() : File();
    title = s != nullptr ? s->name : String();
    durText = s != nullptr ? secondsText (s->duration) + " s" : String();
    dragKey.setVisible (s != nullptr);
    if (f != current)
    {
        current = f;
        if (f.existsAsFile()) thumb.setSource (new FileInputSource (f));
        else                  thumb.clear();
    }
    repaint();
}

void WaveView::resized()
{
    dragKey.setBounds (getWidth() - 14 - 124, getHeight() - 12 - 28, 124, 28);
}

void WaveView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    Studio::drawScreen (g, r, 12.0f);
    auto in = getLocalBounds().reduced (14, 12);

    if (title.isEmpty())
    {
        g.setFont (Studio::ui (12.0f));
        g.setColour (Studio::scrDim);
        g.drawText ("Pick a sound to see it here", getLocalBounds(), Justification::centred, false);
        return;
    }

    auto top = in.removeFromTop (18);
    g.setFont (Studio::mono (11.0f));
    g.setColour (Studio::scrDim);
    g.drawText (durText, top, Justification::centredRight, false);
    g.setFont (Studio::ui (12.0f, true));
    g.setColour (Studio::scr);
    g.drawText (title, top.withTrimmedRight (60), Justification::centredLeft, true);

    in.removeFromTop (6);
    auto wr = in.removeFromTop (92).toFloat();
    const double len = thumb.getTotalLength();
    const float frac = proc.getPlayFraction();

    if (len > 0.0)
    {
        g.setColour (Colour (0xff3f4348));
        thumb.drawChannels (g, wr.toNearestInt(), 0.0, len, 1.0f);
        if (frac >= 0.0f)
        {
            Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (wr.withWidth (wr.getWidth() * frac).toNearestInt());
            g.setColour (Studio::accentScr);
            thumb.drawChannels (g, wr.toNearestInt(), 0.0, len, 1.0f);
        }
        if (frac >= 0.0f)
        {
            const float x = wr.getX() + wr.getWidth() * frac;
            DropShadow (Studio::accentScr.withAlpha (0.6f), 8, {}).drawForRectangle (g, Rectangle<float> (x, wr.getY() - 4, 2, wr.getHeight() + 8).toNearestInt());
            g.setColour (Studio::scr);
            g.fillRect (x, wr.getY() - 4, 2.0f, wr.getHeight() + 8);
        }
    }
    else
    {
        g.setFont (Studio::ui (11.0f));
        g.setColour (Studio::scrDim);
        g.drawText ("Loading preview...", wr, Justification::centred, false);
    }

    auto bottom = in.removeFromBottom (28);
    g.setFont (Studio::mono (11.0f));
    g.setColour (Studio::scrDim);
    const double secs = len > 0.0 ? len : 0.0;
    g.drawText (String (frac >= 0.0f ? secs * frac : 0.0, 2) + " / " + String (secs, 2) + " s", bottom, Justification::centredLeft, false);
}

void WaveView::mouseUp (const MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    if (proc.isPreviewing()) proc.stopPreview();
    else                     proc.previewSelected();
}

//==============================================================================
OverlayPanel::OverlayPanel (SiftProcessor& p) : proc (p)
{
    styleEditor (codeBox, 14.0f);
    codeBox.onReturnKey = [this] { finishKey.triggerClick(); };
    addAndMakeVisible (codeBox);

    loginKey.onClick  = [this] { proc.connect(); show (Mode::waiting); };
    signupKey.onClick = []     { URL ("https://freesound.org/home/register/").launchInDefaultBrowser(); };
    cancelKey.onClick = [this] { proc.cancelLogin(); show (Mode::welcome); };
    closeKey.onClick  = [this] { setVisible (false); };
    logoutKey.onClick = [this] { proc.logout(); show (Mode::welcome); };
    finishKey.onClick = [this] { proc.finishLogin (codeBox.getText()); codeBox.clear(); show (Mode::waiting); };

    for (auto* b : { &loginKey, &signupKey, &cancelKey, &closeKey, &logoutKey, &finishKey })
        addAndMakeVisible (b);

    changeFolderKey.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Choose where SIFT saves downloaded sounds",
                                                 proc.getChosenFolder().isDirectory() ? proc.getChosenFolder()
                                                                                      : File::getSpecialLocation (File::userDocumentsDirectory));
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                              [this] (const FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f != File())
                                  {
                                      if (f.isDirectory() && f.hasWriteAccess())
                                      {
                                          proc.setChosenFolder (f);
                                          proc.setStatus ("Sounds you GET will now be saved to " + f.getFullPathName());
                                      }
                                      else
                                      {
                                          proc.setStatus ("SIFT can't save to that folder - pick another one.");
                                      }
                                  }
                                  resized();
                                  repaint();
                              });
    };
    openFolderKey.onClick = [this]
    {
        bool fb = false;
        auto root = proc.getDownloadRoot (fb);
        root.createDirectory();
        root.startAsProcess();
    };
    defaultFolderKey.onClick = [this]
    {
        proc.setChosenFolder ({});
        proc.setStatus ("Sounds you GET will be saved to " + proc.getDefaultFolder().getFullPathName());
        resized();
        repaint();
    };
    subfolderToggle.onClick = [this] { proc.setUsesSubfolders (subfolderToggle.getToggleState()); };

    for (auto* b : std::initializer_list<Component*> { &changeFolderKey, &openFolderKey, &defaultFolderKey, &subfolderToggle })
        addAndMakeVisible (b);
}

Rectangle<int> OverlayPanel::card() const
{
    const int h = mode == Mode::welcome ? 400 : (mode == Mode::code ? 260 : (mode == Mode::account ? 440 : 250));
    return getLocalBounds().withSizeKeepingCentre (560, h);
}

void OverlayPanel::show (Mode m)
{
    mode = m;
    resized();
    repaint();
    setVisible (true);
    toFront (true);
    if (m == Mode::code)
        codeBox.grabKeyboardFocus();
}

void OverlayPanel::paint (Graphics& g)
{
    g.fillAll (Colour (0xff1c1712).withAlpha (0.55f));
    auto c = card();
    Studio::drawPlate (g, c.toFloat(), 12.0f);
    g.setColour (Studio::accent);
    g.fillRoundedRectangle (c.toFloat().removeFromTop (3.0f), 1.5f);

    auto in = c.reduced (34, 28);

    if (mode == Mode::welcome)
    {
        g.setFont (Studio::wordmark (40.0f));
        g.setColour (Studio::ink);
        g.drawText ("SIFT", in.removeFromTop (46), Justification::centred, false);
        g.setFont (Studio::ui (10.0f, true).withExtraKerningFactor (0.24f));
        g.setColour (Studio::accentInk);
        g.drawText ("BY SWITCHKICKER", in.removeFromTop (18), Justification::centred, false);
        in.removeFromTop (18);
        g.setFont (Studio::ui (14.0f));
        g.setColour (Studio::ink);
        g.drawFittedText ("Search Freesound's library of sounds right inside your DAW.\n"
                          "Log in once with your free Freesound account and you're set.",
                          in.removeFromTop (48), Justification::centredTop, 3);
        g.setFont (Studio::ui (11.5f));
        g.setColour (Studio::inkDim);
        g.drawFittedText ("You log in on Freesound's own website. SIFT never sees your password.",
                          in.removeFromTop (22), Justification::centredTop, 2);
        return;
    }

    if (mode == Mode::waiting)
    {
        g.setFont (Studio::ui (17.0f, true));
        g.setColour (Studio::ink);
        g.drawText ("Finish logging in in your browser", in.removeFromTop (30), Justification::centred, false);
        g.setFont (Studio::ui (13.0f));
        g.setColour (Studio::inkDim);
        g.drawFittedText ("Log in on the Freesound page that just opened and click Authorize.\nSIFT picks it up automatically.",
                          in.removeFromTop (60), Justification::centredTop, 3);
        // little activity dots
        const int n = (int) (Time::getMillisecondCounter() / 300) % 4;
        for (int i = 0; i < 3; ++i)
            Studio::drawLed (g, Rectangle<float> (8, 8).withCentre ({ (float) c.getCentreX() - 18.0f + i * 18.0f, (float) in.getY() + 6.0f }), i < n);
        return;
    }

    if (mode == Mode::account)
    {
        g.setFont (Studio::ui (10.0f, true).withExtraKerningFactor (0.2f));
        g.setColour (Studio::inkDim);
        g.drawText ("FREESOUND ACCOUNT", in.removeFromTop (18), Justification::centredLeft, false);
        in.removeFromTop (8);
        g.setFont (Studio::ui (18.0f, true));
        g.setColour (Studio::ink);
        const auto user = proc.getUsername();
        g.drawText (user.isNotEmpty() ? "Logged in as " + user : "Logged in", in.removeFromTop (28), Justification::centredLeft, false);
        g.setFont (Studio::ui (12.5f));
        g.setColour (Studio::inkDim);
        g.drawFittedText (String (proc.downloadsToday()) + " of 500 originals downloaded today. Auditioning previews is unlimited.",
                          in.removeFromTop (40), Justification::topLeft, 2);

        // download folder
        in.removeFromTop (14);
        g.setColour (Studio::inkDim.withAlpha (0.25f));
        g.fillRect (in.removeFromTop (1));
        in.removeFromTop (14);
        g.setFont (Studio::ui (10.0f, true).withExtraKerningFactor (0.2f));
        g.setColour (Studio::inkDim);
        g.drawText ("SAVE DOWNLOADED SOUNDS TO", in.removeFromTop (18), Justification::centredLeft, false);

        Studio::drawScreen (g, folderBox.toFloat(), 7.0f);
        const auto chosen = proc.getChosenFolder();
        const bool custom = proc.isCustomFolder();
        const bool missing = custom && ! chosen.isDirectory();
        g.setFont (Studio::mono (12.0f));
        g.setColour (missing ? Studio::accentScr : Studio::scr);
        auto txt = folderBox.reduced (12, 0);
        auto path = chosen.getFullPathName();
        while (path.length() > 12 && Studio::textWidth (g.getCurrentFont(), path) > (float) txt.getWidth())
            path = "..." + path.substring (4);   // keep the end of long paths visible
        g.drawText (path, txt, Justification::centredLeft, false);

        auto note = Rectangle<int> (folderBox.getX(), folderBox.getBottom() + 6, folderBox.getWidth(), 18);
        g.setFont (Studio::ui (11.5f));
        g.setColour (missing ? Studio::accentInk : Studio::inkDim);
        g.drawText (missing ? "Not available right now (drive unplugged?) - sounds will go to the default folder until it's back."
                            : (custom ? "Your folder" : "Default folder (Documents\\Switchkicker\\SIFT)"),
                    note, Justification::centredLeft, true);

        g.setFont (Studio::mono (10.0f));
        g.setColour (Studio::inkDim.withAlpha (0.7f));
        g.drawText ("SIFT v" JucePlugin_VersionString, c.reduced (14, 10), Justification::bottomRight, false);
        return;
    }

    // code fallback
    g.setFont (Studio::ui (12.5f));
    g.setColour (Studio::inkDim);
    g.drawFittedText ("Log in and approve on the Freesound page that opened, then copy the code it shows and paste it here.",
                      in.removeFromTop (40), Justification::topLeft, 2);
    Studio::drawScreen (g, codeBox.getBounds().toFloat().expanded (6.0f, 2.0f), 7.0f);
}

void OverlayPanel::resized()
{
    auto c = card();
    auto in = c.reduced (34, 28);
    auto buttons = in.removeFromBottom (46);

    for (auto* b : std::initializer_list<Component*> { &loginKey, &signupKey, &cancelKey, &closeKey, &logoutKey, &finishKey, &codeBox,
                                                       &changeFolderKey, &openFolderKey, &defaultFolderKey, &subfolderToggle })
        b->setVisible (false);

    switch (mode)
    {
        case Mode::welcome:
        {
            auto row2 = buttons;
            auto row1 = in.removeFromBottom (58);
            loginKey.setBounds (row1.withSizeKeepingCentre (300, 52));
            loginKey.setVisible (true);
            signupKey.setBounds (row2.removeFromLeft (220).withHeight (40));
            closeKey.setBounds (row2.removeFromRight (100).withHeight (40));
            signupKey.setVisible (true);
            closeKey.setVisible (true);
            break;
        }
        case Mode::waiting:
            cancelKey.setBounds (buttons.withSizeKeepingCentre (140, 42));
            cancelKey.setVisible (true);
            break;
        case Mode::account:
        {
            auto f = in;
            f.removeFromTop (18 + 8 + 28 + 40 + 14 + 1 + 14 + 18 + 4);
            folderBox = f.removeFromTop (36);
            f.removeFromTop (30);
            auto row = f.removeFromTop (34);
            changeFolderKey.setBounds (row.removeFromLeft (120));
            row.removeFromLeft (8);
            openFolderKey.setBounds (row.removeFromLeft (80));
            row.removeFromLeft (8);
            defaultFolderKey.setBounds (row.removeFromLeft (130));
            f.removeFromTop (14);
            subfolderToggle.setBounds (f.removeFromTop (26).withWidth (300));
            subfolderToggle.setToggleState (proc.usesSubfolders(), dontSendNotification);
            for (auto* b : std::initializer_list<Component*> { &changeFolderKey, &openFolderKey, &subfolderToggle })
                b->setVisible (true);
            defaultFolderKey.setVisible (proc.isCustomFolder());   // only needed when a custom folder is set
        }
            closeKey.setBounds (buttons.removeFromRight (100));
            buttons.removeFromRight (10);
            logoutKey.setBounds (buttons.removeFromRight (110));
            closeKey.setVisible (true);
            logoutKey.setVisible (true);
            break;
        case Mode::code:
            in.removeFromTop (48);
            codeBox.setBounds (in.removeFromTop (30).reduced (6, 0));
            closeKey.setBounds (buttons.removeFromRight (100));
            buttons.removeFromRight (10);
            finishKey.setBounds (buttons.removeFromRight (170));
            for (auto* b : std::initializer_list<Component*> { &codeBox, &closeKey, &finishKey })
                b->setVisible (true);
            break;
    }
}

//==============================================================================
SiftEditor::SiftEditor (SiftProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keySel ("KEY", keyNames()), noteSel ("NOTE", noteNames()),
      wave (p), overlay (p)
{
    setWantsKeyboardFocus (true);

    settingsKey.setIcon (Drawable::parseSVGPath (gearSvg));
    settingsKey.setTitle ("Settings");
    settingsKey.onClick = [this] { overlay.show (proc.isConnected() ? OverlayPanel::Mode::account : OverlayPanel::Mode::welcome); };

    styleEditor (searchBox, 19.0f);
    searchBox.setTextToShowWhenEmpty ("Search sounds, e.g. glass smash", Studio::scrDim);
    searchBox.setText (proc.getLastQuery(), false);
    searchBox.onReturnKey = [this] { doSearch(); };
    searchBox.setTitle ("Search Freesound");

    searchKey.onClick = [this] { doSearch(); };

    // filters, restored from last time
    typeIndex = proc.getSetting ("fsKind", "0").getIntValue();
    for (int i = 0; i < 3; ++i)
    {
        typeKeys[i].onClick = [this, i] { typeIndex = i; saveFilters(); refresh(); };
        addAndMakeVisible (typeKeys[i]);
    }

    lengthKnob.setSteps ({ "2 s", "5 s", "10 s", "30 s", "ANY" });
    lengthKnob.setDefault (0.5);
    lengthKnob.setValue (proc.getSetting ("fsLenKnob", "0.5").getDoubleValue(), false);
    bpmMinKnob.setDefault (0.0);
    bpmMinKnob.setValue (proc.getSetting ("fsBpmMinKnob", "0").getDoubleValue(), false);
    bpmMaxKnob.setDefault (1.0);
    bpmMaxKnob.setValue (proc.getSetting ("fsBpmMaxKnob", "1").getDoubleValue(), false);
    for (auto* k : { &lengthKnob, &bpmMinKnob, &bpmMaxKnob })
        k->onChange = [this] (double) { saveFilters(); };

    keySel.setIndex (proc.getSetting ("fsKeyIdx", "0").getIntValue(), false);
    noteSel.setIndex (proc.getSetting ("fsNoteIdx", "0").getIntValue(), false);
    keySel.onChange = noteSel.onChange = [this] { saveFilters(); };

    losslessToggle.setToggleState (proc.getSetting ("fsLossless", "1").getIntValue() != 0, dontSendNotification);
    commercialToggle.setToggleState (proc.getSetting ("fsCommercial", "0").getIntValue() != 0, dontSendNotification);
    losslessToggle.onClick = commercialToggle.onClick = [this] { saveFilters(); };

    clearKey.onClick = [this]
    {
        typeIndex = 0;
        lengthKnob.setValue (0.5, false);
        bpmMinKnob.setValue (0.0, false);
        bpmMaxKnob.setValue (1.0, false);
        keySel.setIndex (0, false);
        noteSel.setIndex (0, false);
        commercialToggle.setToggleState (false, dontSendNotification);
        saveFilters();
        refresh();
    };

    outputKnob.attach (*proc.volume);
    outputKnob.setDefault (36.0 / 42.0);

    list.setModel (this);
    list.setRowHeight (52);
    list.setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    list.setColour (ListBox::outlineColourId, Colours::transparentBlack);
    list.getVerticalScrollBar().setColour (ScrollBar::thumbColourId, Studio::scrDim.withAlpha (0.4f));
    list.setTitle ("Results");

    wave.onDragOut = [this] { dragOut (proc.getSelected()); };

    autoplay = proc.getSetting ("autoplay", "1").getIntValue() != 0;
    playKey.onClick = [this] { if (proc.isPreviewing()) proc.stopPreview(); else proc.previewSelected(); list.grabKeyboardFocus(); };
    autoKey.onClick = [this] { autoplay = ! autoplay; proc.setSetting ("autoplay", autoplay ? 1 : 0); refresh(); list.grabKeyboardFocus(); };
    getKey.onClick  = [this] { getRow (proc.getSelected()); list.grabKeyboardFocus(); };

    for (auto* c : std::initializer_list<Component*> { &settingsKey, &searchBox, &searchKey, &clearKey, &lengthKnob,
                                                       &bpmMinKnob, &bpmMaxKnob, &keySel, &noteSel, &losslessToggle,
                                                       &commercialToggle, &list, &wave, &playKey, &autoKey, &getKey, &outputKnob })
        addAndMakeVisible (c);
    addChildComponent (overlay);

    proc.addChangeListener (this);
    setSize (1120, 720);
    refresh();
    startTimerHz (30);

    if (! proc.canSearch())
        overlay.show (OverlayPanel::Mode::welcome);
}

SiftEditor::~SiftEditor()
{
    proc.removeChangeListener (this);
    list.setModel (nullptr);
}

//==============================================================================
void SiftEditor::saveFilters()
{
    proc.setSetting ("fsKind", typeIndex);
    proc.setSetting ("fsLenKnob", lengthKnob.getValue());
    proc.setSetting ("fsBpmMinKnob", bpmMinKnob.getValue());
    proc.setSetting ("fsBpmMaxKnob", bpmMaxKnob.getValue());
    proc.setSetting ("fsKeyIdx", keySel.getIndex());
    proc.setSetting ("fsNoteIdx", noteSel.getIndex());
    proc.setSetting ("fsLossless", losslessToggle.getToggleState() ? 1 : 0);
    proc.setSetting ("fsCommercial", commercialToggle.getToggleState() ? 1 : 0);
}

SearchFilters SiftEditor::currentFilters() const
{
    SearchFilters f;
    f.query = searchBox.getText().trim();
    static const double lens[] = { 2.0, 5.0, 10.0, 30.0, 0.0 };
    f.maxLength = lens[jlimit (0, 4, lengthKnob.getStepIndex())];
    f.lossless = losslessToggle.getToggleState();
    f.commercialSafe = commercialToggle.getToggleState();
    const auto bmin = bpmMinKnob.getReadout(), bmax = bpmMaxKnob.getReadout();
    f.bpmMin = bmin == "ANY" ? 0 : bmin.getIntValue();
    f.bpmMax = bmax == "ANY" ? 0 : bmax.getIntValue();
    if (keySel.getIndex() > 0)
    {
        auto k = keySel.getText();
        f.tonality = k.upToFirstOccurrenceOf (" ", false, false) + (k.endsWith ("MIN") ? " minor" : " major");
    }
    if (noteSel.getIndex() > 0)
        f.note = noteSel.getText();
    f.kind = typeIndex == 1 ? "loop" : (typeIndex == 2 ? "oneshot" : "any");
    return f;
}

void SiftEditor::doSearch()
{
    saveFilters();
    if (! proc.canSearch())
    {
        overlay.show (OverlayPanel::Mode::welcome);
        return;
    }
    proc.search (currentFilters());
    list.grabKeyboardFocus();
}

//==============================================================================
void SiftEditor::paint (Graphics& g)
{
    Studio::drawChassis (g, getLocalBounds());
    Studio::drawScrew (g, { 11.5f, 11.5f }, 35.0f);
    Studio::drawScrew (g, { 1108.5f, 11.5f }, -20.0f);
    Studio::drawScrew (g, { 11.5f, 708.5f }, 70.0f);
    Studio::drawScrew (g, { 1108.5f, 708.5f }, 10.0f);

    // brand
    g.setFont (Studio::wordmark (30.0f));
    g.setColour (Colours::white.withAlpha (0.8f));
    g.drawText ("SIFT", 22, 19, 140, 34, Justification::centredLeft, false);
    g.setColour (Studio::ink);
    g.drawText ("SIFT", 22, 18, 140, 34, Justification::centredLeft, false);
    const float wmW = Studio::textWidth (Studio::wordmark (30.0f), "SIFT");
    const int divX = 22 + (int) wmW + 12;
    g.setColour (Colours::black.withAlpha (0.15f));
    g.fillRect (divX, 26, 1, 18);
    g.setFont (Studio::ui (10.0f, true).withExtraKerningFactor (0.24f));
    g.setColour (Studio::accentInk);
    g.drawText ("BY SWITCHKICKER", divX + 14, 26, 200, 18, Justification::centredLeft, false);
    g.setFont (Studio::italic (11.0f));
    g.setColour (Studio::inkDim);
    g.drawText ("Powered by Freesound", 22, 50, 200, 14, Justification::centredLeft, false);

    // connection pill
    Studio::drawScreen (g, pillR.toFloat(), 17.0f);
    {
        auto pr = pillR.reduced (14, 0);
        Studio::drawLed (g, Rectangle<float> (7, 7).withCentre ({ (float) pr.getX() + 3.5f, (float) pr.getCentreY() }), false);
        if (proc.isConnected())
        {
            Path dot; dot.addEllipse (Rectangle<float> (7, 7).withCentre ({ (float) pr.getX() + 3.5f, (float) pr.getCentreY() }));
            DropShadow (Studio::ok.withAlpha (0.8f), 6, {}).drawForPath (g, dot);
            g.setColour (Studio::ok);
            g.fillPath (dot);
        }
        pr.removeFromLeft (16);
        g.setFont (Studio::mono (11.0f));
        g.setColour (Studio::scr);
        const String name = proc.isLoggingIn() ? "CONNECTING..." : (proc.isConnected() ? "FREESOUND" : "NOT CONNECTED");
        g.drawText (name, pr, Justification::centredLeft, false);
        g.setColour (Studio::scrDim);
        String right = proc.getUsername();
        right << (right.isNotEmpty() ? "   " : "") << proc.downloadsToday() << " / 500 today";
        g.drawText (right, pr, Justification::centredRight, false);
    }

    // search well
    Studio::drawScreen (g, searchR.toFloat(), 11.0f);
    {
        Path mag;
        mag.addEllipse (0, 0, 14, 14);
        mag.startNewSubPath (12.5f, 12.5f);
        mag.lineTo (18, 18);
        g.setColour (Studio::scrDim);
        g.strokePath (mag, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded),
                      AffineTransform::translation ((float) searchR.getX() + 18.0f, (float) searchR.getCentreY() - 9.0f));
        g.setFont (Studio::mono (11.0f));
        const int shown = proc.getSounds().size(), total = proc.getTotalResults();
        const String count = proc.isSearching()    ? "SEARCHING..."
                           : proc.isLoadingMore()  ? String (shown) + " OF " + String (total) + "  -  LOADING MORE..."
                           : total > shown         ? String (shown) + " OF " + String (total) + " RESULTS"
                           : total > 0             ? String (total) + " RESULTS" : String();
        g.drawText (count, searchR.reduced (18, 0), Justification::centredRight, false);
    }

    // filters plate
    Studio::drawPlate (g, filtersR.toFloat(), 12.0f);
    Studio::drawSectionLabel (g, "FILTERS", { filtersR.getX() + 16, filtersR.getY() + 18, 100, 14 });
    Studio::drawSectionLabel (g, "TYPE", { filtersR.getX() + 16, filtersR.getY() + 48, 100, 14 });
    {
        auto tray = Rectangle<float> ((float) filtersR.getX() + 16, (float) filtersR.getY() + 66, (float) filtersR.getWidth() - 32, 44);
        g.setColour (Studio::tray);
        g.fillRoundedRectangle (tray, 8.0f);
        Path p; p.addRoundedRectangle (tray, 8.0f);
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (p);
        Path inv; inv.addRectangle (tray.expanded (10)); inv.addRoundedRectangle (tray, 8.0f); inv.setUsingNonZeroWinding (false);
        DropShadow (Studio::shadow.withAlpha (0.4f), 4, { 0, 1 }).drawForPath (g, inv);
    }

    // results screen
    Studio::drawScreen (g, resultsR.toFloat(), 12.0f);
    {
        auto hdr = resultsR.withHeight (32).reduced (14, 0);
        g.setFont (Studio::ui (9.0f, true).withExtraKerningFactor (0.18f));
        g.setColour (Studio::scrDim);
        hdr.removeFromLeft (32);
        g.drawText ("WAVE", hdr.removeFromLeft (90), Justification::centredLeft, false);
        g.drawText ("ORIGINAL", hdr.removeFromRight (76), Justification::centredRight, false);
        hdr.removeFromRight (10);
        g.drawText ("LICENCE", hdr.removeFromRight (62), Justification::centredLeft, false);
        g.drawText ("SOUND", hdr, Justification::centredLeft, false);
        g.setColour (Colours::white.withAlpha (0.06f));
        g.fillRect (resultsR.getX() + 1, resultsR.getY() + 32, resultsR.getWidth() - 2, 1);

        if (proc.getSounds().isEmpty())
        {
            g.setFont (Studio::ui (13.0f));
            g.setColour (Studio::scrDim);
            g.drawText (proc.isSearching() ? "Searching Freesound..." : "Type what you're after and hit SEARCH.",
                        resultsR.withTrimmedTop (32), Justification::centred, false);
        }
    }

    // info plate
    Studio::drawPlate (g, infoR.toFloat(), 12.0f);
    {
        auto in = infoR.reduced (16, 14);
        const int sel = proc.getSelected();
        if (isPositiveAndBelow (sel, proc.getSounds().size()))
        {
            const auto& s = proc.getSounds().getReference (sel);
            g.setFont (Studio::ui (14.0f, true));
            g.setColour (Studio::ink);
            g.drawFittedText (s.name, in.removeFromTop (38), Justification::topLeft, 2);
            g.setFont (Studio::mono (11.0f));
            g.setColour (Studio::inkDim);
            g.drawText ("by " + s.user + "  " + s.formatText(), in.removeFromTop (16), Justification::centredLeft, true);
            in.removeFromTop (10);

            auto licRow = in.removeFromTop (48);
            const auto lic = s.licenceShort();
            auto badge = Rectangle<float> (Studio::textWidth (Studio::mono (9.5f, true), lic) + 12.0f, 18.0f)
                             .withPosition ((float) licRow.getX(), (float) licRow.getY());
            g.setColour (Colours::black.withAlpha (0.3f));
            g.drawRoundedRectangle (badge, 4.0f, 1.0f);
            g.setFont (Studio::mono (9.5f, true));
            g.setColour (Studio::ink);
            g.drawText (lic, badge, Justification::centred, false);
            g.setFont (Studio::ui (11.5f));
            g.setColour (Studio::inkDim);
            g.drawFittedText (s.licenceNote(), licRow.withTrimmedLeft ((int) badge.getWidth() + 8), Justification::topLeft, 3);

            in.removeFromTop (4);
            g.setFont (Studio::ui (11.0f));
            g.drawText (s.hasOriginal() ? "Original: " + s.original.getFileName()
                                        : (s.downloading ? "Getting the original..." : "Preview only - hit GET to keep it"),
                        in.removeFromTop (16), Justification::centredLeft, true);
        }

        auto midi = Rectangle<int> (infoR.getX() + 16, infoR.getBottom() - 54, 150, 40);
        Studio::drawLed (g, Rectangle<float> (6, 6).withPosition ((float) midi.getX(), (float) midi.getY() + 4.0f), false);
        Studio::drawSectionLabel (g, "MIDI IN", midi.withTrimmedLeft (13).withHeight (14));
        g.setFont (Studio::ui (11.0f));
        g.setColour (Studio::inkDim);
        g.drawText ("C3 plays at original pitch", midi.withTrimmedTop (20), Justification::topLeft, false);
    }

    // footer
    Studio::drawScreen (g, footerR.toFloat(), 8.0f);
    {
        auto fr = footerR.reduced (14, 0);
        g.setFont (Studio::mono (10.5f));
        g.setColour (proc.getStatus().startsWith ("Download failed") || proc.getStatus().contains ("refused") ? Studio::accentScr : Studio::scrDim);
        g.drawText (proc.getStatus(), fr.withTrimmedRight (300), Justification::centredLeft, true);
        g.setColour (Studio::scrDim);
        g.drawText (CharPointer_UTF8 ("\xe2\x86\x91 \xe2\x86\x93 audition   SPACE play   ENTER get"), fr, Justification::centredRight, false);
    }
}

void SiftEditor::resized()
{
    overlay.setBounds (getLocalBounds());

    pillR = { 1098 - 38 - 12 - 300, 23, 300, 34 };
    settingsKey.setBounds (1098 - 38, 20, 38, 42);

    searchR = { 22, 76, 1098 - 138 - 12 - 22, 56 };
    searchBox.setBounds (searchR.getX() + 46, searchR.getY() + 8, searchR.getWidth() - 46 - 120, 40);
    searchKey.setBounds (1098 - 138, 76, 138, 60);

    filtersR = { 22, 146, 214, 514 };
    resultsR = { 252, 146, 1098 - 300 - 16 - 252, 514 };
    waveR    = { 798, 146, 300, 170 };
    infoR    = { 798, 146 + 170 + 12 + 52 + 12, 300, 0 };
    infoR.setBottom (660);
    footerR  = { 22, 674, 1076, 30 };

    clearKey.setBounds (filtersR.getRight() - 16 - 56, filtersR.getY() + 13, 56, 24);

    auto tray = Rectangle<int> (filtersR.getX() + 20, filtersR.getY() + 70, filtersR.getWidth() - 40, 38);
    const int tw = (tray.getWidth() - 8) / 3;
    for (int i = 0; i < 3; ++i)
        typeKeys[i].setBounds (tray.getX() + i * (tw + 4), tray.getY() - 2, tw, 42);

    auto ls = StudioKnob::preferredSize (54);
    lengthKnob.setBounds (filtersR.getCentreX() - ls.x / 2, filtersR.getY() + 114, ls.x, ls.y);
    auto bs = StudioKnob::preferredSize (40);
    bpmMinKnob.setBounds (filtersR.getX() + 14, filtersR.getY() + 226, bs.x, bs.y);
    bpmMaxKnob.setBounds (filtersR.getRight() - 14 - bs.x, filtersR.getY() + 226, bs.x, bs.y);

    const int selW = (filtersR.getWidth() - 32 - 10) / 2;
    keySel.setBounds (filtersR.getX() + 16, filtersR.getY() + 336, selW, 49);
    noteSel.setBounds (filtersR.getX() + 16 + selW + 10, filtersR.getY() + 336, selW, 49);

    losslessToggle.setBounds (filtersR.getX() + 16, filtersR.getY() + 398, filtersR.getWidth() - 32, 26);
    commercialToggle.setBounds (filtersR.getX() + 16, filtersR.getY() + 430, filtersR.getWidth() - 32, 26);

    list.setBounds (resultsR.getX() + 1, resultsR.getY() + 33, resultsR.getWidth() - 2, resultsR.getHeight() - 34);

    wave.setBounds (waveR);
    const int kw = (300 - 20) / 3;
    playKey.setBounds (798, waveR.getBottom() + 12, kw, 52);
    autoKey.setBounds (798 + kw + 10, waveR.getBottom() + 12, kw, 52);
    getKey.setBounds (798 + 2 * (kw + 10), waveR.getBottom() + 12, kw, 52);

    auto os = StudioKnob::preferredSize (58);
    outputKnob.setBounds (infoR.getRight() - 8 - os.x, infoR.getBottom() - 6 - os.y, os.x, os.y);
}

//==============================================================================
void SiftEditor::refresh()
{
    for (int i = 0; i < 3; ++i)
        typeKeys[i].setLatched (i == typeIndex);

    autoKey.setLatched (autoplay);

    const int sel = proc.getSelected();
    const auto& sounds = proc.getSounds();
    const bool has = isPositiveAndBelow (sel, sounds.size());

    {
        const ScopedValueSetter<bool> svs (syncing, true);
        list.updateContent();
        if (has) list.selectRow (sel, false, true);
        else     list.deselectAllRows();
    }
    list.repaint();

    wave.setSound (has ? &sounds.getReference (sel) : nullptr);
    playKey.setEnabled (has);

    if (has)
    {
        const auto& s = sounds.getReference (sel);
        getKey.setButtonText (s.hasOriginal() ? "GOT IT" : (s.downloading ? "GETTING..." : "GET"));
        getKey.setEnabled (! s.hasOriginal() && ! s.downloading);
    }
    else
    {
        getKey.setButtonText ("GET");
        getKey.setEnabled (false);
    }

    settingsKey.setEnabled (true);
    if (proc.consumeNeedCode())
        overlay.show (OverlayPanel::Mode::code);

    // the login panel follows the login state
    if (overlay.isVisible())
    {
        const auto m = overlay.getMode();
        if (m == OverlayPanel::Mode::waiting && ! proc.isLoggingIn())
        {
            if (proc.isConnected()) overlay.setVisible (false);
            else                    overlay.show (OverlayPanel::Mode::welcome);
        }
    }

    repaint();
}

void SiftEditor::timerCallback()
{
    const bool prev = proc.isPreviewing();
    playKey.setLatched (prev);
    playKey.setButtonText (prev ? "STOP" : "PLAY");
    wave.repaint();
    if (overlay.isVisible() && overlay.getMode() == OverlayPanel::Mode::waiting)
        overlay.repaint();

    // endless scroll: fetch the next page when the list gets near its end
    if (proc.canLoadMore())
    {
        const int rows = getNumRows();
        const int lastVisible = list.getRowContainingPosition (10, list.getHeight() - 4);
        if (lastVisible < 0 || lastVisible >= rows - 6 || proc.getSelected() >= rows - 3)
            proc.loadMore();
    }

    bool anyDownloading = false;
    for (auto& s : proc.getSounds())
        anyDownloading = anyDownloading || s.downloading;
    if (anyDownloading || prev)
        list.repaint();
}

//==============================================================================
int SiftEditor::getNumRows() { return proc.getSounds().size(); }

Component* SiftEditor::refreshComponentForRow (int row, bool selected, Component* existing)
{
    auto* r = dynamic_cast<ResultRow*> (existing);
    if (r == nullptr)
    {
        delete existing;
        r = new ResultRow (*this);
    }
    r->update (row, selected);
    return r;
}

void SiftEditor::selectedRowsChanged (int last)
{
    if (syncing || last < 0 || last == proc.getSelected())
        return;
    proc.selectSound (last);
    if (autoplay)
        proc.previewSelected();
}

void SiftEditor::rowClicked (int row)
{
    list.grabKeyboardFocus();
    if (row != proc.getSelected())
        proc.selectSound (row);
    proc.previewSelected();
}

void SiftEditor::getRow (int row)
{
    if (row != proc.getSelected())
        proc.selectSound (row);
    if (proc.getOriginal (row))
        proc.setStatus ("Already got that one - drag it onto a track.");
}

void SiftEditor::dragOut (int row)
{
    const auto& sounds = proc.getSounds();
    if (! isPositiveAndBelow (row, sounds.size()))
        return;

    const auto& s = sounds.getReference (row);
    if (! s.hasOriginal())
    {
        proc.setStatus (s.downloading ? "Still getting the original - drag again when it says READY."
                                      : "Hit GET first for the full-quality original, then drag it.");
        return;
    }
    DragAndDropContainer::performExternalDragDropOfFiles ({ s.original.getFullPathName() }, false, this);
}

void SiftEditor::mouseUp (const MouseEvent& e)
{
    if (pillR.contains (e.getPosition()))
        overlay.show (proc.isConnected() ? OverlayPanel::Mode::account : OverlayPanel::Mode::welcome);
}

bool SiftEditor::keyPressed (const KeyPress& key)
{
    if (searchBox.hasKeyboardFocus (false) || overlay.isVisible())
        return false;

    if (key == KeyPress::spaceKey)
    {
        if (proc.isPreviewing()) proc.stopPreview();
        else                     proc.previewSelected();
        return true;
    }
    if (key == KeyPress::returnKey)
    {
        getRow (proc.getSelected());
        return true;
    }
    return false;
}
