#pragma once

// Petit panneau du logo V (en haut à gauche) : Variant aux couleurs du thème, « designed by @prodbysotam »,
// et les liens Instagram / Spotify / Telegram — ouverts dans l'appli si elle est installée, sinon dans le navigateur.
namespace about
{
    struct Link { const char* name; const char* handle; const char* web; const char* app; const char* protocol; };
    inline const std::array<Link, 3>& links()
    {
        static const std::array<Link, 3> l { {
            { "Instagram", "@prodbysotam", "https://www.instagram.com/prodbysotam/", "instagram://user?username=prodbysotam", "instagram" },
            { "Spotify", "prodbysotam", "https://open.spotify.com/artist/4moQpdjVRnQfqV6EjSXzW4", "spotify:artist:4moQpdjVRnQfqV6EjSXzW4", "spotify" },
            { "Telegram", "t.me/sotamloops", "https://t.me/sotamloops", "tg://resolve?domain=sotamloops", "tg" } } };
        return l;
    }

    // l'appli (Spotify, Telegram…) déclare son adresse auprès de Windows : si elle est là on l'ouvre, sinon le navigateur
    inline void open (const Link& k)
    {
       #if JUCE_WINDOWS
        const juce::String key = "HKEY_CLASSES_ROOT\\" + juce::String (k.protocol) + "\\shell\\open\\command\\";
        if (juce::WindowsRegistry::valueExists (key) || juce::WindowsRegistry::keyExists ("HKEY_CLASSES_ROOT\\" + juce::String (k.protocol) + "\\shell\\open\\command"))
            if (juce::Process::openDocument (k.app, {})) return;
       #endif
        juce::URL (k.web).launchInDefaultBrowser();
    }

    inline void drawIcon (juce::Graphics& g, int i, juce::Rectangle<float> r)
    {
        if (i == 0)   // Instagram : carré arrondi dégradé, objectif, point
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffeda75), r.getX(), r.getBottom(), juce::Colour (0xffd62976), r.getRight(), r.getY(), false));
            g.fillRoundedRectangle (r, r.getWidth() * 0.28f);
            g.setColour (juce::Colours::white);
            g.drawRoundedRectangle (r.reduced (r.getWidth() * 0.2f), r.getWidth() * 0.18f, 1.6f);
            g.drawEllipse (r.reduced (r.getWidth() * 0.34f), 1.6f);
            g.fillEllipse (r.getRight() - r.getWidth() * 0.33f, r.getY() + r.getHeight() * 0.25f, 2.6f, 2.6f);
        }
        else if (i == 1)   // Spotify : rond vert, 3 ondes
        {
            g.setColour (juce::Colour (0xff1ed760));
            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (0.85f));
            for (int k = 0; k < 3; ++k)
            {
                juce::Path a;
                const float w = r.getWidth() * (0.62f - 0.12f * k), y = r.getY() + r.getHeight() * (0.36f + 0.16f * k);
                a.startNewSubPath (r.getCentreX() - w * 0.5f, y);
                a.quadraticTo (r.getCentreX(), y - r.getHeight() * 0.10f, r.getCentreX() + w * 0.5f, y + r.getHeight() * 0.04f);
                g.strokePath (a, juce::PathStrokeType (2.0f - 0.3f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }
        else   // Telegram : rond bleu, avion en papier
        {
            g.setColour (juce::Colour (0xff27a7e7));
            g.fillEllipse (r);
            juce::Path p;
            const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
            p.addTriangle (x + w * 0.22f, y + h * 0.50f, x + w * 0.76f, y + h * 0.28f, x + w * 0.62f, y + h * 0.74f);
            g.setColour (juce::Colours::white);
            g.fillPath (p);
            g.setColour (juce::Colour (0xffc8daea));
            juce::Path f; f.addTriangle (x + w * 0.42f, y + h * 0.56f, x + w * 0.76f, y + h * 0.28f, x + w * 0.46f, y + h * 0.70f);
            g.fillPath (f);
        }
    }
}

class AboutPanel : public juce::Component, private juce::Timer
{
public:
    AboutPanel() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    static constexpr int W = 300, H = 236;
    std::function<bool()> overLogo;   // la souris est-elle sur le logo ?
    bool pinned = false;              // ouvert par un clic : reste ouvert jusqu'au prochain clic

