#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

using namespace juce;

namespace
{
Font titleFont (float h) { return Font (FontOptions ("Impact", h, Font::plain)); }

void drawOwl (Graphics& g, Rectangle<float> r)
{
    const float s = r.getWidth() / 64.f;
    auto T = [&] (float x, float y) { return Point<float> (r.getX() + x * s, r.getY() + y * s); };

    Path head;
    head.startNewSubPath (T (8, 8));
    head.lineTo (T (20, 18));
    head.quadraticTo (T (32, 14), T (44, 18));
    head.lineTo (T (56, 8));
    head.lineTo (T (54, 30));
    head.quadraticTo (T (56, 44), T (46, 54));
    head.quadraticTo (T (32, 62), T (18, 54));
    head.quadraticTo (T (8, 44), T (10, 30));
    head.closeSubPath();

    // brillo suave
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (Colour (0xfff5c518).withAlpha (0.10f));
        g.strokePath (head, PathStrokeType ((2.f + (float) i * 3.f) * s, PathStrokeType::curved));
    }
    g.setColour (hhcol::bg);
    g.fillPath (head);
    g.setColour (Colour (0xfff5c518));
    g.strokePath (head, PathStrokeType (2.f * s, PathStrokeType::curved));

    // ojos
    g.setColour (Colour (0xfff5c518));
    g.fillEllipse (T (14, 23).x, T (14, 23).y, 18 * s, 18 * s);
    g.fillEllipse (T (32, 23).x, T (32, 23).y, 18 * s, 18 * s);
    g.setColour (hhcol::bg);
    g.fillEllipse (T (20.5f, 27).x, T (20.5f, 27).y, 5 * s, 12 * s);
    g.fillEllipse (T (38.5f, 27).x, T (38.5f, 27).y, 5 * s, 12 * s);

    // cejas enojadas
    g.setColour (hhcol::bg);
    g.drawLine (Line<float> (T (12, 22), T (31, 34)), 5 * s);
    g.drawLine (Line<float> (T (52, 22), T (33, 34)), 5 * s);

    // marca de la frente
    Path mark;
    mark.startNewSubPath (T (28, 20));
    mark.lineTo (T (32, 26));
    mark.lineTo (T (36, 20));
    g.setColour (Colour (0xfff5c518));
    g.strokePath (mark, PathStrokeType (1.5f * s));

    // pico
    Path beak;
    beak.addTriangle (T (28, 39), T (36, 39), T (32, 48));
    g.fillPath (beak);

    // pecho
    Path chest;
    chest.startNewSubPath (T (24, 52));
    chest.lineTo (T (32, 56));
    chest.lineTo (T (40, 52));
    g.strokePath (chest, PathStrokeType (1.5f * s));
}

void glowText (Graphics& g, const String& t, Rectangle<int> r, Justification j, Colour c)
{
    g.setColour (Colour (0xfff5c518).withAlpha (0.14f));
    for (int dx = -2; dx <= 2; dx += 2)
        for (int dy = -2; dy <= 2; dy += 2)
            g.drawText (t, r.translated (dx, dy), j);
    g.setColour (c);
    g.drawText (t, r, j);
}
} // namespace

// ---------------------------------------------------------------- GoldLook
GoldLook::GoldLook()
{
    setColour (ResizableWindow::backgroundColourId, hhcol::bg);
    setColour (Slider::thumbColourId, hhcol::yellow);
    setColour (Slider::trackColourId, hhcol::gold);
    setColour (Slider::backgroundColourId, Colour (0xff2a2410));
    setColour (Slider::textBoxTextColourId, hhcol::yellow);
    setColour (Slider::textBoxOutlineColourId, hhcol::line);
    setColour (Slider::textBoxBackgroundColourId, hhcol::panel);
    setColour (TextButton::buttonColourId, hhcol::panel);
    setColour (TextButton::buttonOnColourId, Colour (0xff5a4510));
    setColour (TextButton::textColourOffId, Colour (0xffc9a227));
    setColour (TextButton::textColourOnId, hhcol::yellow);
    setColour (ComboBox::backgroundColourId, hhcol::panel);
    setColour (ComboBox::textColourId, hhcol::yellow);
    setColour (ComboBox::outlineColourId, hhcol::dim);
    setColour (ComboBox::arrowColourId, hhcol::yellow);
    setColour (PopupMenu::backgroundColourId, hhcol::panel);
    setColour (PopupMenu::textColourId, hhcol::yellow);
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff5a4510));
    setColour (PopupMenu::highlightedTextColourId, hhcol::pale);
    setColour (Label::textColourId, Colour (0xffc9a227));
}

