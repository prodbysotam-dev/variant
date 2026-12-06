// Variant Partout : écoute ton mix partout (téléphone, écouteurs, voiture, club, concert…)
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "../LookAndFeel.h"
#include "PartoutEngine.h"
#include <map>

namespace
{
    juce::PropertiesFile& settings()
    {
        static std::unique_ptr<juce::PropertiesFile> p;
        if (p == nullptr)
        {
            juce::PropertiesFile::Options x;
            x.applicationName = "Variant"; x.filenameSuffix = ".settings"; x.folderName = "Variant"; x.osxLibrarySubFolder = "Application Support";
            p = std::make_unique<juce::PropertiesFile> (x);
        }
        return *p;
    }
    juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
}

//==============================================================================
class PartoutProcessor : public juce::AudioProcessor
{
public:
    PartoutProcessor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "PARTOUT", layout())
    {
        for (auto* id : { "place", "distance", "room", "ambience", "loud", "pos", "compare", "match", "out" }) raw[id] = apvts.getRawParameterValue (id);
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        using namespace juce;
        std::vector<std::unique_ptr<RangedAudioParameter>> p;
        StringArray places;
        for (auto& pr : partout::profiles()) places.add (fr (u8 (pr.name)));
        auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; });
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "place", 1 }, fr ("Lieu"), places, (int) partout::Phone));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "distance", 1 }, fr ("Distance"), NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "room", 1 }, fr ("Pièce"), NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ambience", 1 }, fr ("Ambiance"), NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "loud", 1 }, fr ("Puissance"), NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "pos", 1 }, fr ("Position"), NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                         AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return std::abs (v) < 0.05f ? fr ("Centre") : (v < 0 ? fr ("Gauche ") : fr ("Droite ")) + String (roundToInt (std::abs (v) * 100.0f)) + " %"; })));
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "compare", 1 }, fr ("Écouter l'original"), false));
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "match", 1 }, fr ("Volume égal"), true));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, fr ("Sortie"), NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                         AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; })));
        return { p.begin(), p.end() };
    }

    partout::Settings current() const
    {
        partout::Settings s;
        s.place = (int) raw.at ("place")->load();
        s.distance = raw.at ("distance")->load(); s.room = raw.at ("room")->load(); s.ambience = raw.at ("ambience")->load();
        s.loud = raw.at ("loud")->load(); s.pos = raw.at ("pos")->load();
        s.compare = raw.at ("compare")->load() > 0.5f; s.match = raw.at ("match")->load() > 0.5f;
        s.outDb = raw.at ("out")->load();
        return s;
    }

    void prepareToPlay (double sr, int block) override { engine.prepare (sr, block); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o;
    }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals nd;
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c) b.clear (c, 0, b.getNumSamples());
        engine.process (b, current());
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Variant Partout"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override { if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d); }
    void setStateInformation (const void* d, int n) override
    {
        if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*x));
    }

    juce::AudioProcessorValueTreeState apvts;
    partout::Engine engine;
    std::map<juce::String, std::atomic<float>*> raw;
};

