#pragma once

// Décor propre à chaque thème (V3) : dessiné derrière tout le contenu, en couleurs très douces pour que les cartes
// restent lisibles. Le même dessin, plus marqué, sert d'aperçu dans la colonne qui défile.
// a = intensité (1 = fond de la fenêtre, plus = aperçu), t = temps (animations lentes).
namespace themeart
{
    inline juce::Colour ink (juce::uint32 c, float alpha, float a) { return juce::Colour (c).withAlpha (juce::jlimit (0.0f, 1.0f, alpha * a)); }

    inline void star (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col)
    {
        juce::Path p; p.addStar (c, 5, r * 0.45f, r, 0.0f);
        g.setColour (col); g.fillPath (p);
    }

    // motif de keffieh : filet en losanges, bandes épaisses avec feuilles d'olivier, bandes fines
    inline void keffiyeh (juce::Graphics& g, juce::Rectangle<float> b, float a)
    {
        g.setColour (ink (0xffffffff, 0.05f, a));
        for (float x = b.getX() - b.getHeight(); x < b.getRight(); x += 16.0f)
        {
            g.drawLine (x, b.getY(), x + b.getHeight(), b.getBottom(), 1.0f);
            g.drawLine (x + b.getHeight(), b.getY(), x, b.getBottom(), 1.0f);
        }
        auto band = [&] (float y, float h)
        {
            g.setColour (ink (0xff111111, 0.35f, a)); g.fillRect (b.getX(), y, b.getWidth(), h);
            g.setColour (ink (0xfff2f0ea, 0.16f, a));
            for (float x = b.getX(); x < b.getRight(); x += 11.0f)
            {
                juce::Path leaf; leaf.addEllipse (x, y + h * 0.5f - 2.5f, 8.0f, 5.0f);
                leaf.applyTransform (juce::AffineTransform::rotation (((int) (x / 11.0f) % 2 == 0) ? 0.6f : -0.6f, x + 4.0f, y + h * 0.5f));
                g.fillPath (leaf);
            }
        };
        for (float y = b.getY() + 40.0f; y < b.getBottom(); y += 170.0f) { band (y, 14.0f); g.setColour (ink (0xff111111, 0.3f, a)); g.fillRect (b.getX(), y + 20.0f, b.getWidth(), 3.0f); g.fillRect (b.getX(), y - 9.0f, b.getWidth(), 3.0f); }
    }

    inline void watermelon (juce::Graphics& g, juce::Point<float> c, float r, float a)
    {
        juce::Path rind; rind.addPieSegment (c.x - r, c.y - r, r * 2.0f, r * 2.0f, juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi * 3.0f, 0.0f);
        g.setColour (ink (0xff149954, 0.5f, a)); g.fillPath (rind);
        juce::Path flesh; flesh.addPieSegment (c.x - r * 0.82f, c.y - r * 0.82f, r * 1.64f, r * 1.64f, juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi * 3.0f, 0.0f);
        g.setColour (ink (0xffe4312b, 0.55f, a)); g.fillPath (flesh);
        g.setColour (ink (0xff111111, 0.6f, a));
        for (int i = 0; i < 5; ++i) g.fillEllipse (c.x - r * (0.25f + 0.12f * (i % 3)) - 2.0f, c.y + r * 0.1f + i * r * 0.1f - r * 0.3f, 3.0f, 5.0f);
    }

    inline void oliveBranch (juce::Graphics& g, juce::Point<float> from, float len, float angle, float a)
    {
        juce::Path stem; stem.startNewSubPath (from); stem.lineTo (from.x + std::cos (angle) * len, from.y + std::sin (angle) * len);
        g.setColour (ink (0xff6b8f4a, 0.55f, a)); g.strokePath (stem, juce::PathStrokeType (2.0f));
        for (int i = 1; i < 8; ++i)
        {
            const float u = (float) i / 8.0f;
            const juce::Point<float> p (from.x + std::cos (angle) * len * u, from.y + std::sin (angle) * len * u);
            for (int s = -1; s <= 1; s += 2)
            {
                juce::Path leaf; leaf.addEllipse (-9.0f, -3.0f, 18.0f, 6.0f);
                leaf.applyTransform (juce::AffineTransform::rotation (angle + s * 0.8f).translated (p.x + std::cos (angle + s * 0.8f) * 8.0f, p.y + std::sin (angle + s * 0.8f) * 8.0f));
                g.setColour (ink (0xff8fb36a, 0.5f, a)); g.fillPath (leaf);
            }
        }
    }

