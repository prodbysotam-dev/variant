#pragma once

// Colonne qui défile sur le côté des pages (V3) quand ce ne sont pas les effets rapides :
// cartes vivantes et raccourcis — analyseur de la sortie (volume), tempo réglable, notes jouées,
// tonalité, arpège / variations / métronome en un clic, astuce de Kick, thème.
// Elle défile toute seule ; molette ou glisser = on la fait défiler soi-même ; clic = action de la carte.
class SideTicker : public juce::Component
{
public:
    explicit SideTicker (VariantProcessor& p) : proc (p)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        static const char* const raw[] = { "Clic droit sur un potard : automation dans FL, valeur exacte, réinitialiser.",
                 "Double-clic sur un réglage : il revient à sa valeur par défaut.",
                 "Glisse plusieurs sons sur une couche : ils se rangent dans les couches suivantes.",
                 "Métamorphose transforme un one-shot en un tout autre son. Annuler revient en arrière.",
                 "Page Sampler : toutes les touches du clavier jouent les chops, rangée par rangée.",
                 "Le bouton ⧉ détache une page dans sa propre fenêtre, à côté de FL.",
                 "Prise : clique Rec, joue, puis glisse le MIDI ou le WAV direct dans FL.",
                 "« Surprends-moi » dans Accords & MIDI : une progression complète en un clic.",
                 "Variations : chaque note rejoue une prise un peu différente, comme un vrai musicien.",
                 "Le thème se change dans Réglages, chaque thème a son décor." };
        for (auto* s : raw) tips.add (fr (s));   // textes UTF-8 traduits une fois
        offset = savedOffset();
    }

    std::function<void (int)> onThemeStep;      // -1 = thème précédent, +1 = suivant
    std::function<void()> onKeyboardMode;       // le clavier d ordi passe en gamme : l éditeur reprend le clavier
    std::function<void()> onToggleKeyboard;     // carte « Notes jouées » : montrer / cacher le clavier du bas
    std::function<juce::String()> themeName;
    std::function<void (juce::Graphics&, juce::Rectangle<float>)> drawThemeArt;
    static constexpr int cardH = 150, gap = 10;

    void tick (float dt)
    {
        t += dt;
        manualPause = juce::jmax (0.0f, manualPause - dt);
        // défilement : tout seul (sauf souris dessus / juste après la molette), plus l'élan de la molette
        if (! isMouseOver (true) && manualPause <= 0.0f) offset += 16.0f * dt;
        offset += velocity * dt;
        velocity *= std::pow (0.02f, dt);
        if (std::abs (velocity) < 2.0f) velocity = 0.0f;

        const float lvl = juce::jlimit (0.0f, 1.0f, proc.outLevel.load() * 2.2f);
        level = juce::jmax (lvl, level * 0.9f);
        if (proc.isHostPlaying()) spin += dt * (float) (proc.getHostBpm() / 60.0) * juce::MathConstants<float>::pi * 0.5f;
        else spin += dt * 0.3f;
        if ((tipTimer += dt) > 9.0f) { tipTimer = 0.0f; tip = (tip + 1) % tips.size(); }
        if (isVisible() && getHeight() > 0) analyse();
        savedOffset() = offset;   // la colonne reste où elle était quand le thème change (l interface est reconstruite)
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (Palette::panel.withAlpha (0.6f));
        dz::fillRR (g, r, 10.0f);
        const float total = (float) (numCards * (cardH + gap));
        float o = std::fmod (offset, total);
        if (o < 0.0f) o += total;
        g.saveState();
        g.reduceClipRegion (getLocalBounds().reduced (0, 4));
        for (auto& cr : cardRects) cr = {};
        for (int rep = 0; rep < 3; ++rep)
            for (int c = 0; c < numCards; ++c)
            {
                const float y = rep * total + c * (float) (cardH + gap) - o + 8.0f;
                if (y > (float) getHeight() || y + cardH < 0.0f) continue;
                auto card = juce::Rectangle<float> (8.0f, y, r.getWidth() - 16.0f, (float) cardH);
                cardRects[(size_t) c] = card;
                paintCard (g, c, card);
            }
        g.restoreState();
        // fondu en haut et en bas
        const auto bgc = Palette::bg.interpolatedWith (Palette::panel, 0.6f);
        g.setGradientFill (juce::ColourGradient (bgc, 0.0f, 0.0f, bgc.withAlpha (0.0f), 0.0f, 28.0f, false));
        g.fillRect (r.withHeight (28.0f));
        g.setGradientFill (juce::ColourGradient (bgc.withAlpha (0.0f), 0.0f, r.getBottom() - 28.0f, bgc, 0.0f, r.getBottom(), false));
        g.fillRect (r.withTrimmedTop (r.getHeight() - 28.0f));
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        velocity -= w.deltaY * 2600.0f;
        manualPause = 4.0f;
    }
    void mouseDown (const juce::MouseEvent&) override { dragStart = offset; dragged = false; velocity = 0.0f; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (std::abs (e.getDistanceFromDragStartY()) > 4) dragged = true;
        if (dragged) { offset = dragStart - (float) e.getDistanceFromDragStartY(); manualPause = 4.0f; repaint(); }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (dragged) { dragged = false; return; }
        for (int c = 0; c < numCards; ++c)
            if (cardRects[(size_t) c].contains (e.position))
            {
                const auto card = cardRects[(size_t) c];
                switch (c)
                {
                    case cTip:   tip = (tip + 1) % tips.size(); tipTimer = 0.0f; break;
                    case cTheme: if (onThemeStep) onThemeStep (e.position.x < card.getX() + 34.0f ? -1 : 1); break;
                    case cKey:
                    {
                        // flèches = tonalité ; au milieu = choisir la gamme et jouer en gamme au clavier
                        const int k = proc.getKey();
                        if (e.position.x < card.getX() + 34.0f) proc.setParam ("key", (float) ((k + 11) % 12));
                        else if (e.position.x > card.getRight() - 34.0f) proc.setParam ("key", (float) ((k + 1) % 12));
                        else showScaleMenu();
                        break;
                    }
                    case cSpectrum:   // flèches = volume de sortie, milieu = 0 dB
                    {
                        const float db = proc.getParam ("spcOut");
                        if (e.position.x < card.getX() + 34.0f) proc.setParam ("spcOut", juce::jmax (-24.0f, db - 1.0f));
                        else if (e.position.x > card.getRight() - 34.0f) proc.setParam ("spcOut", juce::jmin (6.0f, db + 1.0f));
                        else proc.setParam ("spcOut", 0.0f);
                        break;
                    }
                    case cBpm:   // flèches = tempo de Variant -1 / +1, milieu = choisir un tempo ou revenir à celui de FL
                    {
                        const float cur = (float) juce::roundToInt (proc.getHostBpm());
                        if (e.position.x < card.getX() + 34.0f) proc.bpmOverride.store (juce::jmax (40.0f, cur - 1.0f));
                        else if (e.position.x > card.getRight() - 34.0f) proc.bpmOverride.store (juce::jmin (240.0f, cur + 1.0f));
                        else showBpmMenu();
                        break;
                    }
                    case cNotes: if (onToggleKeyboard) onToggleKeyboard(); break;
                    case cArp:   flip ("arpOn"); break;
                    case cVar:   flip ("varOn"); break;
                    case cMetro: flip ("metroOn"); break;
                    default: break;
                }
                repaint();
                return;
            }
    }