//==============================================================================
namespace partoutui
{
    // icônes des lieux, dessinées (pas d'images)
    inline void drawPlace (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c)
    {
        const float s = juce::jmin (r.getWidth(), r.getHeight());
        r = r.withSizeKeepingCentre (s, s);
        const float st = juce::jmax (1.6f, s * 0.06f);
        g.setColour (c);
        auto x = [&] (float f) { return r.getX() + r.getWidth() * f; };
        auto y = [&] (float f) { return r.getY() + r.getHeight() * f; };
        switch (i)
        {
            case partout::Studio:   // moniteur de studio
                g.drawRoundedRectangle (x (0.27f), y (0.1f), s * 0.46f, s * 0.8f, s * 0.06f, st);
                g.drawEllipse (x (0.36f), y (0.44f), s * 0.28f, s * 0.28f, st);
                g.fillEllipse (x (0.45f), y (0.53f), s * 0.1f, s * 0.1f);
                g.drawEllipse (x (0.43f), y (0.2f), s * 0.14f, s * 0.14f, st);
                break;
            case partout::Phone:
                g.drawRoundedRectangle (x (0.3f), y (0.06f), s * 0.4f, s * 0.88f, s * 0.08f, st);
                g.fillRoundedRectangle (x (0.43f), y (0.12f), s * 0.14f, s * 0.035f, s * 0.02f);
                for (int k = 0; k < 3; ++k) g.fillEllipse (x (0.4f + 0.09f * k), y (0.84f), s * 0.035f, s * 0.035f);
                break;
            case partout::Earbuds:
                for (int k = 0; k < 2; ++k)
                {
                    const float cx = k == 0 ? 0.32f : 0.68f;
                    g.drawEllipse (x (cx - 0.13f), y (0.2f), s * 0.26f, s * 0.26f, st);
                    g.fillRoundedRectangle (x (cx - 0.04f), y (0.44f), s * 0.08f, s * 0.38f, s * 0.04f);
                }
                break;
            case partout::Laptop:
                g.drawRoundedRectangle (x (0.18f), y (0.2f), s * 0.64f, s * 0.42f, s * 0.04f, st);
                { juce::Path b; b.startNewSubPath (x (0.06f), y (0.74f)); b.lineTo (x (0.94f), y (0.74f)); b.lineTo (x (0.86f), y (0.66f)); b.lineTo (x (0.14f), y (0.66f)); b.closeSubPath();
                  g.strokePath (b, juce::PathStrokeType (st, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
                break;
            case partout::Speaker:
                g.drawRoundedRectangle (x (0.14f), y (0.28f), s * 0.72f, s * 0.44f, s * 0.2f, st);
                for (int k = 0; k < 2; ++k) g.drawEllipse (x (k == 0 ? 0.24f : 0.56f), y (0.38f), s * 0.2f, s * 0.2f, st);
                break;
            case partout::TV:
                g.drawRoundedRectangle (x (0.1f), y (0.16f), s * 0.8f, s * 0.52f, s * 0.04f, st);
                g.drawLine (x (0.5f), y (0.68f), x (0.5f), y (0.8f), st);
                g.drawLine (x (0.32f), y (0.82f), x (0.68f), y (0.82f), st);
                break;
            case partout::Car:
            {
                juce::Path p;
                p.startNewSubPath (x (0.06f), y (0.66f));
                p.lineTo (x (0.08f), y (0.5f)); p.lineTo (x (0.26f), y (0.46f)); p.lineTo (x (0.38f), y (0.3f));
                p.lineTo (x (0.68f), y (0.3f)); p.lineTo (x (0.8f), y (0.46f)); p.lineTo (x (0.94f), y (0.5f)); p.lineTo (x (0.94f), y (0.66f));
                p.closeSubPath();
                g.strokePath (p, juce::PathStrokeType (st, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.fillEllipse (x (0.18f), y (0.6f), s * 0.16f, s * 0.16f);
                g.fillEllipse (x (0.66f), y (0.6f), s * 0.16f, s * 0.16f);
                break;
            }
            case partout::Living:   // canapé
            {
                g.drawRoundedRectangle (x (0.18f), y (0.3f), s * 0.64f, s * 0.24f, s * 0.06f, st);
                g.drawRoundedRectangle (x (0.08f), y (0.44f), s * 0.84f, s * 0.24f, s * 0.08f, st);
                g.drawLine (x (0.16f), y (0.68f), x (0.16f), y (0.78f), st);
                g.drawLine (x (0.84f), y (0.68f), x (0.84f), y (0.78f), st);
                break;
            }
            case partout::Club:   // boule à facettes
            {
                g.drawLine (x (0.5f), y (0.04f), x (0.5f), y (0.2f), st);
                auto b = juce::Rectangle<float> (x (0.24f), y (0.2f), s * 0.52f, s * 0.52f);
                g.drawEllipse (b, st);
                g.drawLine (b.getX(), b.getCentreY(), b.getRight(), b.getCentreY(), st * 0.7f);
                g.drawEllipse (b.reduced (b.getWidth() * 0.28f, 0.0f), st * 0.7f);
                for (int k = 0; k < 3; ++k) g.fillEllipse (x (0.12f + 0.36f * k), y (0.84f), s * 0.05f, s * 0.05f);
                break;
            }
            case partout::Concert:   // scène + projecteurs + foule
            {
                g.drawLine (x (0.08f), y (0.5f), x (0.92f), y (0.5f), st);
                for (int k = 0; k < 3; ++k)
                {
                    juce::Path beam; const float cx = 0.25f + 0.25f * k;
                    beam.addTriangle (x (cx), y (0.08f), x (cx - 0.1f), y (0.48f), x (cx + 0.1f), y (0.48f));
                    g.setColour (c.withAlpha (0.35f)); g.fillPath (beam);
                }
                g.setColour (c);
                for (int k = 0; k < 6; ++k) g.fillEllipse (x (0.1f + 0.14f * k), y (0.64f + (k % 2) * 0.06f), s * 0.1f, s * 0.1f);
                break;
            }
            default: break;
        }
    }

    class PlaceTile : public juce::Component
    {
    public:
        PlaceTile (int i) : index (i) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        std::function<void (int)> onPick;
        bool selected = false;
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (2.0f);
            const auto acc = Palette::peach;
            g.setColour (selected ? acc.withAlpha (0.22f) : (isMouseOver() ? Palette::panel2 : Palette::panel2.withAlpha (0.55f)));
            g.fillRoundedRectangle (r, 9.0f);
            if (selected) { g.setColour (acc); g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.6f); }
            auto ic = r.reduced (8.0f).withTrimmedBottom (22.0f);
            drawPlace (g, index, ic, selected ? acc : Palette::text.withAlpha (0.8f));
            g.setColour (selected ? Palette::text : Palette::dim);
            g.setFont (uiFont (13.5f, selected ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText (fr (u8 (partout::profiles()[(size_t) index].name)), r.removeFromBottom (24.0f).toNearestInt(), juce::Justification::centred, 1, 0.75f);
        }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void mouseUp (const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onPick) onPick (index); }
    private:
        int index;
    };

    // la scène : les enceintes en haut, toi en bas (glisse-toi pour changer la distance et la place)
    class Scene : public juce::Component
    {
    public:
        explicit Scene (PartoutProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        void paint (juce::Graphics& g) override
        {
            const auto s = proc.current();
            const auto& pr = partout::profiles()[(size_t) s.place];
            auto r = getLocalBounds().toFloat();
            g.setColour (Palette::panel.withAlpha (0.9f));
            g.fillRoundedRectangle (r, 8.0f);
            auto a = area();

            // sol en perspective
            g.setColour (Palette::line.withAlpha (0.5f));
            for (int k = 1; k < 6; ++k) { const float yy = a.getY() + a.getHeight() * (float) k / 6.0f; g.drawHorizontalLine ((int) yy, a.getX(), a.getRight()); }

            const float level = juce::jlimit (0.0f, 1.0f, proc.engine.meter());
            const auto acc = Palette::peach;
            const bool mono = pr.width < 0.3f;
            juce::Point<float> spk[2] = { { a.getX() + a.getWidth() * 0.28f, a.getY() + 26.0f }, { a.getX() + a.getWidth() * 0.72f, a.getY() + 26.0f } };
            if (mono) spk[0] = spk[1] = { a.getCentreX(), a.getY() + 26.0f };
            const auto you = listener (s);

            // ondes qui partent des enceintes (au rythme du son)
            for (int k = 0; k < (mono ? 1 : 2); ++k)
                for (int w = 0; w < 4; ++w)
                {
                    const float ph = std::fmod (phase + (float) w * 0.25f, 1.0f);
                    const float rad = 10.0f + ph * spk[k].getDistanceFrom (you) * 1.1f;
                    g.setColour (acc.withAlpha ((1.0f - ph) * (0.12f + 0.5f * level)));
                    g.drawEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (spk[k]), 1.5f);
                }
            for (int k = 0; k < (mono ? 1 : 2); ++k)
            {
                auto b = juce::Rectangle<float> (40.0f, 40.0f).withCentre (spk[k]);
                g.setColour (Palette::panel2); g.fillRoundedRectangle (b, 8.0f);
                drawPlace (g, s.place, b.reduced (4.0f), Palette::text);
            }

            // toi
            g.setColour (Palette::text.withAlpha (0.25f));
            for (int k = 0; k < (mono ? 1 : 2); ++k)
            {
                juce::Path d; d.startNewSubPath (spk[k]); d.lineTo (you);
                const float dash[] = { 4.0f, 5.0f };
                juce::PathStrokeType (1.0f).createDashedStroke (d, d, dash, 2);
                g.fillPath (d);
            }
            g.setColour (acc);
            g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (you.translated (0.0f, -8.0f)));
            g.fillRoundedRectangle (juce::Rectangle<float> (34.0f, 18.0f).withCentre (you.translated (0.0f, 12.0f)), 8.0f);

            const float meters = pr.distMin + (pr.distMax - pr.distMin) * s.distance * s.distance;
            g.setColour (Palette::text);
            g.setFont (uiFont (15.0f, juce::Font::bold));
            const auto mt = meters < 1.0f ? juce::String (juce::roundToInt (meters * 100.0f)) + " cm" : juce::String (meters, meters < 10.0f ? 1 : 0) + " m";
            g.drawText (mt, juce::Rectangle<float> (120.0f, 20.0f).withCentre (you.translated (0.0f, 34.0f)), juce::Justification::centred);
            g.setColour (Palette::dim);
            g.setFont (uiFont (14.0f));
            g.drawText (fr ("glisse-toi pour changer de place"), r.reduced (10.0f, 6.0f).removeFromBottom (18.0f), juce::Justification::centredRight);
        }
        void tick() { phase = std::fmod (phase + 0.012f + 0.03f * juce::jlimit (0.0f, 1.0f, proc.engine.meter()), 1.0f); repaint(); }

        void mouseDown (const juce::MouseEvent& e) override { move (e.position); }
        void mouseDrag (const juce::MouseEvent& e) override { move (e.position); }
        void mouseUp (const juce::MouseEvent&) override { for (auto* id : { "distance", "pos" }) if (auto* p = proc.apvts.getParameter (id)) p->endChangeGesture(); dragging = false; }
        void mouseDoubleClick (const juce::MouseEvent&) override { set ("distance", 0.3f); set ("pos", 0.0f); }

    private:
        PartoutProcessor& proc;
        float phase = 0.0f;
        bool dragging = false;
        juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (18.0f, 12.0f).withTrimmedBottom (22.0f); }
        juce::Point<float> listener (const partout::Settings& s) const
        {
            auto a = area();
            return { a.getCentreX() + s.pos * a.getWidth() * 0.42f, a.getY() + 74.0f + s.distance * (a.getHeight() - 104.0f) };
        }
        void set (const char* id, float v)
        {
            if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
        }
        void move (juce::Point<float> pt)
        {
            if (! dragging) { for (auto* id : { "distance", "pos" }) if (auto* p = proc.apvts.getParameter (id)) p->beginChangeGesture(); dragging = true; }
            auto a = area();
            set ("distance", juce::jlimit (0.0f, 1.0f, (pt.y - a.getY() - 74.0f) / juce::jmax (1.0f, a.getHeight() - 104.0f)));
            set ("pos", juce::jlimit (-1.0f, 1.0f, (pt.x - a.getCentreX()) / (a.getWidth() * 0.42f)));
        }
    };

    // courbe de l'appareil : ce qui reste de ton mix
    class Curve : public juce::Component
    {
    public:
        explicit Curve (PartoutProcessor& p) : proc (p) {}
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (Palette::panel.withAlpha (0.9f));
            g.fillRoundedRectangle (r, 8.0f);
            auto a = r.reduced (12.0f, 10.0f).withTrimmedTop (18.0f).withTrimmedBottom (14.0f);
            g.setColour (Palette::dim);
            g.setFont (uiFont (14.0f, juce::Font::bold));
            g.drawText (fr ("CE QUE L'APPAREIL GARDE DE TON MIX"), r.reduced (12.0f, 6.0f).removeFromTop (18.0f), juce::Justification::centredLeft);
            auto fx = [&] (double f) { return a.getX() + (float) (std::log (f / 20.0) / std::log (1000.0)) * a.getWidth(); };
            auto dy = [&] (double db) { return a.getCentreY() - (float) juce::jlimit (-30.0, 15.0, db) / 30.0f * a.getHeight() * 0.9f; };
            g.setFont (uiFont (13.0f));
            for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
            {
                g.setColour (Palette::line.withAlpha (0.6f));
                g.drawVerticalLine ((int) fx (f), a.getY(), a.getBottom());
                g.setColour (Palette::dim);
                g.drawText (f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f), juce::Rectangle<float> (40.0f, 14.0f).withCentre ({ fx (f), a.getBottom() + 8.0f }), juce::Justification::centred);
            }
            g.setColour (Palette::line);
            g.drawHorizontalLine ((int) dy (0.0), a.getX(), a.getRight());
            const auto s = proc.current();
            juce::Path p, fill;
            for (int k = 0; k <= 160; ++k)
            {
                const double f = 20.0 * std::pow (1000.0, k / 160.0);
                const float yy = dy (proc.engine.responseDb (s, f));
                if (k == 0) { p.startNewSubPath (fx (f), yy); fill.startNewSubPath (fx (f), a.getBottom()); }
                else p.lineTo (fx (f), yy);
                fill.lineTo (fx (f), yy);
            }
            fill.lineTo (a.getRight(), a.getBottom()); fill.closeSubPath();
            g.setGradientFill (juce::ColourGradient (Palette::peach.withAlpha (0.35f), 0, a.getY(), Palette::peach.withAlpha (0.02f), 0, a.getBottom(), false));
            g.fillPath (fill);
            g.setColour (Palette::peach);
            g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    private:
        PartoutProcessor& proc;
    };

    class Knob : public juce::Component
    {
    public:
        Knob (juce::AudioProcessorValueTreeState& st, const juce::String& id, const juce::String& name, const juce::String& tip) : title (name)
        {
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider.setColour (juce::Slider::rotarySliderFillColourId, Palette::peach);
            slider.setTooltip (tip);
            addAndMakeVisible (slider);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, slider);
            if (auto* p = st.getParameter (id))
            {
                slider.textFromValueFunction = [p] (double v) { return p->getText (p->convertTo0to1 ((float) v), 32); };
                slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
            }
        }
        void paint (juce::Graphics& g) override
        {
            g.setColour (Palette::text.withAlpha (0.85f));
            g.setFont (uiFont (14.0f, juce::Font::bold));
            g.drawText (title, getLocalBounds().removeFromBottom (20), juce::Justification::centred);
        }
        void resized() override { slider.setBounds (getLocalBounds().withTrimmedBottom (22).reduced (4)); }
        juce::Slider slider;
    private:
        juce::String title;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
}

//==============================================================================
class PartoutEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PartoutEditor (PartoutProcessor& p) : AudioProcessorEditor (p), proc (p)
    {
        auto& st = settings();
        i18n::current().store (st.getIntValue ("language", i18n::systemDefault()));
        themes::apply (st.getIntValue ("theme", 0));
        setLookAndFeel (&lnf);