    inline void phi (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col)
    {
        g.setColour (col);
        g.drawEllipse (c.x - r, c.y - r * 0.8f, r * 2.0f, r * 1.6f, r * 0.28f);
        g.fillRect (c.x - r * 0.14f, c.y - r * 1.5f, r * 0.28f, r * 3.0f);
    }

    inline void paint (juce::Graphics& g, juce::Rectangle<float> b, int themeIndex, float t, float a = 1.0f)
    {
        const auto& list = themes::list();
        const juce::String name = juce::String::fromUTF8 (list[(size_t) juce::jlimit (0, (int) list.size() - 1, themeIndex)].name);
        juce::Random rr (1234 + themeIndex);
        const float W = b.getWidth(), H = b.getHeight();

        if (name == "Palestine")
        {
            keffiyeh (g, b, a);
            // bandeau aux couleurs du drapeau en haut, pastèques, rameau d'olivier, clé du retour
            const juce::uint32 cols[] = { 0xff111111, 0xffffffff, 0xff149954 };
            for (int k = 0; k < 3; ++k) { g.setColour (ink (cols[k], 0.25f, a)); g.fillRect (b.getX(), b.getY() + k * 3.0f, W, 3.0f); }
            juce::Path tri; tri.addTriangle (b.getX(), b.getY(), b.getX(), b.getY() + 9.0f, b.getX() + 40.0f, b.getY() + 4.5f);
            g.setColour (ink (0xffe4312b, 0.35f, a)); g.fillPath (tri);
            watermelon (g, { b.getX() + W * 0.12f, b.getBottom() - H * 0.12f }, juce::jmin (W, H) * 0.09f, a);
            watermelon (g, { b.getRight() - W * 0.08f, b.getY() + H * 0.35f }, juce::jmin (W, H) * 0.06f, a);
            oliveBranch (g, { b.getRight() - W * 0.3f, b.getBottom() - 30.0f }, juce::jmin (W, H) * 0.3f, -0.5f, a);
            // clé du retour
            const juce::Point<float> k (b.getX() + W * 0.85f, b.getBottom() - H * 0.2f);
            g.setColour (ink (0xffc9a227, 0.35f, a));
            g.drawEllipse (k.x - 10.0f, k.y - 10.0f, 20.0f, 20.0f, 3.0f);
            g.fillRect (k.x + 9.0f, k.y - 1.5f, 40.0f, 3.0f);
            g.fillRect (k.x + 38.0f, k.y, 3.0f, 10.0f); g.fillRect (k.x + 44.0f, k.y, 3.0f, 8.0f);
            return;
        }
        if (name == "La France insoumise")
        {
            g.setGradientFill (juce::ColourGradient (ink (0xff8e44ff, 0.16f, a), b.getX(), b.getY(), ink (0xffe8332f, 0.08f, a), b.getRight(), b.getBottom(), false));
            g.fillRect (b);
            phi (g, { b.getRight() - W * 0.14f, b.getBottom() - H * 0.28f }, juce::jmin (W, H) * 0.12f, ink (0xffb04fd6, 0.16f, a));
            phi (g, { b.getX() + W * 0.08f, b.getY() + H * 0.3f }, juce::jmin (W, H) * 0.05f, ink (0xffe8332f, 0.14f, a));
            // slogan en filigrane, en biais
            g.saveState();
            g.addTransform (juce::AffineTransform::rotation (-0.12f, b.getCentreX(), b.getCentreY()));
            g.setColour (ink (0xffffffff, 0.06f, a));
            g.setFont (uiFont (juce::jmax (18.0f, H * 0.07f), juce::Font::bold));
            for (int i = 0; i < 4; ++i)
                g.drawText (juce::String::fromUTF8 ("L'AVENIR EN COMMUN  \xcf\x86  "), juce::Rectangle<float> (b.getX() - 100.0f, b.getY() + H * (0.15f + 0.25f * i), W + 200.0f, H * 0.1f), juce::Justification::centred, false);
            g.restoreState();
            // étoiles rouges qui scintillent
            for (int i = 0; i < 14; ++i) star (g, { b.getX() + rr.nextFloat() * W, b.getY() + rr.nextFloat() * H }, 3.0f + 2.0f * std::sin (t * 1.5f + i), ink (0xffe8332f, 0.2f, a));
            return;
        }
        if (name == juce::String::fromUTF8 ("Brésil"))
        {
            const auto c = b.getCentre();
            juce::Path d; d.addQuadrilateral (c.x, c.y - H * 0.38f, c.x + W * 0.42f, c.y, c.x, c.y + H * 0.38f, c.x - W * 0.42f, c.y);
            g.setColour (ink (0xffffd23f, 0.07f, a)); g.fillPath (d);
            const float R = juce::jmin (W, H) * 0.22f;
            g.setColour (ink (0xff2c5fd6, 0.10f, a)); g.fillEllipse (c.x - R, c.y - R, R * 2.0f, R * 2.0f);
            juce::Path arc; arc.addCentredArc (c.x, c.y + R * 0.9f, R * 1.4f, R * 1.1f, 0.0f, -0.75f, 0.75f, true);
            g.setColour (ink (0xffffffff, 0.12f, a)); g.strokePath (arc, juce::PathStrokeType (R * 0.12f));
            for (int i = 0; i < 22; ++i) star (g, { c.x - R * 0.8f + rr.nextFloat() * R * 1.6f, c.y - R * 0.1f + rr.nextFloat() * R * 0.8f }, 2.5f, ink (0xffffffff, 0.2f, a));
            // feuilles de palmier dans les coins
            for (int corner = 0; corner < 2; ++corner)
            {
                const juce::Point<float> base (corner == 0 ? b.getX() : b.getRight(), b.getBottom());
                for (int k = 0; k < 6; ++k)
                {
                    const float ang = (corner == 0 ? -1.4f : -1.75f) + (corner == 0 ? 0.22f : -0.22f) * k;
                    juce::Path leaf; leaf.addEllipse (0.0f, -8.0f, H * 0.3f, 16.0f);
                    leaf.applyTransform (juce::AffineTransform::rotation (ang).translated (base));
                    g.setColour (ink (0xff2fbf71, 0.10f, a)); g.fillPath (leaf);
                }
            }
            return;
        }
        if (name == "Minuit")
        {
            for (int i = 0; i < 70; ++i)
            {
                const float tw = 0.5f + 0.5f * std::sin (t * (0.7f + rr.nextFloat()) + i);
                g.setColour (ink (0xffffffff, 0.05f + 0.15f * tw, a));
                const float s = 1.0f + rr.nextFloat() * 1.8f;
                g.fillEllipse (b.getX() + rr.nextFloat() * W, b.getY() + rr.nextFloat() * H, s, s);
            }
            const juce::Point<float> m (b.getRight() - W * 0.12f, b.getY() + H * 0.16f);
            const float R = juce::jmin (W, H) * 0.07f;
            g.setColour (ink (0xfff3e7b3, 0.18f, a));
            g.fillEllipse (m.x - R, m.y - R, R * 2.0f, R * 2.0f);   // croissant : la lune, puis une ombre de la couleur du fond
            g.setColour (Palette::bg);
            g.fillEllipse (m.x - R * 0.55f, m.y - R * 1.1f, R * 2.0f, R * 2.0f);
            return;
        }
        if (name == juce::String::fromUTF8 ("Néon") || name == "Y2K skate")
        {
            // soleil rayé + grille en perspective (synthwave)
            const juce::Point<float> s (b.getCentreX(), b.getBottom() - H * 0.28f);
            const float R = juce::jmin (W, H) * 0.2f;
            g.saveState();
            g.reduceClipRegion (juce::Rectangle<float> (s.x - R, s.y - R, R * 2.0f, R).toNearestInt());
            g.setGradientFill (juce::ColourGradient (ink (0xffff4fd8, 0.16f, a), s.x, s.y - R, ink (0xffffb84d, 0.16f, a), s.x, s.y, false));
            g.fillEllipse (s.x - R, s.y - R, R * 2.0f, R * 2.0f);
            g.restoreState();
            g.setColour (Palette::bg);
            for (int i = 0; i < 5; ++i) g.fillRect (s.x - R, s.y - R * (0.1f + 0.15f * i), R * 2.0f, 2.0f + i * 0.6f);
            g.setColour (ink (0xff4dd8ff, 0.12f, a));
            const float hy = s.y;
            for (int i = 0; i < 9; ++i) { const float y = hy + (b.getBottom() - hy) * std::pow ((float) i / 8.0f + std::fmod (t * 0.08f, 1.0f / 8.0f), 1.7f); g.drawLine (b.getX(), y, b.getRight(), y, 1.0f); }
            for (int i = -10; i <= 10; ++i) g.drawLine (s.x + i * 18.0f, hy, s.x + i * 90.0f, b.getBottom(), 1.0f);
            return;
        }
        if (name == "Aurore")
        {
            for (int k = 0; k < 3; ++k)
            {
                juce::Path p;
                const float yb = b.getY() + H * (0.15f + 0.1f * k);
                p.startNewSubPath (b.getX(), yb);
                for (int i = 0; i <= 40; ++i) p.lineTo (b.getX() + W * i / 40.0f, yb + std::sin (i * 0.3f + t * 0.4f + k) * H * 0.05f);
                p.lineTo (b.getRight(), yb + H * 0.25f); p.lineTo (b.getX(), yb + H * 0.25f); p.closeSubPath();
                const juce::uint32 cs[] = { 0xff6be3a6, 0xff58c7e0, 0xffa48cf0 };
                g.setGradientFill (juce::ColourGradient (ink (cs[k], 0.10f, a), 0.0f, yb, ink (cs[k], 0.0f, a), 0.0f, yb + H * 0.25f, false));
                g.fillPath (p);
            }
            for (int i = 0; i < 40; ++i) { g.setColour (ink (0xffffffff, 0.12f, a)); g.fillEllipse (b.getX() + rr.nextFloat() * W, b.getY() + rr.nextFloat() * H * 0.5f, 1.5f, 1.5f); }
            return;
        }
        if (name == "Braise")
        {
            g.setGradientFill (juce::ColourGradient (ink (0xffff6b3a, 0.0f, a), 0.0f, b.getBottom() - H * 0.4f, ink (0xffff6b3a, 0.10f, a), 0.0f, b.getBottom(), false));
            g.fillRect (b.withTrimmedTop (H * 0.6f));
            for (int i = 0; i < 40; ++i)
            {
                const float sp = 0.04f + rr.nextFloat() * 0.06f, x0 = rr.nextFloat();
                const float u = std::fmod (t * sp + rr.nextFloat(), 1.0f);
                g.setColour (ink (0xffffb36b, 0.25f * (1.0f - u), a));
                g.fillEllipse (b.getX() + W * x0 + std::sin (u * 9.0f + i) * 10.0f, b.getBottom() - u * H, 3.0f, 3.0f);
            }
            return;
        }
        if (name == juce::String::fromUTF8 ("Océan"))
        {
            for (int k = 0; k < 3; ++k)
            {
                juce::Path p;
                const float yb = b.getBottom() - H * (0.08f + 0.07f * k);
                p.startNewSubPath (b.getX(), b.getBottom());
                for (int i = 0; i <= 50; ++i) p.lineTo (b.getX() + W * i / 50.0f, yb + std::sin (i * 0.35f + t * (0.5f + 0.2f * k) + k) * 6.0f);
                p.lineTo (b.getRight(), b.getBottom()); p.closeSubPath();
                g.setColour (ink (0xff4fb3ff, 0.06f, a)); g.fillPath (p);
            }
            for (int i = 0; i < 26; ++i)
            {
                const float u = std::fmod (t * (0.03f + 0.03f * rr.nextFloat()) + rr.nextFloat(), 1.0f);
                const float s = 3.0f + rr.nextFloat() * 6.0f;
                g.setColour (ink (0xff4fe0d0, 0.18f * (1.0f - u), a));
                g.drawEllipse (b.getX() + rr.nextFloat() * W, b.getBottom() - u * H, s, s, 1.0f);
            }
            return;
        }
        if (name == "Noir & blanc")
        {
            for (float y = b.getY(); y < b.getBottom(); y += 12.0f)
                for (float x = b.getX(); x < b.getRight(); x += 12.0f)
                {
                    const float d = 0.6f + 3.0f * (1.0f - (y - b.getY()) / H) * ((x - b.getX()) / W);
                    g.setColour (ink (0xffffffff, 0.06f, a)); g.fillEllipse (x, y, d, d);
                }
            return;
        }
        if (name == juce::String::fromUTF8 ("Café"))
        {
            for (int i = 0; i < 24; ++i)
            {
                const juce::Point<float> c (b.getX() + rr.nextFloat() * W, b.getY() + rr.nextFloat() * H);
                juce::Path bean; bean.addEllipse (-9.0f, -6.0f, 18.0f, 12.0f);
                bean.applyTransform (juce::AffineTransform::rotation (rr.nextFloat() * 3.0f).translated (c));
                g.setColour (ink (0xff8a5a3a, 0.16f, a)); g.fillPath (bean);
                juce::Path seam; seam.startNewSubPath (-7.0f, 0.0f); seam.quadraticTo (0.0f, 3.0f, 7.0f, 0.0f);
                seam.applyTransform (juce::AffineTransform::rotation (rr.nextFloat() * 3.0f).translated (c));
                g.setColour (ink (0xff1a1613, 0.3f, a)); g.strokePath (seam, juce::PathStrokeType (1.2f));
            }
            for (int k = 0; k < 3; ++k)   // vapeur
            {
                juce::Path st; const float x = b.getRight() - W * 0.18f + k * 14.0f;
                st.startNewSubPath (x, b.getBottom() - 20.0f);
                for (int i = 1; i < 20; ++i) st.lineTo (x + std::sin (i * 0.5f + t + k) * 6.0f, b.getBottom() - 20.0f - i * 6.0f);
                g.setColour (ink (0xffefe5d8, 0.08f, a)); g.strokePath (st, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour (ink (0xffd9a66b, 0.08f, a)); g.drawEllipse (b.getX() + W * 0.1f, b.getY() + H * 0.6f, 90.0f, 90.0f, 6.0f);   // trace de tasse
            return;
        }
        if (name == "Porcelaine")
        {
            for (int i = 0; i < 9; ++i)
            {
                const juce::Point<float> c (b.getX() + W * (0.1f + 0.4f * (i % 3)), b.getY() + H * (0.15f + 0.35f * (i / 3)));
                g.setColour (ink (0xff3d7bff, 0.08f, a));
                for (int k = 0; k < 8; ++k)
                {
                    juce::Path petal; petal.addEllipse (-6.0f, -22.0f, 12.0f, 22.0f);
                    petal.applyTransform (juce::AffineTransform::rotation (k * juce::MathConstants<float>::twoPi / 8.0f).translated (c));
                    g.strokePath (petal, juce::PathStrokeType (1.2f));
                }
                g.drawEllipse (c.x - 30.0f, c.y - 30.0f, 60.0f, 60.0f, 1.0f);
            }
            return;
        }
        if (name == "Papier")
        {
            g.setColour (ink (0xff3f7fc0, 0.10f, a));
            for (float y = b.getY() + 30.0f; y < b.getBottom(); y += 26.0f) g.drawLine (b.getX(), y, b.getRight(), y, 1.0f);
            g.setColour (ink (0xffc4566e, 0.18f, a)); g.drawLine (b.getX() + 60.0f, b.getY(), b.getX() + 60.0f, b.getBottom(), 1.5f);
            g.setColour (ink (0xff2a2520, 0.12f, a));   // petites notes de musique griffonnées
            for (int i = 0; i < 10; ++i)
            {
                const float x = b.getX() + 90.0f + rr.nextFloat() * (W - 120.0f), y = b.getY() + 40.0f + rr.nextFloat() * (H - 60.0f);
                g.fillEllipse (x, y, 9.0f, 7.0f); g.fillRect (x + 7.5f, y - 22.0f, 1.6f, 25.0f);
            }
            return;
        }
        if (name == "Sakura")
        {
            juce::Path br; br.startNewSubPath (b.getRight(), b.getY() + 20.0f); br.quadraticTo (b.getRight() - W * 0.2f, b.getY() + 60.0f, b.getRight() - W * 0.35f, b.getY() + 30.0f);
            g.setColour (ink (0xff5a3a3a, 0.2f, a)); g.strokePath (br, juce::PathStrokeType (5.0f));
            for (int i = 0; i < 30; ++i)
            {
                const float u = std::fmod (t * (0.03f + 0.03f * rr.nextFloat()) + rr.nextFloat(), 1.0f);
                const juce::Point<float> c (b.getX() + rr.nextFloat() * W + std::sin (u * 8.0f + i) * 20.0f, b.getY() + u * H);
                juce::Path petal; petal.addEllipse (-5.0f, -3.0f, 10.0f, 6.0f);
                petal.applyTransform (juce::AffineTransform::rotation (u * 6.0f + i).translated (c));
                g.setColour (ink (0xffe07a9a, 0.22f, a)); g.fillPath (petal);
            }
            return;
        }
        if (name == "Matcha")
        {
            for (int k = 0; k < 4; ++k)
            {
                const float x = k < 2 ? b.getX() + 14.0f + k * 22.0f : b.getRight() - 30.0f - (k - 2) * 22.0f;
                g.setColour (ink (0xff4f9a6a, 0.12f, a));
                g.fillRoundedRectangle (x, b.getY(), 12.0f, H, 6.0f);
                g.setColour (ink (0xff25302a, 0.2f, a));
                for (float y = b.getY() + 40.0f + k * 17.0f; y < b.getBottom(); y += 90.0f) g.fillRect (x - 1.0f, y, 14.0f, 3.0f);
            }
            return;
        }
        if (name == "Sable")
        {
            for (int k = 0; k < 3; ++k)
            {
                juce::Path p; const float yb = b.getBottom() - H * (0.1f + 0.08f * k);
                p.startNewSubPath (b.getX(), b.getBottom());
                for (int i = 0; i <= 40; ++i) p.lineTo (b.getX() + W * i / 40.0f, yb - std::sin (i * 0.18f + k * 2.0f) * 18.0f);
                p.lineTo (b.getRight(), b.getBottom()); p.closeSubPath();
                g.setColour (ink (0xffc8763a, 0.06f, a)); g.fillPath (p);
            }
            g.setColour (ink (0xffd9a04a, 0.12f, a)); g.fillEllipse (b.getRight() - W * 0.2f, b.getY() + H * 0.1f, 60.0f, 60.0f);
            return;
        }
        if (name == "Graphite" || name == "Y2K chrome")
        {
            g.setColour (ink (0xff8fb4d9, 0.05f, a));
            for (float x = b.getX(); x < b.getRight(); x += 20.0f) g.drawLine (x, b.getY(), x, b.getBottom(), 1.0f);
            for (float y = b.getY(); y < b.getBottom(); y += 20.0f) g.drawLine (b.getX(), y, b.getRight(), y, 1.0f);
            g.setColour (ink (0xff8fb4d9, 0.12f, a));
            g.drawEllipse (b.getRight() - 140.0f, b.getBottom() - 140.0f, 100.0f, 100.0f, 1.5f);
            g.drawLine (b.getRight() - 160.0f, b.getBottom() - 90.0f, b.getRight() - 20.0f, b.getBottom() - 90.0f, 1.0f);
            g.drawLine (b.getRight() - 90.0f, b.getBottom() - 160.0f, b.getRight() - 90.0f, b.getBottom() - 20.0f, 1.0f);
            return;
        }
        // thèmes des logiciels de musique : un motif de leur écran
        if (name == "FL Studio")   // pas à pas du channel rack
        {
            for (int row = 0; row < 4; ++row)
                for (int i = 0; i < 16; ++i)
                {
                    const bool on = ((i + row * 3) % 4 == 0) || (row == 2 && i % 2 == 1);
                    g.setColour (on ? ink (0xffff9b3d, 0.14f, a) : ink (0xffdde3e8, 0.04f, a));
                    g.fillRoundedRectangle (b.getX() + 20.0f + i * 24.0f, b.getBottom() - 120.0f + row * 26.0f, 20.0f, 22.0f, 3.0f);
                }
            return;
        }
        if (name == "Ableton Live")   // grille de clips
        {
            const juce::uint32 cs[] = { 0xff5bc0eb, 0xffb6e3a0, 0xffff6f61, 0xffc4a5ff, 0xffff9f43 };
            for (int col = 0; col < 6; ++col)
                for (int row = 0; row < 8; ++row)
                    if (rr.nextFloat() < 0.6f) { g.setColour (ink (cs[(col + row) % 5], 0.09f, a)); g.fillRect (b.getRight() - 6 * 60.0f + col * 60.0f, b.getY() + 20.0f + row * 22.0f, 56.0f, 18.0f); }
            return;
        }
        if (name == "Logic Pro" || name == "Cubase")   // régions avec forme d'onde / notes de piano roll
        {
            for (int row = 0; row < 5; ++row)
            {
                const float y = b.getBottom() - 30.0f - row * 30.0f, x0 = b.getX() + rr.nextFloat() * W * 0.3f;
                g.setColour (ink (name == "Cubase" ? 0xff4a90e2 : 0xff4b8bf5, 0.08f, a));
                g.fillRoundedRectangle (x0, y, W * 0.4f, 24.0f, 4.0f);
                g.setColour (ink (0xffffffff, 0.08f, a));
                for (int i = 0; i < 60; ++i) { const float hh = std::abs (std::sin (i * 0.7f + row)) * 9.0f; g.fillRect (x0 + 4.0f + i * (W * 0.4f - 8.0f) / 60.0f, y + 12.0f - hh, 1.5f, hh * 2.0f); }
            }
            return;
        }
        if (name == "Bitwig")   // câbles de modulation
        {
            for (int i = 0; i < 6; ++i)
            {
                juce::Path c; const float x1 = b.getX() + rr.nextFloat() * W, x2 = b.getX() + rr.nextFloat() * W;
                c.startNewSubPath (x1, b.getY()); c.cubicTo (x1, b.getY() + H * 0.5f, x2, b.getY() + H * 0.5f, x2, b.getBottom());
                g.setColour (ink (i % 2 ? 0xffff6a00 : 0xff53b8e6, 0.08f, a)); g.strokePath (c, juce::PathStrokeType (3.0f));
            }
            return;
        }
        if (name == "Pro Tools")   // tranches de console
        {
            for (int i = 0; i < 12; ++i)
            {
                const float x = b.getX() + 20.0f + i * 34.0f;
                g.setColour (ink (0xffe3e8ef, 0.05f, a)); g.fillRect (x + 12.0f, b.getBottom() - 170.0f, 4.0f, 150.0f);
                g.setColour (ink (0xff3db3e3, 0.12f, a)); g.fillRoundedRectangle (x + 4.0f, b.getBottom() - 60.0f - 80.0f * rr.nextFloat(), 20.0f, 10.0f, 2.0f);
            }
            return;
        }
        // Jungle / Désert : décor déjà dessiné par l'éditeur ; aperçu simple ici
        g.setColour (Palette::lavender.withAlpha (0.06f * a));
        for (int i = 0; i < 20; ++i) g.fillEllipse (b.getX() + rr.nextFloat() * W, b.getY() + rr.nextFloat() * H, 4.0f, 4.0f);
    }
}
