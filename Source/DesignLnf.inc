    // ===================================================================================================
    // Directions de design (refonte, inclus dans VariantLookAndFeel) : hiérarchie claire — une seule action
    // principale colorée par zone (propriété "primary"), tout le reste en boutons discrets ;
    // pas de pilules, pas de dégradés, pas de halos.
    // ===================================================================================================
    static juce::Colour actionColour() { return Palette::blue; }
    static juce::Colour inkOn (juce::Colour fill) { return fill.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff111111) : juce::Colours::white; }
    static bool isPrimary (const juce::Component& c) { return (bool) c.getProperties()["primary"]; }


    // ===================================================================================================
    // D « Orbite » : l'inverse de A/B/C — tout est rond, en verre, avec des dégradés et des halos doux.
    // ===================================================================================================
    // (une seule couleur d'action, en aplat : pas de dégradé)
    static juce::ColourGradient glowGrad (juce::Rectangle<float> r, float a = 1.0f)
    {
        return juce::ColourGradient (Palette::blue.withMultipliedAlpha (a), r.getX(), r.getY(), Palette::blue.withMultipliedAlpha (a), r.getRight(), r.getBottom(), false);
    }

    void drawRotaryO (juce::Graphics& g, juce::Rectangle<float> b, float pos, float a0, float a1, juce::Slider& s)
    {
        const auto c = b.getCentre();
        const float rad = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f;
        const bool en = s.isEnabled();
        const float th = juce::jlimit (4.0f, 8.0f, rad * 0.16f);
        const float ar = rad - th * 0.5f;
        const float an = a0 + pos * (a1 - a0);
        float fr0 = a0;
        if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) fr0 = a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0);
        // disque de verre au centre
        auto disc = juce::Rectangle<float> ((ar - th) * 2.0f, (ar - th) * 2.0f).withCentre (c);
        g.setColour (Palette::panel2.withAlpha (0.9f));
        g.fillEllipse (disc);
        g.setColour (Palette::text.withAlpha (s.isMouseOverOrDragging() ? 0.16f : 0.07f));
        g.drawEllipse (disc, 1.0f);
        juce::Path tr; tr.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
        g.setColour (Palette::text.withAlpha (0.10f));
        g.strokePath (tr, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (std::abs (an - fr0) > 0.001f)
        {
            juce::Path v; v.addCentredArc (c.x, c.y, ar, ar, 0.0f, juce::jmin (fr0, an), juce::jmax (fr0, an), true);
            const auto bb = b.reduced (2.0f);
            juce::ignoreUnused (bb);
            g.setColour (en ? Palette::blue : Palette::dim);
            g.strokePath (v, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // la valeur : une perle blanche au bout de l'arc
        g.setColour (en ? Palette::text : Palette::dim);
        g.fillEllipse (juce::Rectangle<float> (th * 1.25f, th * 1.25f).withCentre (c.getPointOnCircumference (ar, an)));
        g.setColour (Palette::text.withAlpha (en ? 1.0f : 0.4f));
        g.setFont (uiFont (rad > 26.0f ? 14.0f : 13.0f, juce::Font::bold));
        g.drawFittedText (s.getTextFromValue (s.getValue()), juce::Rectangle<float> ((ar - th) * 1.8f, 18.0f).withCentre (c.translated (0.0f, 1.0f)).toNearestInt(),
                          juce::Justification::centred, 1, 0.55f);
    }

    void drawButtonBackgroundO (juce::Graphics& g, juce::Button& b, bool over, bool down)
    {
        auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        const bool on = b.getToggleState();
        const float rr = r.getHeight() * 0.5f;   // pilule
        if (b.getProperties()["nav"].toString() == "dock")
        {
            // dock : une bulle par page ; la page ouverte = bulle en dégradé qui « s'allume »
            auto bub = r.reduced (4.0f, 2.0f);
            if (on) { g.setColour (Palette::text.withAlpha (0.12f)); g.fillRoundedRectangle (bub, 16.0f); }
            else if (over) { g.setColour (Palette::text.withAlpha (0.06f)); g.fillRoundedRectangle (bub, 16.0f); }
            if (on) { g.setColour (Palette::blue); g.fillRoundedRectangle (bub.getCentreX() - 12.0f, bub.getBottom() - 4.0f, 24.0f, 3.0f, 1.5f); }
            return;
        }
        if (b.getProperties().contains ("tab")) return;
        if (isPrimary (b) || on)
        {
            const float a = b.isEnabled() ? 1.0f : 0.4f;
            if (isPrimary (b)) g.setColour (Palette::blue.brighter (over ? 0.08f : 0.0f).withMultipliedAlpha (a));
            else g.setColour (Palette::text.withAlpha ((over ? 0.95f : 0.88f) * a));   // allumé : pastille claire, texte sombre
            g.fillRoundedRectangle (r, rr);
            if (down) { g.setColour (juce::Colours::black.withAlpha (0.12f)); g.fillRoundedRectangle (r, rr); }
            return;
        }
        g.setColour (Palette::text.withAlpha (down ? 0.16f : (over ? 0.12f : 0.07f)));
        g.fillRoundedRectangle (r, rr);
        g.setColour (Palette::text.withAlpha (over ? 0.20f : 0.08f));
        g.drawRoundedRectangle (r.reduced (0.5f), rr, 1.0f);
    }

    void drawToggleO (juce::Graphics& g, juce::ToggleButton& b, bool over)
    {
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const bool big = b.getHeight() >= 30;
        auto box = r.removeFromLeft (big ? 48.0f : 40.0f);
        auto sw = box.withSizeKeepingCentre (big ? 38.0f : 32.0f, big ? 22.0f : 18.0f);   // interrupteur rond
        if (on) g.setColour (Palette::blue); else g.setColour (Palette::text.withAlpha (over ? 0.20f : 0.13f));
        g.fillRoundedRectangle (sw, sw.getHeight() * 0.5f);
        const float k = sw.getHeight() - 4.0f;
        g.setColour (juce::Colours::white.withAlpha (on ? 1.0f : 0.85f));
        g.fillEllipse (on ? sw.getRight() - k - 2.0f : sw.getX() + 2.0f, sw.getY() + 2.0f, k, k);
        g.setColour (on ? Palette::text : Palette::text.withAlpha (0.75f));
        const auto text = b.getButtonText();
        auto area = r.withTrimmedRight (4.0f);
        float fs = big ? 15.0f : 14.0f;
        while (fs > 11.0f && (float) juce::GlyphArrangement::getStringWidthInt (uiFont (fs), text) > area.getWidth()) fs -= 0.5f;
        g.setFont (uiFont (fs));
        g.drawFittedText (text, area.toNearestInt(), juce::Justification::centredLeft, area.getHeight() >= fs * 2.1f ? 2 : 1, 0.75f);
    }

    void drawComboO (juce::Graphics& g, int w, int h, bool down, juce::ComboBox& box)
    {
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w - 2.0f, (float) h - 2.0f).reduced (0.5f);
        const bool over = box.isMouseOver (true) || down;
        const float rr = juce::jmin (r.getHeight() * 0.5f, 16.0f);
        g.setColour (Palette::text.withAlpha (over ? 0.12f : 0.07f));
        g.fillRoundedRectangle (r, rr);
        g.setColour (Palette::text.withAlpha (over ? 0.22f : 0.09f));
        g.drawRoundedRectangle (r, rr, 1.0f);
        // petit rond avec le chevron
        auto dot = juce::Rectangle<float> (18.0f, 18.0f).withCentre ({ (float) w - 17.0f, (float) h * 0.5f - 1.0f });
        g.setColour (Palette::text.withAlpha (0.10f)); g.fillEllipse (dot);
        juce::Path chev;
        const float ax = dot.getCentreX(), ay = dot.getCentreY();
        chev.startNewSubPath (ax - 3.5f, ay - 1.5f); chev.lineTo (ax, ay + 2.0f); chev.lineTo (ax + 3.5f, ay - 1.5f);
        g.setColour (Palette::text.withAlpha (over ? 0.95f : 0.7f));
        g.strokePath (chev, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawRotaryD (juce::Graphics& g, juce::Rectangle<float> b, float pos, float a0, float a1, juce::Slider& s)
    {
        if (design::orbit()) { drawRotaryO (g, b, pos, a0, a1, s); return; }
        const auto c = b.getCentre();
        const float rad = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 4.0f;
        const bool en = s.isEnabled();
        auto acc = en ? s.findColour (juce::Slider::rotarySliderFillColourId) : Palette::dim;
        if (! design::studio()) acc = en ? (design::paper() ? Palette::text : actionColour()) : Palette::dim;
        const float an = a0 + pos * (a1 - a0);
        float fr0 = a0;
        if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) fr0 = a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0);
        const float th = design::studio() ? 4.0f : 2.0f;
        const float ar = rad - th;
        juce::Path tr; tr.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
        g.setColour (Palette::text.withAlpha (design::paper() ? 0.16f : 0.12f));
        g.strokePath (tr, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        if (design::console())
        {
            // graduations de console : 11 petits traits autour de l'anneau
            g.setColour (Palette::text.withAlpha (0.22f));
            for (int i = 0; i <= 10; ++i)
            {
                const float a = a0 + (a1 - a0) * (float) i / 10.0f;
                g.drawLine (juce::Line<float> (c.getPointOnCircumference (rad + 0.5f, a), c.getPointOnCircumference (rad + 3.5f, a)), 1.0f);
            }
        }
        if (std::abs (an - fr0) > 0.001f)
        {
            juce::Path v; v.addCentredArc (c.x, c.y, ar, ar, 0.0f, juce::jmin (fr0, an), juce::jmax (fr0, an), true);
            g.setColour (acc);
            g.strokePath (v, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        }
        // aiguille : un trait net vers la valeur (la position se lit sans lire le chiffre)
        g.setColour (en ? Palette::text : Palette::dim);
        g.drawLine (juce::Line<float> (c.getPointOnCircumference (ar * 0.70f, an), c.getPointOnCircumference (ar - th * 0.5f - 1.0f, an)), design::paper() ? 2.0f : 1.6f);
        if (s.isMouseOverOrDragging())
        {
            g.setColour (Palette::text.withAlpha (0.06f));
            g.fillEllipse (juce::Rectangle<float> (ar * 1.2f, ar * 1.2f).withCentre (c));
        }
        g.setColour (Palette::text.withAlpha (en ? 1.0f : 0.4f));
        g.setFont (uiFont (rad > 26.0f ? 14.0f : 13.0f, design::paper() ? juce::Font::plain : juce::Font::bold));
        g.drawFittedText (s.getTextFromValue (s.getValue()), juce::Rectangle<float> (ar * 1.4f, 18.0f).withCentre (c.translated (0.0f, 1.0f)).toNearestInt(),
                          juce::Justification::centred, 1, 0.55f);
    }

    void drawTabD (juce::Graphics& g, juce::Button& b, bool on, bool over)
    {
        auto t = b.getLocalBounds().toFloat();
        const auto nav = b.getProperties()["nav"].toString();
        if (nav == "top")   // version B : onglets en haut, icône + nom, la page ouverte soulignée (trait épais)
        {
            if (over && ! on) { g.setColour (Palette::text.withAlpha (0.05f)); g.fillRect (t.reduced (2.0f, 4.0f)); }
            if (on) { g.setColour (design::paper() ? Palette::text : actionColour()); g.fillRect (t.getX() + 8.0f, t.getBottom() - 3.0f, t.getWidth() - 16.0f, 3.0f); }
            return;
        }
        if (nav == "row")   // version C : menu en liste, la page ouverte en bloc plein de la couleur d'action
        {
            auto rt = t.reduced (8.0f, 2.0f);
            if (on) { g.setColour (actionColour()); g.fillRoundedRectangle (rt, design::radius (5.0f)); }
            else if (over) { g.setColour (Palette::text.withAlpha (0.06f)); g.fillRoundedRectangle (rt, design::radius (5.0f)); }
            return;
        }
        if (b.getProperties().contains ("rail"))   // barre des espaces : icône + nom, fond plein pour l espace ouvert
        {
            auto rt = t.reduced (6.0f, 1.0f);
            if (on) { g.setColour (design::paper() ? Palette::text : Palette::text.withAlpha (0.10f)); g.fillRoundedRectangle (rt, design::radius (4.0f)); }
            else if (over) { g.setColour (Palette::text.withAlpha (0.05f)); g.fillRoundedRectangle (rt, design::radius (4.0f)); }
            if (on && ! design::paper()) { g.setColour (actionColour()); g.fillRect (0.0f, rt.getY() + 10.0f, 3.0f, rt.getHeight() - 20.0f); }
            return;
        }
        if (design::paper())   // barre latérale : rangée inversée (encre pleine) pour la page ouverte
        {
            if (on) { g.setColour (Palette::text); g.fillRect (t.reduced (0.0f, 1.0f)); }
            else if (over) { g.setColour (Palette::text.withAlpha (0.06f)); g.fillRect (t.reduced (0.0f, 1.0f)); }
            return;
        }
        if (design::studio())  // barre d'icônes : fond clair + trait de couleur à gauche pour la page ouverte
        {
            if (on || over) { g.setColour (Palette::text.withAlpha (on ? 0.10f : 0.05f)); g.fillRoundedRectangle (t.reduced (6.0f, 2.0f), 3.0f); }
            if (on) { g.setColour (actionColour()); g.fillRect (t.getX(), t.getY() + 8.0f, 2.0f, t.getHeight() - 16.0f); }
            return;
        }
        // Console : onglets texte, la page ouverte soulignée d'un trait ambre
        if (over && ! on) { g.setColour (Palette::text.withAlpha (0.04f)); g.fillRect (t.reduced (2.0f, 6.0f)); }
        if (on) { g.setColour (actionColour()); g.fillRect (t.getX() + 10.0f, t.getBottom() - 2.0f, t.getWidth() - 20.0f, 2.0f); }
    }

    void drawButtonBackgroundD (juce::Graphics& g, juce::Button& b, bool over, bool down)
    {
        if (design::orbit()) { drawButtonBackgroundO (g, b, over, down); return; }
        auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        const bool on = b.getToggleState();
        const float rr = design::radius (4.0f);
        if (b.getProperties().contains ("tab")) { drawTabD (g, b, on, over); return; }
        if (isPrimary (b))
        {
            // l'action principale de la zone : la seule surface pleine de la couleur d'action
            g.setColour (actionColour().brighter (over ? 0.08f : 0.0f).darker (down ? 0.12f : 0.0f).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f));
            g.fillRoundedRectangle (r, rr);
            return;
        }
        if (design::paper())
        {
            if (on) { g.setColour (Palette::text); g.fillRect (r); return; }
            if (over) { g.setColour (Palette::text.withAlpha (0.06f)); g.fillRect (r); }
            g.setColour (Palette::text.withAlpha (over ? 0.9f : 0.45f));
            g.drawRect (r, 1.0f);
            return;
        }
        if (design::console())
        {
            if (on)
            {
                g.setColour (actionColour().withAlpha (0.10f)); g.fillRoundedRectangle (r, rr);
                g.setColour (actionColour()); g.drawRoundedRectangle (r.reduced (0.5f), rr, 1.0f);
                return;
            }
            if (over || down) { g.setColour (Palette::text.withAlpha (down ? 0.08f : 0.04f)); g.fillRoundedRectangle (r, rr); }
            g.setColour (Palette::text.withAlpha (over ? 0.40f : 0.18f));
            g.drawRoundedRectangle (r.reduced (0.5f), rr, 1.0f);
            return;
        }
        // Studio : aplats gris sans contour ; allumé = plus clair + trait de couleur en bas
        g.setColour (Palette::text.withAlpha (on ? 0.16f : (down ? 0.12f : (over ? 0.09f : 0.055f))));
        g.fillRoundedRectangle (r, rr);
        if (on) { g.setColour (actionColour()); g.fillRect (r.getX() + 6.0f, r.getBottom() - 2.0f, r.getWidth() - 12.0f, 2.0f); }
    }

    void drawButtonTextD (juce::Graphics& g, juce::TextButton& button)
    {
        const bool on = button.getToggleState();
        const bool en = button.isEnabled();
        if (button.getProperties().contains ("tab"))
        {
            const int idx = (int) button.getProperties()["tabIndex"];
            const auto nav = button.getProperties()["nav"].toString();
            if (nav == "dock")
            {
                // D : grosse icône dans la bulle, le nom en dessous
                auto rr = button.getLocalBounds().toFloat().reduced (4.0f, 2.0f);
                const auto ink = on ? Palette::text : Palette::text.withAlpha (button.isOver() ? 0.9f : 0.55f);
                drawTabIcon (g, idx, juce::Rectangle<float> (rr.getCentreX() - 12.0f, rr.getY() + 9.0f, 24.0f, 24.0f), ink);
                g.setColour (ink);
                g.setFont (uiFont (13.0f, on ? juce::Font::bold : juce::Font::plain));
                g.drawFittedText (button.getButtonText(), rr.withTrimmedTop (36.0f).withTrimmedBottom (3.0f).toNearestInt(), juce::Justification::centredTop, 1, 0.7f);
                return;
            }
            if (nav == "top" || nav == "row")
            {
                // B : icône + nom côte à côte · C : rangée de liste (icône, nom en grand ; sur fond plein quand ouverte)
                auto row = button.getLocalBounds().toFloat().reduced (nav == "row" ? 20.0f : 10.0f, 0.0f);
                const auto ink = nav == "row" ? (on ? inkOn (actionColour()) : Palette::text.withAlpha (button.isOver() ? 0.95f : 0.7f))
                                              : (on ? Palette::text : Palette::text.withAlpha (button.isOver() ? 0.9f : 0.6f));
                const float isz = nav == "row" ? 20.0f : 18.0f;
                const auto font = uiFont (nav == "row" ? 16.0f : 14.5f, on ? juce::Font::bold : juce::Font::plain);
                if (nav == "top")
                {
                    // le groupe icône + nom est centré dans l'onglet
                    const float tw = (float) juce::GlyphArrangement::getStringWidthInt (font, button.getButtonText());
                    row = row.withSizeKeepingCentre (juce::jmin (row.getWidth(), isz + 8.0f + tw), row.getHeight());
                }
                drawTabIcon (g, idx, row.removeFromLeft (isz).withSizeKeepingCentre (isz, isz), (on && nav == "top" && ! design::paper()) ? actionColour() : ink);
                row.removeFromLeft (nav == "row" ? 14.0f : 8.0f);
                g.setColour (ink);
                g.setFont (font);
                g.drawFittedText (button.getButtonText(), row.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
                return;
            }
            if (button.getProperties().contains ("rail"))
            {
                auto rr = button.getLocalBounds().toFloat();
                const auto rink = (design::paper() && on) ? Palette::bg : (on ? Palette::text : Palette::text.withAlpha (button.isOver() ? 0.85f : 0.6f));
                drawTabIcon (g, idx, juce::Rectangle<float> (rr.getCentreX() - 11.0f, rr.getY() + 10.0f, 22.0f, 22.0f), (on && ! design::paper()) ? actionColour() : rink);
                g.setColour (rink);
                g.setFont (uiFont (12.5f, on ? juce::Font::bold : juce::Font::plain));
                g.drawFittedText (button.getButtonText(), rr.withTrimmedTop (36.0f).withTrimmedBottom (4.0f).toNearestInt(), juce::Justification::centredTop, 1, 0.7f);
                return;
            }
            const auto ink = design::paper() ? (on ? Palette::bg : Palette::text.withAlpha (button.isOver() ? 1.0f : 0.75f))
                                             : (on ? Palette::text : Palette::text.withAlpha (button.isOver() ? 0.85f : 0.55f));
            auto row = button.getLocalBounds().toFloat();
            if (design::studio())   // icône seule (le nom est dans l'infobulle et en titre de page)
            {
                drawTabIcon (g, idx, row.withSizeKeepingCentre (20.0f, 20.0f), on ? actionColour() : ink);
                return;
            }
            if (design::paper())
            {
                row.reduce (14.0f, 0.0f);
                drawTabIcon (g, idx, row.removeFromLeft (16.0f).withSizeKeepingCentre (16.0f, 16.0f), ink);
                row.removeFromLeft (12.0f);
                g.setColour (ink);
                g.setFont (uiFont (15.0f));
                g.drawFittedText (button.getButtonText(), row.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
                return;
            }
            g.setColour (ink);
            g.setFont (uiFont (15.5f, on ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText (button.getButtonText(), row.withTrimmedBottom (2.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
            return;
        }
        juce::Colour ink = Palette::text;
        if (isPrimary (button)) ink = inkOn (actionColour());
        else if (on && design::orbit()) ink = Palette::bg;
        else if (on) ink = design::paper() ? Palette::bg : (design::console() ? actionColour() : Palette::text);
        ink = ink.withMultipliedAlpha (en ? 1.0f : 0.4f);
        const auto font = uiFont (juce::jmin (14.5f, (float) button.getHeight() * 0.5f), isPrimary (button) ? juce::Font::bold : juce::Font::plain);
        g.setFont (font);
        auto area = button.getLocalBounds().reduced (6, 2);
        if (button.isDown()) area.translate (0, 1);
        const auto text = button.getButtonText();
        if (text.isNotEmpty() && icons::isIcon (text[0]))
        {
            const auto rest = text.substring (1).trimStart();
            const float isz = juce::jmin ((float) area.getHeight(), font.getHeight() * 1.1f);
            const float tw = rest.isEmpty() ? 0.0f : (float) juce::GlyphArrangement::getStringWidthInt (font, rest);
            const float gap = rest.isEmpty() ? 0.0f : isz * 0.45f;
            auto row = area.toFloat().withSizeKeepingCentre (juce::jmin ((float) area.getWidth(), isz + gap + tw), (float) area.getHeight());
            icons::draw (g, text[0], row.removeFromLeft (isz).withSizeKeepingCentre (isz, isz), ink);
            g.setColour (ink);
            if (rest.isNotEmpty()) { row.removeFromLeft (gap); g.drawFittedText (rest, row.toNearestInt(), juce::Justification::centredLeft, 1); }
            return;
        }
        g.setColour (ink);
        g.drawFittedText (text, area, juce::Justification::centred, 2, 0.75f);
    }

    void drawToggleD (juce::Graphics& g, juce::ToggleButton& b, bool over)
    {
        if (design::orbit()) { drawToggleO (g, b, over); return; }
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const bool big = b.getHeight() >= 30;
        if (big && design::studio())
        {
            g.setColour (Palette::text.withAlpha (over ? 0.08f : 0.05f));
            g.fillRoundedRectangle (r.reduced (1.0f), 3.0f);
        }
        auto box = r.removeFromLeft (big ? 40.0f : 28.0f);
        if (design::studio())
        {
            auto sw = box.withSizeKeepingCentre (26.0f, 14.0f);   // interrupteur rectangulaire
            g.setColour (on ? actionColour() : Palette::text.withAlpha (over ? 0.22f : 0.15f));
            g.fillRoundedRectangle (sw, 3.0f);
            g.setColour (on ? inkOn (actionColour()) : Palette::text.withAlpha (0.8f));
            g.fillRoundedRectangle (on ? sw.getRight() - 12.0f : sw.getX() + 2.0f, sw.getY() + 2.0f, 10.0f, 10.0f, 2.0f);
        }
        else if (design::paper())   // case à cocher à l'encre
        {
            auto sq = box.withSizeKeepingCentre (14.0f, 14.0f);
            if (on)
            {
                g.setColour (Palette::text); g.fillRect (sq);
                juce::Path ck; ck.startNewSubPath (sq.getX() + 3.0f, sq.getCentreY()); ck.lineTo (sq.getX() + 6.0f, sq.getBottom() - 3.5f); ck.lineTo (sq.getRight() - 3.0f, sq.getY() + 3.5f);
                g.setColour (Palette::bg); g.strokePath (ck, juce::PathStrokeType (1.8f));
            }
            else { g.setColour (Palette::text.withAlpha (over ? 1.0f : 0.7f)); g.drawRect (sq, 1.3f); }
        }
        else   // Console : voyant carré qui s'allume
        {
            auto sq = box.withSizeKeepingCentre (12.0f, 12.0f);
            g.setColour (on ? actionColour() : Palette::text.withAlpha (over ? 0.35f : 0.22f));
            g.fillRect (sq);
            if (! on) { g.setColour (Palette::panel); g.fillRect (sq.reduced (1.5f)); }
        }
        g.setColour (on ? Palette::text : Palette::text.withAlpha (0.72f));
        const auto text = b.getButtonText();
        auto area = r.withTrimmedRight (4.0f);
        float fs = big ? 15.0f : 14.0f;
        while (fs > 11.0f && (float) juce::GlyphArrangement::getStringWidthInt (uiFont (fs), text) > area.getWidth()) fs -= 0.5f;
        g.setFont (uiFont (fs));
        g.drawFittedText (text, area.toNearestInt(), juce::Justification::centredLeft, area.getHeight() >= fs * 2.1f ? 2 : 1, 0.75f);
    }

    void drawComboD (juce::Graphics& g, int w, int h, bool down, juce::ComboBox& box)
    {
        if (design::orbit()) { drawComboO (g, w, h, down, box); return; }
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w - 2.0f, (float) h - 2.0f).reduced (0.5f);
        const bool over = box.isMouseOver (true) || down;
        if (design::paper())
        {
            // champ « souligné » : pas de boîte, un filet d'encre en bas
            if (over) { g.setColour (Palette::text.withAlpha (0.05f)); g.fillRect (r); }
            g.setColour (Palette::text.withAlpha (over ? 1.0f : 0.7f));
            g.fillRect (r.getX(), r.getBottom() - 1.5f, r.getWidth(), 1.5f);
        }
        else
        {
            g.setColour (Palette::text.withAlpha (design::studio() ? (over ? 0.10f : 0.06f) : (over ? 0.05f : 0.0f)));
            g.fillRoundedRectangle (r, design::radius (3.0f));
            if (design::console()) { g.setColour (Palette::text.withAlpha (over ? 0.40f : 0.18f)); g.drawRoundedRectangle (r, design::radius (3.0f), 1.0f); }
        }
        juce::Path chev;
        const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
        chev.startNewSubPath (ax - 4.0f, ay - 2.0f); chev.lineTo (ax, ay + 2.0f); chev.lineTo (ax + 4.0f, ay - 2.0f);
        g.setColour (Palette::text.withAlpha (over ? 0.95f : 0.6f));
        g.strokePath (chev, juce::PathStrokeType (1.5f));
    }

    void drawPopupBgD (juce::Graphics& g, int w, int h)
    {
        const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
        g.setColour (design::paper() ? Palette::panel : Palette::panel2);
        g.fillRect (r);
        if (design::orbit()) { g.setColour (Palette::text.withAlpha (0.14f)); g.drawRect (r, 1.0f); return; }
        g.setColour (design::paper() ? Palette::text : Palette::text.withAlpha (0.16f));
        g.drawRect (r, 1.0f);
    }

    void drawPopupItemD (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                         bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcut,
                         const juce::Drawable* icon, const juce::Colour* textColour)
    {
        if (isSeparator)
        {
            g.setColour (Palette::text.withAlpha (0.14f));
            g.fillRect (area.getX() + 12, area.getCentreY(), area.getWidth() - 24, 1);
            return;
        }
        auto r = area.reduced (4, 0).toFloat();
        auto ink = textColour != nullptr ? *textColour : Palette::text;
        if (isHighlighted && isActive)
        {
            g.setColour (design::paper() ? Palette::text : Palette::text.withAlpha (0.09f));
            if (design::orbit()) { g.setColour (Palette::text.withAlpha (0.10f)); g.fillRoundedRectangle (r.reduced (0.0f, 1.0f), 8.0f); }
            else g.fillRect (r);
            if (design::paper()) ink = Palette::bg;
        }
        auto t = area.reduced (14, 0);
        auto box = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ (float) t.getX() + 6.0f, (float) t.getCentreY() });
        if (isTicked) { g.setColour (design::paper() && isHighlighted ? Palette::bg : actionColour()); g.fillRect (box.reduced (2.0f)); }
        t.removeFromLeft (22);
        if (icon != nullptr)
        {
            auto ia = t.removeFromLeft (t.getHeight() * 3 / 2 + 6).reduced (0, 3).toFloat();
            icon->drawWithin (g, ia.withTrimmedRight (6.0f), juce::RectanglePlacement::centred, 1.0f);
        }
        if (hasSubMenu)
        {
            auto a = t.removeFromRight (14).toFloat();
            juce::Path p; p.startNewSubPath (a.getX() + 4, a.getCentreY() - 4.0f); p.lineTo (a.getX() + 8.0f, a.getCentreY()); p.lineTo (a.getX() + 4, a.getCentreY() + 4.0f);
            g.setColour (ink.withAlpha (0.7f));
            g.strokePath (p, juce::PathStrokeType (1.5f));
        }
        if (shortcut.isNotEmpty()) { g.setColour (Palette::dim); g.setFont (uiFont (13.0f)); g.drawText (shortcut, t, juce::Justification::centredRight); }
        g.setColour (isActive ? ink : Palette::dim.withAlpha (0.5f));
        g.setFont (uiFont (14.5f, isTicked ? juce::Font::bold : juce::Font::plain));
        g.drawFittedText (text, t, juce::Justification::centredLeft, 1, 0.8f);
    }