// -------------------------------------------------------------- SampleZone
void SampleZone::refresh()
{
    peaks = proc.getPeaks (std::max (1, getWidth() - 20));
    repaint();
}

void SampleZone::load (const File& f)
{
    if (proc.loadSample (f))
        msg = {};
    else
        msg = "No pude leer ese archivo (usa wav, mp3, aiff o flac de menos de 10 s).";
    refresh();
}

void SampleZone::filesDropped (const StringArray& files, int, int)
{
    hot = false;
    if (files.size() > 0)
        load (File (files[0]));
}

void SampleZone::mouseUp (const MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    chooser = std::make_unique<FileChooser> ("Elige tu hi-hat", File(), "*.wav;*.mp3;*.aiff;*.aif;*.flac;*.ogg");
    Component::SafePointer<SampleZone> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [safe] (const FileChooser& fc)
                          {
                              if (safe == nullptr)
                                  return;
                              const auto f = fc.getResult();
                              if (f.existsAsFile())
                                  safe->load (f);
                          });
}

void SampleZone::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.f);
    g.setColour (hhcol::panel);
    g.fillRoundedRectangle (b, 8.f);

    Path outline, dashed;
    outline.addRoundedRectangle (b, 8.f);
    const float dash[] = { 5.f, 4.f };
    PathStrokeType (1.f).createDashedStroke (dashed, outline, dash, 2);
    g.setColour (hot ? hhcol::yellow : hhcol::dim);
    g.fillPath (dashed);

    const auto name = proc.getSampleName();
    g.setFont (Font (FontOptions (13.f)));
    if (name.isEmpty())
    {
        g.setColour (Colour (0xffc9a227));
        g.drawText ("Arrastra tu hi-hat aquí o toca para cargarlo", getLocalBounds(), Justification::centred);
    }
    else
    {
        g.setColour (hhcol::yellow);
        g.drawText (name, getLocalBounds().removeFromTop (22).reduced (10, 0), Justification::centredLeft);
        const float top = 24.f, h = (float) getHeight() - top - 6.f;
        g.setColour (hhcol::yellow);
        for (size_t i = 0; i < peaks.size(); ++i)
        {
            const float hh = std::max (1.f, peaks[i] * h);
            g.fillRect (10.f + (float) i, top + (h - hh) * 0.5f, 1.f, hh);
        }
    }
    if (msg.isNotEmpty())
    {
        g.setColour (Colour (0xffff9a7a));
        g.setFont (Font (FontOptions (11.f)));
        g.drawText (msg, getLocalBounds().removeFromBottom (16).reduced (8, 0), Justification::centredLeft);
    }
}