private:
    enum { cSpectrum, cBpm, cKey, cArp, cNotes, cTip, cVar, cMetro, cTheme, numCards };

    // petites flèches ‹ › au milieu des côtés d une carte (cartes réglables)
    void sideArrows (juce::Graphics& g, juce::Rectangle<float> c)
    {
        for (int side = 0; side < 2; ++side)
        {
            auto a = juce::Rectangle<float> (24.0f, 24.0f).withCentre ({ side == 0 ? c.getX() + 12.0f : c.getRight() - 12.0f, c.getCentreY() });
            g.setColour (Palette::text.withAlpha (0.10f)); g.fillEllipse (a);
            g.setColour (Palette::text);
            g.setFont (uiFont (19.0f, juce::Font::bold));
            g.drawText (juce::String::fromUTF8 (side == 0 ? "‹" : "›"), a.translated (0.0f, -1.0f), juce::Justification::centred);
        }
    }

    void showBpmMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, fr ("Suivre le tempo de FL"), true, proc.bpmOverride.load() <= 1.0f);
        m.addSeparator();
        m.addSectionHeader (fr ("Tempo de Variant"));
        const int cur = juce::roundToInt (proc.getHostBpm());
        for (int b : { 70, 80, 85, 90, 95, 100, 110, 120, 128, 130, 135, 140, 145, 150, 160, 170, 174 })
            m.addItem (1000 + b, juce::String (b) + " BPM", true, proc.bpmOverride.load() > 1.0f && cur == b);
        juce::Component::SafePointer<SideTicker> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMaximumNumColumns (2), [self] (int r)
        {
            if (self == nullptr || r == 0) return;
            self->proc.bpmOverride.store (r == 1 ? 0.0f : (float) (r - 1000));
        });
    }

    void showScaleMenu()
    {
        juce::PopupMenu m, keys;
        const auto kn = theory::keyNames(), sn = theory::scaleNames();
        m.addSectionHeader (fr ("Gamme du clavier d'ordinateur"));
        for (int i = 0; i < sn.size(); ++i) m.addItem (200 + i, sn[i], true, proc.kbMode == 4 && i == proc.getScale());
        m.addSeparator();
        for (int i = 0; i < kn.size(); ++i) keys.addItem (100 + i, kn[i], true, i == proc.getKey());
        m.addSubMenu (fr ("Tonalité : ") + kn[proc.getKey()], keys);
        m.addItem (1, fr ("Clavier normal (toutes les notes)"), true, proc.kbMode != 4);
        juce::Component::SafePointer<SideTicker> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMaximumNumColumns (2), [self] (int r)
        {
            if (self == nullptr || r == 0) return;
            auto& pr = self->proc;
            if (r == 1) pr.kbMode = 1;
            else
            {
                if (r >= 200) pr.setParam ("scale", (float) (r - 200));
                else if (r >= 100) pr.setParam ("key", (float) (r - 100));
                pr.kbMode = 4;   // le clavier joue seulement les notes de la gamme
            }
            if (self->onKeyboardMode) self->onKeyboardMode();
        });
    }

    static float& savedOffset() { static float o = 0.0f; return o; }
    void flip (const char* id) { proc.setParam (id, proc.getParam (id) > 0.5f ? 0.0f : 1.0f); }

    // analyseur : FFT de la sortie, bandes logarithmiques de 30 Hz à 18 kHz
    void analyse()
    {
        std::array<float, fftSize * 2> buf {};
        proc.copyScope (buf.data(), fftSize);
        std::copy (buf.begin() + fftSize - scopeN, buf.begin() + fftSize, scope.begin());
        window.multiplyWithWindowingTable (buf.data(), fftSize);
        fft.performFrequencyOnlyForwardTransform (buf.data());
        const double sr = juce::jmax (8000.0, proc.getSampleRate());
        for (int b = 0; b < numBands; ++b)
        {
            const double f0 = 30.0 * std::pow (600.0, (double) b / numBands), f1 = 30.0 * std::pow (600.0, (double) (b + 1) / numBands);
            const int i0 = juce::jlimit (1, fftSize / 2 - 1, (int) (f0 / sr * fftSize)), i1 = juce::jlimit (i0 + 1, fftSize / 2, (int) (f1 / sr * fftSize) + 1);
            float m = 0.0f;
            for (int i = i0; i < i1; ++i) m = juce::jmax (m, buf[(size_t) i]);
            const float db = juce::Decibels::gainToDecibels (m / (float) fftSize * 4.0f, -90.0f);
            const float v = juce::jlimit (0.0f, 1.0f, (db + 72.0f) / 66.0f);
            auto& s = bands[(size_t) b];
            s = v > s ? v : s * 0.86f + v * 0.14f;
        }
    }

    void head (juce::Graphics& g, juce::Rectangle<float>& c, const juce::String& title, juce::Colour accent)
    {
        g.setColour (Palette::panel);
        dz::fillRR (g, c, 9.0f);
        g.setColour (accent.withAlpha (0.35f));
        dz::drawRR (g, c.reduced (0.5f), 9.0f, 1.0f);
        auto h = c.reduced (10.0f, 8.0f).removeFromTop (18.0f);
        g.setColour (accent);
        if (design::on()) { g.setFont (uiFont (14.0f, juce::Font::bold)); g.drawText (headTitle (title), h, juce::Justification::centredLeft, true); c = c.reduced (10.0f, 8.0f).withTrimmedTop (24.0f); return; }
        g.setFont (uiFont (14.0f, juce::Font::bold).withExtraKerningFactor (0.06f));
        g.drawText (title.toUpperCase(), h, juce::Justification::centredLeft, true);
        c = c.reduced (10.0f, 8.0f).withTrimmedTop (24.0f);
    }

    // grand interrupteur au bas d'une carte (arpège, variations, métronome)
    void bigSwitch (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour accent)
    {
        auto sw = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 120.0f), 30.0f);
        g.setColour (on ? accent : Palette::text.withAlpha (0.12f));
        dz::fillRR (g, sw, 15.0f);
        const float kx = on ? sw.getRight() - 27.0f : sw.getX() + 3.0f;
        g.setColour (on ? Palette::bg : Palette::text.withAlpha (0.7f));
        g.fillEllipse (kx, sw.getY() + 3.0f, 24.0f, 24.0f);
        g.setColour (on ? Palette::bg : Palette::text.withAlpha (0.75f));
        g.setFont (uiFont (14.0f, juce::Font::bold));
        g.drawText (on ? "ON" : "OFF", on ? sw.withTrimmedRight (28.0f) : sw.withTrimmedLeft (28.0f), juce::Justification::centred);
    }

    void paintCard (juce::Graphics& g, int kind, juce::Rectangle<float> c)
    {
        switch (kind)
        {
            case cSpectrum:   // toutes les fréquences, du grave (gauche) à l'aigu (droite), en miroir autour du centre
            {
                {
                    const float db = proc.getParam ("spcOut");
                    head (g, c, fr ("Sortie") + "  " + (db > 0.05f ? "+" : "") + juce::String (db, 1) + " dB", Palette::mint);
                }
                sideArrows (g, c);
                c = c.reduced (30.0f, 0.0f);
                const float cy = c.getCentreY(), half = c.getHeight() * 0.5f;
                g.setColour (Palette::text.withAlpha (0.10f));
                g.fillRect (c.getX(), cy - 0.5f, c.getWidth(), 1.0f);
                const float bw = c.getWidth() / (float) numBands;
                for (int b = 0; b < numBands; ++b)
                {
                    const float v = bands[(size_t) b];
                    const float hh = juce::jmax (1.5f, v * half);
                    const auto col = Palette::mint.interpolatedWith (Palette::pink, (float) b / numBands).withAlpha (0.4f + 0.6f * v);
                    g.setColour (col);
                    dz::fillRR (g, c.getX() + b * bw + 0.6f, cy - hh, juce::jmax (1.0f, bw - 1.2f), hh * 2.0f, 1.5f);
                }
                break;
            }
            case cBpm:   // vinyle qui tourne au tempo de FL
            {
                head (g, c, juce::String (juce::roundToInt (proc.getHostBpm())) + " BPM", Palette::peach);
                sideArrows (g, c);
                {
                    auto lab = c.removeFromBottom (18.0f);
                    g.setColour (proc.bpmOverride.load() > 1.0f ? Palette::peach : Palette::text.withAlpha (0.65f));
                    g.setFont (uiFont (14.0f));
                    g.drawText (proc.bpmOverride.load() > 1.0f ? fr ("tempo de Variant") : fr ("tempo de FL"), lab, juce::Justification::centred);
                    c.removeFromBottom (4.0f);
                }
                const float R = juce::jmin (c.getWidth(), c.getHeight()) * 0.5f;
                const auto ctr = c.getCentre();
                g.setColour (juce::Colours::black.withAlpha (Palette::light ? 0.75f : 0.55f));
                g.fillEllipse (ctr.x - R, ctr.y - R, R * 2.0f, R * 2.0f);
                g.setColour (juce::Colours::white.withAlpha (0.07f));
                for (float rr = R * 0.45f; rr < R; rr += 3.5f) g.drawEllipse (ctr.x - rr, ctr.y - rr, rr * 2.0f, rr * 2.0f, 0.8f);
                juce::Path shine; shine.addPieSegment (ctr.x - R, ctr.y - R, R * 2.0f, R * 2.0f, spin, spin + 0.6f, 0.45f);
                g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillPath (shine);
                g.setColour (Palette::peach); g.fillEllipse (ctr.x - R * 0.32f, ctr.y - R * 0.32f, R * 0.64f, R * 0.64f);
                g.setColour (Palette::bg); g.fillEllipse (ctr.x - 3.0f, ctr.y - 3.0f, 6.0f, 6.0f);
                break;
            }
            case cNotes:   // notes jouées sur un mini clavier
            {
                head (g, c, fr ("Notes jouées"), Palette::blue);
                {
                    auto lab = c.removeFromBottom (18.0f);
                    g.setColour (Palette::text.withAlpha (0.65f));
                    g.setFont (uiFont (14.0f));
                    g.drawText (fr ("clic : afficher le clavier"), lab, juce::Justification::centred);
                    c.removeFromBottom (4.0f);
                }
                const int lo = 48, hi = 84;
                int whites = 0; for (int n = lo; n < hi; ++n) if (! juce::MidiMessage::isMidiNoteBlack (n)) ++whites;
                const float ww = c.getWidth() / (float) whites;
                int wi = 0;
                for (int n = lo; n < hi; ++n)
                    if (! juce::MidiMessage::isMidiNoteBlack (n))
                    {
                        const bool on = proc.keyboardState.isNoteOnForChannels (0xffff, n);
                        g.setColour (on ? Palette::blue : Palette::keyWhite.withAlpha (0.85f));
                        dz::fillRR (g, c.getX() + wi * ww + 0.5f, c.getY() + 10.0f, ww - 1.0f, c.getHeight() - 10.0f, 2.0f);
                        ++wi;
                    }
                wi = 0;
                for (int n = lo; n < hi; ++n)
                {
                    if (! juce::MidiMessage::isMidiNoteBlack (n)) { ++wi; continue; }
                    const bool on = proc.keyboardState.isNoteOnForChannels (0xffff, n);
                    g.setColour (on ? Palette::pink : Palette::keyBlack);
                    dz::fillRR (g, c.getX() + wi * ww - ww * 0.32f, c.getY() + 10.0f, ww * 0.64f, (c.getHeight() - 10.0f) * 0.6f, 1.5f);
                }
                break;
            }
            case cKey:   // tonalité : clic à gauche = un demi-ton plus bas, à droite = plus haut
            {
                head (g, c, fr ("Tonalité"), Palette::lavender);
                const auto kn = theory::keyNames();
                const auto sn = theory::scaleNames();
                auto big = c.removeFromTop (c.getHeight() * 0.62f);
                g.setColour (Palette::text);
                g.setFont (uiFont (40.0f, juce::Font::bold));
                g.drawText (kn[juce::jlimit (0, kn.size() - 1, proc.getKey())], big, juce::Justification::centred);
                g.setColour (Palette::lavender);
                g.setFont (uiFont (26.0f, juce::Font::bold));
                g.drawText (juce::String::fromUTF8 ("‹"), big.removeFromLeft (30.0f), juce::Justification::centred);
                g.drawText (juce::String::fromUTF8 ("›"), big.removeFromRight (30.0f), juce::Justification::centred);
                g.setColour (Palette::text.withAlpha (0.8f));
                g.setFont (uiFont (14.0f));
                auto bottom = c.removeFromBottom (18.0f);
                g.drawFittedText (sn[juce::jlimit (0, sn.size() - 1, proc.getScale())].upToFirstOccurrenceOf (" (", false, false), c.toNearestInt(), juce::Justification::centred, 2);
                g.setColour (proc.kbMode == 4 ? Palette::lavender : Palette::text.withAlpha (0.6f));
                g.drawText (proc.kbMode == 4 ? fr ("clavier en gamme") : fr ("clic : choisir la gamme"), bottom, juce::Justification::centred);
                break;
            }
            case cArp:   // arpège en un clic, les pas s'allument quand il tourne
            {
                head (g, c, fr ("Arpège"), Palette::lavender);
                const bool on = proc.getParam ("arpOn") > 0.5f;
                auto steps = c.removeFromTop (c.getHeight() - 38.0f).reduced (0.0f, 4.0f);
                const int n = 8;
                const int cur = (int) (t * 4.0f) % n;
                const float sw = steps.getWidth() / n;
                for (int i = 0; i < n; ++i)
                {
                    const float hgt = steps.getHeight() * (0.35f + 0.65f * (float) ((i * 5 + 3) % n) / (n - 1));
                    const bool lit = on && i == cur;
                    g.setColour (lit ? Palette::pink : Palette::lavender.withAlpha (on ? 0.55f : 0.18f));
                    dz::fillRR (g, steps.getX() + i * sw + 2.0f, steps.getBottom() - hgt, sw - 4.0f, hgt, 3.0f);
                }
                bigSwitch (g, c, on, Palette::lavender);
                break;
            }
            case cVar:   // variations à chaque note
            {
                head (g, c, "Variations", Palette::peach);
                const bool on = proc.getParam ("varOn") > 0.5f;
                auto dots = c.removeFromTop (c.getHeight() - 38.0f);
                for (int i = 0; i < 5; ++i)
                {
                    const float wob = on ? std::sin (t * 3.0f + i * 1.3f) * 6.0f : 0.0f;
                    const auto ctr = juce::Point<float> (dots.getX() + dots.getWidth() * (0.12f + 0.19f * i), dots.getCentreY() + wob);
                    g.setColour (Palette::peach.withAlpha (on ? 0.35f + 0.13f * i : 0.15f));
                    g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (ctr));
                }
                bigSwitch (g, c, on, Palette::peach);
                break;
            }
            case cMetro:   // métronome : le balancier suit le tempo
            {
                head (g, c, fr ("Métronome"), Palette::mint);
                const bool on = proc.getParam ("metroOn") > 0.5f;
                auto top = c.removeFromTop (c.getHeight() - 38.0f);
                const float beat = (float) (proc.getHostBpm() / 60.0);
                const float ang = on ? std::sin (t * beat * juce::MathConstants<float>::pi) * 0.55f : 0.0f;
                const auto pivot = juce::Point<float> (top.getCentreX(), top.getBottom() - 2.0f);
                const float len = top.getHeight() - 6.0f;
                juce::Path body;
                body.addTriangle (pivot.x - 26.0f, pivot.y, pivot.x + 26.0f, pivot.y, pivot.x, top.getY());
                g.setColour (Palette::mint.withAlpha (0.15f)); g.fillPath (body);
                const auto tip2 = pivot + juce::Point<float> (std::sin (ang) * len, -std::cos (ang) * len);
                g.setColour (on ? Palette::mint : Palette::text.withAlpha (0.4f));
                g.drawLine ({ pivot, tip2 }, 2.5f);
                g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (pivot + (tip2 - pivot) * 0.7f));
                bigSwitch (g, c, on, Palette::mint);
                break;
            }
            case cTip:   // astuce de Kick (texte lisible, change toute seule, clic = suivante)
            {
                head (g, c, fr ("Astuce"), Palette::lavender);
                g.setColour (Palette::text.withAlpha (0.92f));
                g.setFont (uiFont (14.0f));
                g.drawFittedText (tips[tip], c.toNearestInt(), juce::Justification::topLeft, 5, 0.9f);
                break;
            }
            default:  // le thème : son dessin, clic = changer de thème
            {
                head (g, c, themeName ? themeName() : fr ("Thème"), Palette::pink);
                if (drawThemeArt) { g.saveState(); g.reduceClipRegion (c.toNearestInt()); drawThemeArt (g, c); g.restoreState(); }
                // flèches pour passer d un thème à l autre sans quitter la carte
                for (int side = 0; side < 2; ++side)
                {
                    auto a = juce::Rectangle<float> (26.0f, 26.0f).withCentre ({ side == 0 ? c.getX() + 13.0f : c.getRight() - 13.0f, c.getCentreY() });
                    g.setColour (Palette::bg.withAlpha (0.75f)); g.fillEllipse (a);
                    g.setColour (Palette::text);
                    g.setFont (uiFont (20.0f, juce::Font::bold));
                    g.drawText (juce::String::fromUTF8 (side == 0 ? "‹" : "›"), a.translated (0.0f, -1.0f), juce::Justification::centred);
                }
                break;
            }
        }
    }

    VariantProcessor& proc;
    juce::StringArray tips;
    int tip = 0;
    float t = 0.0f, offset = 0.0f, level = 0.0f, spin = 0.0f, tipTimer = 0.0f, velocity = 0.0f, manualPause = 0.0f, dragStart = 0.0f;
    bool dragged = false;
    static constexpr int fftOrder = 11, fftSize = 1 << fftOrder, numBands = 40, scopeN = 1024;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, numBands> bands {};
    std::array<float, scopeN> scope {};
    std::array<juce::Rectangle<float>, numCards> cardRects {};
};