        for (int i = 0; i < partout::NumPlaces; ++i)
        {
            auto* t = tiles.add (new partoutui::PlaceTile (i));
            t->onPick = [this] (int k)
            {
                if (auto* q = proc.apvts.getParameter ("place")) q->setValueNotifyingHost (q->convertTo0to1 ((float) k));
                refresh();
            };
            addAndMakeVisible (t);
        }
        addAndMakeVisible (scene);
        addAndMakeVisible (curve);
        for (auto* k : { &distance, &room, &ambience, &loud, &out }) addAndMakeVisible (k);

        for (auto* b : { &compare, &match })
        {
            addAndMakeVisible (b);
            b->setClickingTogglesState (true);
        }
        compare.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffff6b6b));
        match.setColour (juce::TextButton::buttonOnColourId, Palette::peach);
        match.setColour (juce::TextButton::textColourOnId, Palette::bg);
        compare.setTooltip (fr ("Écoute ton mix d'origine (A) puis reclique pour revenir dans le lieu (B)"));
        match.setTooltip (fr ("Garde le même volume que ton mix d'origine : tu compares le son, pas le volume"));
        compareAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "compare", compare);
        matchAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "match", match);

        setResizable (true, true);
        setResizeLimits (820, 600, 1600, 1200);
        setSize (st.getIntValue ("partoutW", 940), st.getIntValue ("partoutH", 660));
        refresh();
        startTimerHz (30);
       #if ! VARIANT_PUBLIC
        if (const auto snap = juce::SystemStats::getEnvironmentVariable ("VARIANT_SNAPSHOT", {}); snap.isNotEmpty())   // outil de dev : image de la fenêtre
            juce::Timer::callAfterDelay (1500, [safe = juce::Component::SafePointer<PartoutEditor> (this), snap]
            {
                if (safe == nullptr) return;
                juce::File (snap).createDirectory();
                auto img = safe->createComponentSnapshot (safe->getLocalBounds(), true, 1.0f);
                juce::FileOutputStream os (juce::File (snap).getChildFile ("partout.png"));
                if (os.openedOk()) { os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os); }
            });
       #endif
    }
    ~PartoutEditor() override { stopTimer(); setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (Palette::bg);
        // titre aux couleurs du thème
        auto h = header.toFloat();
        juce::GlyphArrangement ga;
        ga.addLineOfText (uiFont (30.0f, juce::Font::bold).withExtraKerningFactor (0.12f), "VARIANT PARTOUT", h.getX(), h.getY() + 30.0f);
        juce::Path t; ga.createPath (t);
        g.setGradientFill (juce::ColourGradient (Palette::blue, h.getX(), h.getY(), Palette::pink, h.getX() + 320.0f, h.getBottom(), false));
        g.fillPath (t);
        g.setColour (Palette::dim);
        g.setFont (uiFont (15.0f));
        g.drawText (fr ("écoute ton mix partout : téléphone, voiture, club, concert…"), h.withTrimmedTop (34.0f), juce::Justification::topLeft);

        // conseil du lieu
        const auto& pr = partout::profiles()[(size_t) proc.current().place];
        auto tp = tipArea.toFloat();
        g.setColour (Palette::panel2.withAlpha (0.7f));
        g.fillRoundedRectangle (tp, 8.0f);
        g.setColour (Palette::peach);
        g.fillRoundedRectangle (tp.removeFromLeft (4.0f), 2.0f);
        g.setColour (Palette::text.withAlpha (0.9f));
        g.setFont (uiFont (15.0f));
        g.drawFittedText (fr (u8 (pr.tip)), tipArea.reduced (14, 6), juce::Justification::centredLeft, 3, 0.9f);
    }

    void resized() override
    {
        auto& st = settings();
        st.setValue ("partoutW", getWidth()); st.setValue ("partoutH", getHeight());
        auto r = getLocalBounds().reduced (16, 12);
        header = r.removeFromTop (58);
        {
            auto hb = header;
            compare.setBounds (hb.removeFromRight (200).withSizeKeepingCentre (200, 40));
            hb.removeFromRight (8);
            match.setBounds (hb.removeFromRight (140).withSizeKeepingCentre (140, 40));
        }
        r.removeFromTop (8);
        auto tilesRow = r.removeFromTop (juce::jlimit (92, 130, getHeight() / 7));
        const int tw = tilesRow.getWidth() / partout::NumPlaces;
        for (int i = 0; i < tiles.size(); ++i) tiles[i]->setBounds (tilesRow.getX() + i * tw, tilesRow.getY(), tw, tilesRow.getHeight());
        r.removeFromTop (10);
        tipArea = r.removeFromBottom (58);
        r.removeFromBottom (10);
        auto knobs = r.removeFromBottom (128);
        const int kw = knobs.getWidth() / 5;
        for (auto* k : { &distance, &room, &ambience, &loud, &out }) k->setBounds (knobs.removeFromLeft (kw).reduced (6, 0));
        r.removeFromBottom (10);
        auto right = r.removeFromRight (r.getWidth() * 44 / 100);
        r.removeFromRight (10);
        scene.setBounds (r);
        curve.setBounds (right);
    }