// -------------------------------------------------------------- Visualizer
void Visualizer::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (hhcol::panel);
    g.fillRoundedRectangle (b, 6.f);
    g.setColour (hhcol::line);
    g.drawRoundedRectangle (b.reduced (0.5f), 6.f, 1.f);

    const float w = b.getWidth(), h = b.getHeight();
    const float hb = h * 0.62f, base = hb - 10.f, mh = hb - 30.f;
    const float pr0 = hb + 4.f, ph = h - pr0 - 4.f, my = pr0 + ph * 0.5f, sc = (ph * 0.5f - 4.f) / 24.f;

    const auto& pat = hhm::library()[(size_t) proc.getFolder()][(size_t) proc.getPattern()];
    const int mv = jlimit (0, 9, (int) std::lround (proc.getParam ("move")));
    const float amt = proc.getParam ("pan"), tone = proc.getParam ("tone"), fall = proc.getParam ("fall");

    const float cw = w / 24.f, nowX = w * 0.72f;
    g.setColour (hhcol::line);
    g.drawHorizontalLine ((int) base, 0.f, w);
    g.drawHorizontalLine ((int) my, 0.f, w);

    const int b0 = (int) std::floor ((step - nowX / cw) / 16.0);
    const int b1 = (int) std::floor ((step + (w - nowX) / cw) / 16.0);

    for (int bi = b0; bi <= b1; ++bi)
    {
        const int pb = ((bi % pat.bars) + pat.bars) % pat.bars;
        for (const auto& e : pat.loop[(size_t) pb])
        {
            const double a = (double) bi * 16.0 + (double) e.pos;
            const float cx = nowX + (float) ((a - step) * cw);
            if (cx < -cw || cx > w + cw)
                continue;

            const float age = (float) (step - a);
            const float p = jlimit (-1.f, 1.f, hhm::movementPan (mv, e, bi) * amt);
            const float th = (p + 1.f) * MathConstants<float>::pi * 0.25f;
            const float hl = e.v * std::cos (th) * mh, hr = e.v * std::sin (th) * mh;
            const float bw = e.open ? cw * 0.5f : std::max (2.f, cw * 0.36f * std::min (1.f, e.sp));
            const float semis = tone + ((e.rj >= 0 && e.rn > 1) ? fall * (float) e.rj / (float) (e.rn - 1) : 0.f);
            const float py = jlimit (pr0 + 3.f, h - 7.f, my - semis * sc);

            Colour cl, cr;
            if (age < 0.f)
            {
                cl = Colour (0xff6b5416);
                cr = Colour (0xff4f3d10);
            }
            else if (age < std::min (1.f, e.sp) * 0.9f)
            {
                cl = cr = hhcol::pale;
                g.setColour (Colour (0xfff5c518).withAlpha (0.25f));
                g.fillRect (Rectangle<float> (cx - bw - 3.f, base - std::max (hl, hr) - 3.f, bw * 2.f + 6.f, std::max (hl, hr) + 3.f));
            }
            else
            {
                const float al = std::max (0.25f, 1.f - age / 14.f);
                cl = hhcol::yellow.withAlpha (al);
                cr = Colour (0xffe0a410).withAlpha (al);
            }
            g.setColour (cl);
            g.fillRect (Rectangle<float> (cx - bw - 0.5f, base - hl, bw, hl));
            g.setColour (cr);
            g.fillRect (Rectangle<float> (cx + 0.5f, base - hr, bw, hr));
            g.setColour (age < 0.f ? Colour (0xff6b5416) : cl);
            g.fillEllipse (cx - 3.5f, py - 3.5f, 7.f, 7.f);
        }
    }

    g.setColour (hhcol::gold.withAlpha (0.7f));
    g.drawVerticalLine ((int) nowX, 0.f, h);
    g.setFont (Font (FontOptions (11.f)));
    g.setColour (Colour (0xffc9a227));
    g.drawText ("ahora", Rectangle<float> (nowX + 5.f, 2.f, 50.f, 14.f), Justification::centredLeft);
    g.setColour (hhcol::dim);
    g.drawText ("+24 st", Rectangle<float> (4.f, pr0, 60.f, 12.f), Justification::centredLeft);
    g.drawText ("-24 st", Rectangle<float> (4.f, h - 14.f, 60.f, 12.f), Justification::centredLeft);
}

// ---------------------------------------------------------- MidiDragButton
File MidiDragButton::makeFile (bool toDocuments)
{
    const int fo = proc.getFolder(), pi = proc.getPattern();
    const auto& pat = hhm::library()[(size_t) fo][(size_t) pi];
    String nm = String (hhm::folderName (fo)) + "_" + String (pi + 1) + "_" + String::fromUTF8 (pat.name.c_str())
                + "_" + String (pat.tempo) + "BPM";
    nm = File::createLegalFileName (nm.replaceCharacter (' ', '_'));

    auto dir = File::getSpecialLocation (toDocuments ? File::userDocumentsDirectory : File::tempDirectory)
                   .getChildFile ("HitHatMovie");
    dir.createDirectory();
    auto f = dir.getChildFile (nm + ".mid");
    return proc.exportMidi (f) ? f : File();
}