    void showNear (juce::Point<int> topLeft)
    {
        setBounds (topLeft.x, topLeft.y, W, H);
        setVisible (true);
        toFront (false);
        away = 0;
        startTimerHz (20);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 18, { 0, 6 }).drawForRectangle (g, getLocalBounds().reduced (8));
        g.setColour (Palette::panel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setGradientFill (juce::ColourGradient (Palette::blue, r.getX(), r.getY(), Palette::pink, r.getRight(), r.getBottom(), false));
        g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.5f);

        // le nom en grand, aux couleurs du thème
        auto top = r.reduced (18.0f, 14.0f).removeFromTop (44.0f);
        juce::GlyphArrangement ga;
        ga.addLineOfText (uiFont (34.0f, juce::Font::bold).withExtraKerningFactor (0.14f), "VARIANT", top.getX(), top.getBottom() - 8.0f);
        juce::Path txt; ga.createPath (txt);
        g.setGradientFill (juce::ColourGradient (Palette::blue, top.getX(), top.getY(), Palette::pink, top.getX() + 200.0f, top.getBottom(), false));
        g.fillPath (txt);
        g.setColour (Palette::dim);
        g.setFont (uiFont (14.0f));
        g.drawText ("v" + juce::String (JucePlugin_VersionString), top, juce::Justification::bottomRight);

        auto by = r.reduced (18.0f, 0.0f).withTrimmedTop (60.0f).removeFromTop (22.0f);
        g.setColour (Palette::text.withAlpha (0.8f));
        g.setFont (uiFont (15.0f));
        g.drawText ("designed by", by, juce::Justification::centredLeft);
        g.setColour (Palette::text);
        g.setFont (uiFont (15.0f, juce::Font::bold));
        g.drawText ("@prodbysotam", by.withTrimmedLeft ((float) juce::GlyphArrangement::getStringWidthInt (uiFont (15.0f), "designed by ") + 2.0f), juce::Justification::centredLeft);

        for (int i = 0; i < 3; ++i)
        {
            const auto row = rowRect (i);
            if (i == hover) { g.setColour (Palette::text.withAlpha (0.08f)); g.fillRoundedRectangle (row, 7.0f); }
            about::drawIcon (g, i, row.withWidth (row.getHeight()).reduced (6.0f).translated (6.0f, 0.0f));
            auto t = row.withTrimmedLeft (row.getHeight() + 14.0f);
            g.setColour (Palette::text);
            g.setFont (uiFont (15.0f, juce::Font::bold));
            g.drawText (about::links()[(size_t) i].name, t, juce::Justification::centredLeft);
            g.setColour (Palette::dim);
            g.setFont (uiFont (14.0f));
            g.drawText (juce::String::fromUTF8 (about::links()[(size_t) i].handle) + juce::String::fromUTF8 ("  ›"), t.withTrimmedRight (10.0f), juce::Justification::centredRight);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override { setHover (rowAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override { setHover (-1); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const int i = rowAt (e.position);
        if (i >= 0) about::open (about::links()[(size_t) i]);
    }

private:
    int hover = -1, away = 0;
    juce::Rectangle<float> rowRect (int i) const { return { 10.0f, 92.0f + i * 46.0f, (float) W - 20.0f, 42.0f }; }
    int rowAt (juce::Point<float> p) const { for (int i = 0; i < 3; ++i) if (rowRect (i).contains (p)) return i; return -1; }
    void setHover (int h) { if (h != hover) { hover = h; repaint(); } }
    void timerCallback() override
    {
        // se ferme tout seul quand la souris quitte le logo et le panneau (sauf s'il a été ouvert par un clic)
        if (pinned || isMouseOver (true) || (overLogo && overLogo())) { away = 0; return; }
        if (++away > 8) { setVisible (false); stopTimer(); }
    }
};

// zone cliquable / survolable posée sur le logo V
class LogoHotspot : public juce::Component
{
public:
    LogoHotspot() { setMouseCursor (juce::MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (false); }
    std::function<void()> onHover, onClick;
    void mouseEnter (const juce::MouseEvent&) override { if (onHover) onHover(); }
    void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); }
};