private:
    PartoutProcessor& proc;
    juce::SharedResourcePointer<GlobalLookAndFeel> globalLnf;
    VariantLookAndFeel lnf;
    juce::OwnedArray<partoutui::PlaceTile> tiles;
    partoutui::Scene scene { proc };
    partoutui::Curve curve { proc };
    partoutui::Knob distance { proc.apvts, "distance", fr ("Distance"), fr ("À quelle distance tu es des enceintes : de loin, il y a plus de pièce et moins d'aigus") },
                    room { proc.apvts, "room", fr ("Pièce"), fr ("Quantité de pièce (réflexions et réverbération). 50 % = le lieu tel quel") },
                    ambience { proc.apvts, "ambience", fr ("Ambiance"), fr ("Bruit de fond du lieu : route en voiture, foule en club et en concert, rue pour le téléphone") },
                    loud { proc.apvts, "loud", fr ("Puissance"), fr ("Volume de l'appareil : plus c'est fort, plus il sature et compresse (téléphone, enceinte, club)") },
                    out { proc.apvts, "out", fr ("Sortie"), fr ("Volume de sortie") };
    juce::TextButton compare { fr ("A/B : écouter l'original") }, match { fr ("Volume égal") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compareAtt, matchAtt;
    juce::Rectangle<int> header, tipArea;
    int shownPlace = -1;

    void refresh()
    {
        const int pl = proc.current().place;
        for (int i = 0; i < tiles.size(); ++i) { tiles[i]->selected = i == pl; tiles[i]->repaint(); }
        if (pl != shownPlace) { shownPlace = pl; curve.repaint(); repaint(); }
    }
    void timerCallback() override
    {
        scene.tick();
        refresh();
        static int k = 0;
        if (++k % 6 == 0) { for (auto* kn : { &distance, &room, &ambience, &loud, &out }) kn->repaint(); curve.repaint(); }
    }
};

juce::AudioProcessorEditor* PartoutProcessor::createEditor() { return new PartoutEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PartoutProcessor(); }