void MidiDragButton::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.f);
    g.setColour (hhcol::panel);
    g.fillRoundedRectangle (b, 6.f);
    g.setColour (hhcol::yellow);
    g.drawRoundedRectangle (b, 6.f, 1.f);
    g.setFont (Font (FontOptions (14.f, Font::bold)));
    g.setColour (hhcol::yellow);
    g.drawText ("Arrastra el patrón (MIDI) a FL Studio", getLocalBounds().removeFromTop (26), Justification::centred);
    g.setFont (Font (FontOptions (11.f)));
    g.setColour (Colour (0xffc9a227));
    g.drawText (status.isEmpty() ? String ("O toca aquí para guardarlo en Documentos/HitHatMovie") : status,
                getLocalBounds().removeFromBottom (18).reduced (6, 0), Justification::centred, true);
}

void MidiDragButton::mouseDown (const MouseEvent&)
{
    dragging = false;
    prepared = makeFile (false);
}

void MidiDragButton::mouseDrag (const MouseEvent& e)
{
    if (! dragging && e.getDistanceFromDragStart() > 8 && prepared.existsAsFile())
    {
        dragging = true;
        DragAndDropContainer::performExternalDragDropOfFiles (StringArray { prepared.getFullPathName() }, false, this);
    }
}

void MidiDragButton::mouseUp (const MouseEvent&)
{
    if (! dragging)
    {
        const auto f = makeFile (true);
        status = f.existsAsFile() ? "Guardado: " + f.getFullPathName() : String ("No se pudo guardar el MIDI");
        repaint();
    }
    dragging = false;
}

// ------------------------------------------------------------ HitHatEditor
HitHatEditor::HitHatEditor (HitHatProcessor& p)
    : AudioProcessorEditor (&p), proc (p), zone (p), viz (p), midiBtn (p)
{
    setLookAndFeel (&look);
    setSize (440, 760);

    addAndMakeVisible (zone);
    addAndMakeVisible (viz);
    addAndMakeVisible (midiBtn);

    for (int i = 0; i < 3; ++i)
    {
        folderBtn[i].setButtonText (hhm::folderName (i));
        folderBtn[i].onClick = [this, i]
        {
            setParamValue ("folder", (float) i);
            setParamValue ("pattern", 0.f);
        };
        addAndMakeVisible (folderBtn[i]);
    }
    for (int i = 0; i < 10; ++i)
    {
        patBtn[i].onClick = [this, i] { setParamValue ("pattern", (float) i); };
        addAndMakeVisible (patBtn[i]);
    }

    for (const auto& s : hhm::movementNames())
        moveBox.addItem (String::fromUTF8 (s.c_str()), moveBox.getNumItems() + 1);
    addAndMakeVisible (moveBox);
    moveA = std::make_unique<CA> (proc.apvts, "move", moveBox);
    moveLabel.setText ("MOVIMIENTO", dontSendNotification);
    addAndMakeVisible (moveLabel);

    auto setup = [this] (Slider& s, Label& l, const char* text)
    {
        s.setSliderStyle (Slider::LinearHorizontal);
        s.setTextBoxStyle (Slider::TextBoxRight, false, 64, 22);
        addAndMakeVisible (s);
        l.setText (text, dontSendNotification);
        addAndMakeVisible (l);
    };
    setup (tone, toneL, "TONO (st)");
    setup (fall, fallL, "CAÍDA EN ROLLS (st)");
    setup (pan, panL, "PANEO");
    setup (vol, volL, "VOLUMEN");
    toneA = std::make_unique<SA> (proc.apvts, "tone", tone);
    fallA = std::make_unique<SA> (proc.apvts, "fall", fall);
    panA = std::make_unique<SA> (proc.apvts, "pan", pan);
    volA = std::make_unique<SA> (proc.apvts, "vol", vol);

    lastMs = Time::getMillisecondCounterHiRes();
    refreshButtons();
    startTimerHz (30);
}

HitHatEditor::~HitHatEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void HitHatEditor::setParamValue (const char* id, float value)
{
    if (auto* prm = proc.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
        prm->endChangeGesture();
    }
}

void HitHatEditor::refreshButtons()
{
    const int fo = proc.getFolder(), pi = proc.getPattern();
    if (fo == shownFolder && pi == shownPattern)
        return;
    shownFolder = fo;
    shownPattern = pi;

    const auto& lib = hhm::library()[(size_t) fo];
    for (int i = 0; i < 3; ++i)
        folderBtn[i].setToggleState (i == fo, dontSendNotification);
    for (int i = 0; i < 10; ++i)
    {
        const bool has = i < (int) lib.size();
        patBtn[i].setVisible (has);
        if (has)
        {
            patBtn[i].setButtonText (String::fromUTF8 (lib[(size_t) i].name.c_str()));
            patBtn[i].setToggleState (i == pi, dontSendNotification);
        }
    }
}

void HitHatEditor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const double dt = now - lastMs;
    lastMs = now;

    const auto& pat = hhm::library()[(size_t) proc.getFolder()][(size_t) proc.getPattern()];
    double s;
    if (proc.hostPlaying.load())
    {
        s = proc.stepPos.load();
        previewStep = s;
    }
    else
    {
        previewStep += dt / (60000.0 / (double) pat.tempo / 4.0); // vista previa si el transporte está parado
        s = previewStep;
    }

    const auto name = proc.getSampleName();
    if (name != lastSampleName)
    {
        lastSampleName = name;
        zone.refresh();
    }

    refreshButtons();
    viz.setStep (s);
    viz.repaint();
}

void HitHatEditor::paint (Graphics& g)
{
    g.fillAll (hhcol::bg);
    g.setColour (hhcol::dim);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.f), 10.f, 1.f);

    drawOwl (g, Rectangle<float> (16.f, 8.f, 46.f, 46.f));
    g.setFont (titleFont (30.f));
    glowText (g, "HIT HAT MOVIE", Rectangle<int> (72, 8, 340, 46), Justification::centredLeft, hhcol::yellow);

    g.setFont (titleFont (20.f));
    glowText (g, "D J   M I T C H E L", Rectangle<int> (0, getHeight() - 36, getWidth(), 28), Justification::centred, hhcol::yellow);
    g.setColour (hhcol::line);
    g.drawHorizontalLine (getHeight() - 42, 14.f, (float) getWidth() - 14.f);
}

void HitHatEditor::resized()
{
    auto r = getLocalBounds().reduced (14);
    r.removeFromTop (46);
    r.removeFromBottom (36);

    zone.setBounds (r.removeFromTop (64));
    r.removeFromTop (8);

    auto fr = r.removeFromTop (32);
    const int fw = fr.getWidth() / 3;
    for (int i = 0; i < 3; ++i)
        folderBtn[i].setBounds (Rectangle<int> (fr.getX() + i * fw, fr.getY(), fw, fr.getHeight()).reduced (3, 0));
    r.removeFromTop (8);

    auto pr = r.removeFromTop (5 * 30);
    for (int i = 0; i < 10; ++i)
        patBtn[i].setBounds (Rectangle<int> (pr.getX() + (i % 2) * pr.getWidth() / 2, pr.getY() + (i / 2) * 30,
                                             pr.getWidth() / 2, 30).reduced (3));
    r.removeFromTop (8);

    viz.setBounds (r.removeFromTop (170));
    r.removeFromTop (8);

    auto mr = r.removeFromTop (28);
    moveLabel.setBounds (mr.removeFromLeft (150));
    moveBox.setBounds (mr);
    r.removeFromTop (6);

    Slider* sl[] = { &tone, &fall, &pan, &vol };
    Label* lb[] = { &toneL, &fallL, &panL, &volL };
    for (int i = 0; i < 4; ++i)
    {
        auto row = r.removeFromTop (28);
        lb[i]->setBounds (row.removeFromLeft (150));
        sl[i]->setBounds (row);
    }
    r.removeFromTop (8);
    midiBtn.setBounds (r.removeFromTop (46));
}
