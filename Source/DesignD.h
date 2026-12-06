#pragma once
// =====================================================================================================
// Version D « Orbite » : ce que A / B / C n'ont pas.
//   - Morph : un pad XY dont les 4 coins sont 4 versions du son ; on glisse entre elles (ou le point tourne tout seul, « Orbite »)
//   - Remonter le temps : chaque réglage fait à la main laisse un point sur une ligne ; on glisse dessus pour revenir en arrière
//   - Barre de commande (Ctrl + K) : on tape ce qu'on cherche (page, effet, thème, action) et Entrée
// =====================================================================================================

namespace orbit
{
    // réglages qui façonnent le son (le morph et les dés n'y touchent qu'à eux : pas aux notes, à l'arpège ni au slicer)
    inline bool shapesSound (const juce::String& id)
    {
        if (id.startsWith ("fx") && id.length() > 3 && juce::CharacterFunctions::isDigit (id[2]))
            return ! id.endsWith ("Type") && ! id.endsWith ("On");
        if (id.startsWith ("syn_") || id == "synMix") return true;
        static const juce::StringArray ids { "attack", "decay", "sustain", "release", "envAtkTen", "envDecTen", "envRelTen",
                                             "glideTime", "glideCurve", "spcWidth", "velTone" };
        return ids.contains (id);
    }

    struct Params
    {
        std::vector<juce::RangedAudioParameter*> list;   // ceux du morph
        explicit Params (VariantProcessor& p)
        {
            for (auto* a : p.getParameters())
                if (auto* f = dynamic_cast<juce::AudioParameterFloat*> (a))
                    if (shapesSound (f->paramID)) list.push_back (f);
        }
        std::vector<float> now() const { std::vector<float> v; v.reserve (list.size()); for (auto* p : list) v.push_back (p->getValue()); return v; }
        void set (const std::vector<float>& v) const
        {
            for (size_t i = 0; i < list.size() && i < v.size(); ++i)
                if (std::abs (list[i]->getValue() - v[i]) > 1.0e-4f) list[i]->setValueNotifyingHost (v[i]);
        }
    };

    inline juce::String plain (juce::String s)
    {
        s = s.toLowerCase();
        static const char* from[] = { "\xc3\xa0", "\xc3\xa2", "\xc3\xa4", "\xc3\xa9", "\xc3\xa8", "\xc3\xaa", "\xc3\xab", "\xc3\xae", "\xc3\xaf", "\xc3\xb4", "\xc3\xb6", "\xc3\xb9", "\xc3\xbb", "\xc3\xbc", "\xc3\xa7", "\xc5\x93" };
        static const char* to[]   = { "a", "a", "a", "e", "e", "e", "e", "i", "i", "o", "o", "u", "u", "u", "c", "oe" };
        for (int i = 0; i < 16; ++i) s = s.replace (juce::String::fromUTF8 (from[i]), to[i]);
        return s;
    }

    inline void titleText (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, float size = 19.0f)
    {
        g.setColour (Palette::text);
        g.setFont (uiFont (size * 0.86f, juce::Font::bold));
        g.drawFittedText (t, r, juce::Justification::centredLeft, 1, 0.8f);
    }

    //==================================================================================================
    // Pad Morph
    class MorphPad : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        MorphPad (VariantProcessor& p, Params& pr) : proc (p), params (pr)
        {
            setTooltip (fr ("Morph : chaque coin est une version de ton son. Glisse le point pour passer de l'une à l'autre (clic sur un coin = y aller)"));
        }
        std::function<void()> onMoved;
        bool ready() const { for (auto& c : proc.orbitUi.corners) if (c.size() != params.list.size()) return false; return true; }

        void apply()
        {
            auto& o = proc.orbitUi;
            if (! ready()) return;
            const float x = o.x, y = o.y;
            std::vector<float> v (params.list.size());
            for (size_t i = 0; i < v.size(); ++i)
            {
                const float top = o.corners[0][i] + (o.corners[1][i] - o.corners[0][i]) * x;
                const float bot = o.corners[2][i] + (o.corners[3][i] - o.corners[2][i]) * x;
                v[i] = juce::jlimit (0.0f, 1.0f, top + (bot - top) * y);
            }
            params.set (v);
        }

        void paint (juce::Graphics& g) override
        {
            auto& o = proc.orbitUi;
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            const float rr = 14.0f;
            g.setColour (Palette::bg);
            g.fillRoundedRectangle (r, rr);
            // les 4 coins : chacun sa teinte, qui s'efface vers le centre (on voit de quel son on est proche)
            const juce::Colour cc[] = { Palette::blue, Palette::mint, Palette::peach, Palette::pink };
            const juce::Point<float> cp[] = { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight() };
            {
                juce::Graphics::ScopedSaveState ss (g);
                juce::Path clip; clip.addRoundedRectangle (r, rr);
                g.reduceClipRegion (clip);
                for (int k = 0; k < 4; ++k)
                {
                    juce::ColourGradient gr (cc[k].withAlpha (ready() ? 0.22f : 0.08f), cp[k].x, cp[k].y, cc[k].withAlpha (0.0f), cp[k].x + (k % 2 == 0 ? 1.0f : -1.0f) * r.getWidth() * 0.75f, cp[k].y, true);
                    g.setGradientFill (gr);
                    g.fillRect (r);
                }
                // grille fine
                g.setColour (Palette::text.withAlpha (0.06f));
                for (int i = 1; i < 4; ++i)
                {
                    g.fillRect (r.getX() + r.getWidth() * (float) i / 4.0f, r.getY(), 1.0f, r.getHeight());
                    g.fillRect (r.getX(), r.getY() + r.getHeight() * (float) i / 4.0f, r.getWidth(), 1.0f);
                }
            }
            g.setColour (Palette::text.withAlpha (0.12f));
            g.drawRoundedRectangle (r, rr, 1.0f);
            // numéros des coins
            for (int k = 0; k < 4; ++k)
            {
                auto b = juce::Rectangle<float> (26.0f, 26.0f).withCentre (cp[k] + juce::Point<float> (k % 2 == 0 ? 20.0f : -20.0f, k < 2 ? 20.0f : -20.0f));
                const bool hot = hotCorner == k;
                g.setColour (cc[k].withAlpha (hot ? 1.0f : 0.85f));
                g.fillEllipse (b);
                g.setColour (Colourize::inkFor (cc[k]));
                g.setFont (uiFont (13.0f, juce::Font::bold));
                g.drawText (juce::String (k + 1), b, juce::Justification::centred);
            }
            if (! ready())
            {
                g.setColour (Palette::text.withAlpha (0.8f));
                g.setFont (uiFont (14.0f));
                g.drawFittedText (fr ("Lance les dés pour remplir les 4 coins, ou mémorise tes propres sons dans chaque coin"),
                                  r.reduced (40.0f, 30.0f).toNearestInt(), juce::Justification::centred, 4);
                return;
            }
            // trace d'orbite
            if (o.orbitOn)
            {
                g.setColour (Palette::text.withAlpha (0.18f));
                g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.8f, r.getHeight() * 0.8f).withCentre (r.getCentre()), 1.2f);
            }
            // le point : halo + perle
            const auto pt = juce::Point<float> (r.getX() + 14.0f + o.x * (r.getWidth() - 28.0f), r.getY() + 14.0f + o.y * (r.getHeight() - 28.0f));
            g.setColour (Palette::text.withAlpha (0.25f));
            g.fillRect (pt.x - 0.5f, r.getY() + 8.0f, 1.0f, r.getHeight() - 16.0f);   // repères en croix : position lisible
            g.fillRect (r.getX() + 8.0f, pt.y - 0.5f, r.getWidth() - 16.0f, 1.0f);
            g.setColour (Palette::text);
            g.fillEllipse (juce::Rectangle<float> (16.0f, 16.0f).withCentre (pt));
            g.setColour (Palette::bg);
            g.drawEllipse (juce::Rectangle<float> (16.0f, 16.0f).withCentre (pt), 2.0f);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            const int k = cornerAt (e.position);
            if (k >= 0 && ready()) { goTo ((float) (k % 2), (float) (k / 2)); return; }
            drag (e);
        }
        void mouseDrag (const juce::MouseEvent& e) override { drag (e); }
        void mouseMove (const juce::MouseEvent& e) override { const int k = cornerAt (e.position); if (k != hotCorner) { hotCorner = k; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { hotCorner = -1; repaint(); }

        void goTo (float x, float y)
        {
            proc.orbitUi.x = juce::jlimit (0.0f, 1.0f, x);
            proc.orbitUi.y = juce::jlimit (0.0f, 1.0f, y);
            apply();
            repaint();
            if (onMoved) onMoved();
        }

    private:
        VariantProcessor& proc;
        Params& params;
        int hotCorner = -1;
        int cornerAt (juce::Point<float> p) const
        {
            const auto r = getLocalBounds().toFloat();
            const juce::Point<float> cp[] = { r.getTopLeft() + juce::Point<float> (20, 20), r.getTopRight() + juce::Point<float> (-20, 20),
                                              r.getBottomLeft() + juce::Point<float> (20, -20), r.getBottomRight() + juce::Point<float> (-20, -20) };
            for (int k = 0; k < 4; ++k) if (p.getDistanceFrom (cp[k]) < 15.0f) return k;
            return -1;
        }
        void drag (const juce::MouseEvent& e)
        {
            if (! ready()) return;
            const auto r = getLocalBounds().toFloat().reduced (15.0f);
            goTo ((e.position.x - r.getX()) / r.getWidth(), (e.position.y - r.getY()) / r.getHeight());
        }

        struct Colourize { static juce::Colour inkFor (juce::Colour c) { return c.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff15101f) : juce::Colours::white; } };
    };

    //==================================================================================================
    // Ligne du temps : un point par changement fait à la main
    class TimeLine : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit TimeLine (VariantProcessor& p) : proc (p)
        {
            setTooltip (fr ("Remonter le temps : chaque point est un moment où tu as changé un réglage. Glisse pour revenir en arrière (les sons chargés ne changent pas)"));
        }
        std::function<void (int)> onTravel;   // index du moment choisi

        void paint (juce::Graphics& g) override
        {
            auto& o = proc.orbitUi;
            auto r = getLocalBounds().toFloat();
            auto track = r.withSizeKeepingCentre (r.getWidth() - 24.0f, 8.0f).withY (r.getY() + 16.0f);
            g.setColour (Palette::text.withAlpha (0.08f));
            g.fillRoundedRectangle (track, 4.0f);
            const int n = (int) o.moments.size();
            if (n == 0) return;
            const int cur = o.at < 0 ? n - 1 : o.at;
            auto xOf = [&] (int i) { return n <= 1 ? track.getRight() : track.getX() + track.getWidth() * (float) i / (float) (n - 1); };
            // partie « vécue » jusqu'au moment affiché
            {
                auto done = track.withRight (xOf (cur));
                g.setColour (Palette::blue);
                if (done.getWidth() > 0.5f) g.fillRoundedRectangle (done, 4.0f);
            }
            for (int i = 0; i < n; ++i)
            {
                const auto c = juce::Point<float> (xOf (i), track.getCentreY());
                const bool on = i == cur, hot = i == hover;
                g.setColour (on ? Palette::text : Palette::text.withAlpha (hot ? 0.9f : (i <= cur ? 0.55f : 0.28f)));
                const float d = on ? 14.0f : (hot ? 10.0f : (n > 60 ? 4.0f : 6.0f));
                g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c));
            }
            // légende : quel moment, il y a combien de temps
            const int show = hover >= 0 ? hover : cur;
            const double ago = (juce::Time::getMillisecondCounterHiRes() - o.times[(size_t) show]) / 1000.0;
            juce::String when = ago < 5.0 ? fr ("à l'instant") : (ago < 60.0 ? fr ("il y a {n} s").replace ("{n}", juce::String ((int) ago))
                                                                    : fr ("il y a {n} min").replace ("{n}", juce::String ((int) (ago / 60.0))));
            if (show == n - 1 && o.at < 0) when = fr ("maintenant");
            g.setColour (Palette::dim);
            g.setFont (uiFont (13.0f));
            g.drawText (fr ("Moment") + " " + juce::String (show + 1) + " / " + juce::String (n) + "  \xc2\xb7  " + when,
                        r.withTrimmedTop (30.0f).reduced (12.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, true);
        }
        void mouseDown (const juce::MouseEvent& e) override { pick (e); }
        void mouseDrag (const juce::MouseEvent& e) override { pick (e); }
        void mouseMove (const juce::MouseEvent& e) override { const int h = indexAt (e.position.x); if (h != hover) { hover = h; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }

    private:
        VariantProcessor& proc;
        int hover = -1;
        int indexAt (float x) const
        {
            const int n = (int) proc.orbitUi.moments.size();
            if (n == 0) return -1;
            const float w = (float) getWidth() - 24.0f;
            return juce::jlimit (0, n - 1, n <= 1 ? 0 : juce::roundToInt ((x - 12.0f) / w * (float) (n - 1)));
        }
        void pick (const juce::MouseEvent& e)
        {
            const int i = indexAt (e.position.x);
            if (i < 0) return;
            const int cur = proc.orbitUi.at < 0 ? (int) proc.orbitUi.moments.size() - 1 : proc.orbitUi.at;
            if (i != cur && onTravel) onTravel (i);
            repaint();
        }
    };

    //==================================================================================================
    // Colonne « Labo » de la version D : Morph + Remonter le temps (chaque partie s'ouvre et se ferme)
    class Lab : public juce::Component, private juce::Timer
    {
    public:
        explicit Lab (VariantProcessor& p) : proc (p), params (p), pad (p, params), time (p)
        {
            addAndMakeVisible (pad);
            addAndMakeVisible (time);
            for (auto* b : { &memo, &dice, &now })
            {
                addAndMakeVisible (b);
                b->setClickingTogglesState (false);
            }
            dice.getProperties().set ("primary", true);
            dice.setTooltip (fr ("Dés : le coin 1 garde ton son, les coins 2, 3 et 4 en deviennent des variations (enveloppe, effets, synthé)"));
            memo.setTooltip (fr ("Mémoriser ici : le son actuel devient celui du coin le plus proche du point"));
            now.setTooltip (fr ("Revenir au dernier moment (tes derniers réglages)"));
            dice.onClick = [this] { rollDice(); };
            memo.onClick = [this] { memorize(); };
            now.onClick = [this] { const int n = (int) proc.orbitUi.moments.size(); if (n > 0) travel (n - 1); proc.orbitUi.at = -1; time.repaint(); };
            addAndMakeVisible (orbitOn);
            orbitOn.setToggleState (proc.orbitUi.orbitOn, juce::dontSendNotification);
            orbitOn.setTooltip (fr ("Orbite : le point tourne tout seul dans le pad, au tempo (tant que la fenêtre de Variant est ouverte)"));
            orbitOn.onClick = [this] { proc.orbitUi.orbitOn = orbitOn.getToggleState(); if (proc.orbitUi.orbitOn && ! pad.ready()) rollDice(); pad.repaint(); };
            addAndMakeVisible (bars);
            bars.addItemList ({ "1 " + fr ("mesure"), "2 " + fr ("mesures"), "4 " + fr ("mesures"), "8 " + fr ("mesures") }, 1);
            bars.setSelectedItemIndex (proc.orbitUi.orbitBars == 1 ? 0 : proc.orbitUi.orbitBars == 2 ? 1 : proc.orbitUi.orbitBars == 4 ? 2 : 3, juce::dontSendNotification);
            bars.setTooltip (fr ("Durée d'un tour d'orbite"));
            bars.onChange = [this] { const int v[] = { 1, 2, 4, 8 }; proc.orbitUi.orbitBars = v[juce::jlimit (0, 3, bars.getSelectedItemIndex())]; };
            const juce::Component::SafePointer<Lab> safe (this);
            for (auto* h : { &morphHead, &timeHead }) { addAndMakeVisible (h); h->onToggle = [safe] { juce::MessageManager::callAsync ([safe] { if (auto* l = safe.getComponent()) { l->resized(); l->repaint(); if (l->onLayout) l->onLayout(); } }); }; }
            morphHead.key = "lab.morph"; morphHead.title = fr ("Morph");
            timeHead.key = "lab.time"; timeHead.title = fr ("Remonter le temps");
            time.onTravel = [this] (int i) { travel (i); };
            startTimerHz (30);
        }

        std::function<void()> onLayout;
        std::function<void (const juce::String&)> onToast;   // petit message de confirmation dans la barre d'état
        std::function<void()> onTravelled;   // la ligne du temps a remis des réglages : ne pas compter ça comme un changement

        // un moment de plus sur la ligne du temps (appelé par l'éditeur quand un réglage fait à la main est fini)
        void addMoment (const std::vector<float>& all)
        {
            auto& o = proc.orbitUi;
            if (! o.moments.empty() && o.moments.back() == all) return;
            o.moments.push_back (all);
            o.times.push_back (juce::Time::getMillisecondCounterHiRes());
            if (o.moments.size() > 120) { o.moments.erase (o.moments.begin()); o.times.erase (o.times.begin()); }
            o.at = -1;
            time.repaint();
        }

        // pour la barre de commande
        void roll() { rollDice(); }
        void moveTo (float x, float y) { pad.goTo (x, y); }
        void toggleOrbit() { orbitOn.setToggleState (! orbitOn.getToggleState(), juce::sendNotification); }
        void stepBack()
        {
            const int n = (int) proc.orbitUi.moments.size();
            const int cur = proc.orbitUi.at < 0 ? n - 1 : proc.orbitUi.at;
            if (cur > 0) travel (cur - 1);
        }

        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (Palette::panel);
            g.fillRoundedRectangle (r, 14.0f);
            g.setColour (Palette::line.withAlpha (0.7f));
            g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.0f);
            titleText (g, fr ("Morph"), morphTitle);
            titleText (g, fr ("Remonter le temps"), timeTitle);
            g.setColour (Palette::text.withAlpha (0.08f));
            g.fillRect (juce::Rectangle<int> (timeTitle.getX(), timeTitle.getY() - 10, timeTitle.getWidth(), 1));
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced (16, 12);
            morphHead.open = fold::isOpen (morphHead.key, true);
            timeHead.open = fold::isOpen (timeHead.key, true);
            morphTitle = r.removeFromTop (36);
            morphHead.setBounds (morphTitle);
            const bool mo = morphHead.open, to = timeHead.open;
            for (juce::Component* c : { (juce::Component*) &pad, (juce::Component*) &memo, (juce::Component*) &dice, (juce::Component*) &orbitOn, (juce::Component*) &bars }) c->setVisible (mo);
            for (juce::Component* c : { (juce::Component*) &time, (juce::Component*) &now }) c->setVisible (to);
            if (mo)
            {
                const int timeH = to ? 36 + 20 + 58 + 40 : 36 + 20;
                const int side = juce::jmax (120, juce::jmin (r.getWidth(), r.getHeight() - 6 - 44 - 6 - 40 - 12 - timeH));
                r.removeFromTop (6);
                pad.setBounds (r.removeFromTop (side).withSizeKeepingCentre (side, side));
                r.removeFromTop (8);
                auto row = r.removeFromTop (38);
                dice.setBounds (row.removeFromLeft (row.getWidth() / 2 - 3));
                row.removeFromLeft (6);
                memo.setBounds (row);
                r.removeFromTop (6);
                auto row2 = r.removeFromTop (38);
                orbitOn.setBounds (row2.removeFromLeft (row2.getWidth() / 2 - 3));
                row2.removeFromLeft (6);
                bars.setBounds (row2.reduced (0, 2));
                r.removeFromTop (12);
            }
            r.removeFromTop (8);
            timeTitle = r.removeFromTop (36);
            timeHead.setBounds (timeTitle);
            if (to)
            {
                r.removeFromTop (4);
                time.setBounds (r.removeFromTop (58));
                r.removeFromTop (6);
                now.setBounds (r.removeFromTop (34).withSizeKeepingCentre (juce::jmin (r.getWidth(), 200), 34));
            }
        }

        // hauteur voulue pour une largeur donnée (le pad est carré)
        int preferredHeight (int w) const
        {
            const bool mo = fold::isOpen ("lab.morph", true), to = fold::isOpen ("lab.time", true);
            int h = 24 + 36 + 8 + 36;
            if (mo) h += 6 + (w - 32) + 8 + 38 + 6 + 38 + 12;
            if (to) h += 4 + 58 + 6 + 34;
            return h + 8;
        }

    private:
        VariantProcessor& proc;
        Params params;
        MorphPad pad;
        TimeLine time;
        juce::TextButton dice { fr ("Lancer les dés") }, memo { fr ("Mémoriser ici") }, now { fr ("Revenir à maintenant") };
        juce::ToggleButton orbitOn { fr ("Orbite") };
        juce::ComboBox bars;
        fold::Toggle morphHead, timeHead;
        juce::Rectangle<int> morphTitle, timeTitle;
        juce::Random rng;

        void fillMissing()
        {
            const auto cur = params.now();
            for (auto& c : proc.orbitUi.corners) if (c.size() != cur.size()) c = cur;
        }
        void rollDice()
        {
            const auto cur = params.now();
            auto& o = proc.orbitUi;
            o.corners[0] = cur;
            const bool synth = proc.apvts.getRawParameterValue ("synOn")->load() > 0.5f;
            for (int k = 1; k < 4; ++k)
            {
                auto v = cur;
                for (size_t i = 0; i < v.size(); ++i)
                {
                    const auto& id = params.list[i]->paramID;
                    if (id.startsWith ("syn") && ! synth) continue;
                    if (id.startsWith ("fx") && id.endsWith ("Mix")) { v[i] = juce::jlimit (0.15f, 1.0f, v[i] + (rng.nextFloat() - 0.5f) * 0.6f); continue; }
                    const float amt = id.startsWith ("syn") ? 0.25f : 0.45f;
                    v[i] = juce::jlimit (0.0f, 1.0f, v[i] + (rng.nextFloat() - 0.5f) * 2.0f * amt);
                }
                o.corners[(size_t) k] = v;
            }
            o.x = 0.0f; o.y = 0.0f;
            pad.repaint();
            if (onToast) onToast (fr ("Dés lancés : glisse le point vers les coins 2, 3 et 4"));
        }
        void memorize()
        {
            auto& o = proc.orbitUi;
            fillMissing();
            const int k = (o.x < 0.5f ? 0 : 1) + (o.y < 0.5f ? 0 : 2);
            o.corners[(size_t) k] = params.now();
            o.x = (float) (k % 2); o.y = (float) (k / 2);
            pad.repaint();
            if (onToast) onToast (fr ("Son mémorisé dans le coin {n}").replace ("{n}", juce::String (k + 1)));
        }
        void travel (int i)
        {
            auto& o = proc.orbitUi;
            if (i < 0 || i >= (int) o.moments.size()) return;
            o.at = i;
            const auto& v = o.moments[(size_t) i];
            const auto& ps = proc.getParameters();
            for (int k = 0; k < ps.size() && k < (int) v.size(); ++k)
                if (ps[k]->getValue() != v[(size_t) k]) ps[k]->setValueNotifyingHost (v[(size_t) k]);
            if (onTravelled) onTravelled();
            time.repaint();
            if (onToast) onToast (fr ("Réglages du moment {n} remis (Ctrl + Z pour annuler)").replace ("{n}", juce::String (i + 1)));
        }
        void timerCallback() override
        {
            auto& o = proc.orbitUi;
            if (o.orbitOn && pad.ready() && isShowing())
            {
                const double bpm = juce::jlimit (40.0, 300.0, proc.getHostBpm());
                const double secs = (double) o.orbitBars * 4.0 * 60.0 / bpm;
                o.orbitPhase = std::fmod (o.orbitPhase + (1.0 / 30.0) / secs, 1.0);
                const double a = o.orbitPhase * juce::MathConstants<double>::twoPi;
                pad.goTo ((float) (0.5 + 0.42 * std::cos (a)), (float) (0.5 + 0.42 * std::sin (a)));
            }
            if (++tick % 30 == 0) time.repaint();   // « il y a 12 s » avance
        }
        int tick = 0;
    };

    //==================================================================================================
    // Barre de commande (Ctrl + K)
    struct Command { juce::String label, group; std::function<void()> run; juce::String keys; };

    class CommandBar : public juce::Component
    {
    public:
        CommandBar()
        {
            addAndMakeVisible (field);
            field.setTextToShowWhenEmpty (fr ("Tape une page, un effet, un thème, une action…"), Palette::dim);
            field.setFont (uiFont (18.0f));
            field.setIndents (16, 12);
            field.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
            field.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            field.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
            field.setColour (juce::TextEditor::textColourId, Palette::text);
            field.setColour (juce::CaretComponent::caretColourId, Palette::blue);
            field.onTextChange = [this] { filter(); };
            field.onReturnKey = [this] { runSelected(); };
            field.onEscapeKey = [this] { close(); };
            field.owner = this;
        }

        void open (std::vector<Command> cmds)
        {
            all = std::move (cmds);
            field.setColour (juce::TextEditor::textColourId, Palette::text);
            field.clear();
            filter();
            setVisible (true);
            toFront (true);
            field.grabKeyboardFocus();
        }
        void close() { setVisible (false); if (onClosed) onClosed(); }
        void setQuery (const juce::String& q) { field.setText (q, true); }
        std::function<void()> onClosed;

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colours::black.withAlpha (0.5f));
            auto c = card.toFloat();
            g.setColour (Palette::panel2);
            g.fillRoundedRectangle (c, 14.0f);
            g.setColour (Palette::line);
            g.drawRoundedRectangle (c.reduced (0.5f), 14.0f, 1.0f);
            // loupe
            const auto lc = juce::Point<float> ((float) card.getX() + 30.0f, (float) fieldArea.getCentreY());
            g.setColour (Palette::blue);
            g.drawEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (lc.translated (-2.0f, -2.0f)), 2.0f);
            g.drawLine (lc.x + 3.0f, lc.y + 3.0f, lc.x + 8.0f, lc.y + 8.0f, 2.2f);
            g.setColour (Palette::text.withAlpha (0.08f));
            g.fillRect (card.getX() + 16, fieldArea.getBottom(), card.getWidth() - 32, 1);
            // résultats
            auto lr = listArea;
            for (int i = top; i < (int) shown.size() && lr.getHeight() >= rowH; ++i)
            {
                auto row = lr.removeFromTop (rowH);
                const auto& cmd = all[(size_t) shown[(size_t) i]];
                if (i == sel)
                {
                    g.setColour (Palette::text.withAlpha (0.10f));
                    g.fillRoundedRectangle (row.toFloat().reduced (10.0f, 2.0f), 8.0f);
                    g.setColour (Palette::blue);
                    g.fillRoundedRectangle (row.toFloat().reduced (10.0f, 2.0f).removeFromLeft (3.0f).reduced (0.0f, 8.0f), 1.5f);
                }
                const auto ink = Palette::text;
                g.setColour (ink);
                g.setFont (uiFont (16.0f, i == sel ? juce::Font::bold : juce::Font::plain));
                g.drawFittedText (cmd.label, row.reduced (28, 0).withTrimmedRight (150), juce::Justification::centredLeft, 1, 0.8f);
                g.setColour (Palette::dim);
                g.setFont (uiFont (13.0f));
                auto right = row.reduced (28, 0);
                if (cmd.keys.isNotEmpty())
                {
                    // le raccourci clavier, comme dans la palette de VS Code : on l'apprend en passant
                    const auto kf = uiFont (12.5f, juce::Font::bold);
                    const int kw = juce::GlyphArrangement::getStringWidthInt (kf, cmd.keys) + 16;
                    auto kc = right.removeFromRight (kw).withSizeKeepingCentre (kw, 24).toFloat();
                    g.setColour (Palette::text.withAlpha (0.08f)); g.fillRoundedRectangle (kc, 6.0f);
                    g.setColour (Palette::line); g.drawRoundedRectangle (kc, 6.0f, 1.0f);
                    g.setColour (Palette::text.withAlpha (0.8f)); g.setFont (kf);
                    g.drawText (cmd.keys, kc, juce::Justification::centred);
                    right.removeFromRight (10);
                    g.setColour (Palette::dim); g.setFont (uiFont (13.0f));
                }
                g.drawText (cmd.group, right, juce::Justification::centredRight, true);
            }
            if (shown.empty())
            {
                g.setColour (Palette::dim);
                g.setFont (uiFont (15.0f));
                g.drawText (fr ("Rien trouvé"), listArea.withHeight (rowH * 2), juce::Justification::centred, true);
            }
            g.setColour (Palette::dim);
            g.setFont (uiFont (13.0f));
            g.drawText (juce::String::fromUTF8 ("\xe2\x86\x91 \xe2\x86\x93  ") + fr ("choisir") + juce::String::fromUTF8 ("   \xc2\xb7   ") + fr ("Entrée") + "  " + fr ("valider")
                        + juce::String::fromUTF8 ("   \xc2\xb7   ") + fr ("Échap") + "  " + fr ("fermer"),
                        card.withTrimmedTop (card.getHeight() - 34).reduced (24, 0), juce::Justification::centredLeft, true);
        }

        void resized() override
        {
            const int w = juce::jmin (640, getWidth() - 80);
            card = juce::Rectangle<int> ((getWidth() - w) / 2, 70, w, juce::jmin (getHeight() - 110, 64 + 9 * rowH + 44));
            fieldArea = card.withHeight (64);
            field.setBounds (fieldArea.withTrimmedLeft (44).reduced (6, 10));
            listArea = card.withTrimmedTop (72).withTrimmedBottom (40);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (! card.contains (e.getPosition())) { close(); return; }
            if (listArea.contains (e.getPosition()))
            {
                const int i = top + (e.y - listArea.getY()) / rowH;
                if (i >= 0 && i < (int) shown.size()) { sel = i; runSelected(); }
            }
        }
        void mouseMove (const juce::MouseEvent& e) override
        {
            if (! listArea.contains (e.getPosition())) return;
            const int i = top + (e.y - listArea.getY()) / rowH;
            if (i >= 0 && i < (int) shown.size() && i != sel) { sel = i; repaint(); }
        }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { move (w.deltaY > 0 ? -1 : 1); }

    private:
        struct Field : juce::TextEditor
        {
            CommandBar* owner = nullptr;
            bool keyPressed (const juce::KeyPress& k) override
            {
                if (k.getKeyCode() == juce::KeyPress::downKey) { owner->move (1); return true; }
                if (k.getKeyCode() == juce::KeyPress::upKey) { owner->move (-1); return true; }
                return juce::TextEditor::keyPressed (k);
            }
        } field;
        std::vector<Command> all;
        std::vector<int> shown;
        int sel = 0, top = 0;
        static constexpr int rowH = 40;
        juce::Rectangle<int> card, fieldArea, listArea;

        int visibleRows() const { return juce::jmax (1, listArea.getHeight() / rowH); }
        void move (int d)
        {
            if (shown.empty()) return;
            sel = juce::jlimit (0, (int) shown.size() - 1, sel + d);
            if (sel < top) top = sel;
            if (sel >= top + visibleRows()) top = sel - visibleRows() + 1;
            repaint();
        }
        void filter()
        {
            const auto words = juce::StringArray::fromTokens (plain (field.getText()), " ", "");
            shown.clear();
            for (int i = 0; i < (int) all.size(); ++i)
            {
                const auto hay = plain (all[(size_t) i].label + " " + all[(size_t) i].group);
                bool ok = true;
                for (auto& w : words) if (w.isNotEmpty() && ! hay.contains (w)) { ok = false; break; }
                if (ok) shown.push_back (i);
            }
            // ce qui commence par le texte tapé passe devant
            const auto q = plain (field.getText().trim());
            if (q.isNotEmpty())
                std::stable_sort (shown.begin(), shown.end(), [this, &q] (int a, int b)
                {
                    return plain (all[(size_t) a].label).startsWith (q) && ! plain (all[(size_t) b].label).startsWith (q);
                });
            sel = 0; top = 0;
            repaint();
        }
        void runSelected()
        {
            if (sel < 0 || sel >= (int) shown.size()) return;
            auto fn = all[(size_t) shown[(size_t) sel]].run;
            close();
            if (fn) juce::MessageManager::callAsync (fn);
        }
    };

    //==================================================================================================
    // La pilule de recherche en haut (ouvre la barre de commande)
    class SearchPill : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        std::function<void()> onClick;
        SearchPill() { setTooltip (fr ("Chercher n'importe quoi dans Variant (Ctrl + K)")); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            const bool over = isMouseOver();
            g.setColour (Palette::panel);
            g.fillRoundedRectangle (r, 10.0f);
            g.setColour (over ? Palette::dim : Palette::line);
            g.drawRoundedRectangle (r, 10.0f, 1.0f);
            const auto lc = juce::Point<float> (r.getX() + 22.0f, r.getCentreY());
            g.setColour (Palette::text.withAlpha (0.75f));
            g.drawEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (lc.translated (-1.5f, -1.5f)), 1.8f);
            g.drawLine (lc.x + 3.0f, lc.y + 3.0f, lc.x + 7.0f, lc.y + 7.0f, 2.0f);
            auto kc = r.removeFromRight (62.0f).reduced (10.0f, 8.0f);
            g.setColour (Palette::text.withAlpha (0.10f));
            g.fillRoundedRectangle (kc, 7.0f);
            g.setColour (Palette::dim);
            g.setFont (uiFont (12.5f, juce::Font::bold));
            g.drawText ("Ctrl K", kc, juce::Justification::centred);
            g.setColour (Palette::text.withAlpha (over ? 0.85f : 0.6f));
            g.setFont (uiFont (14.5f));
            g.drawFittedText (fr ("Chercher une page, un effet, un thème…"), r.withTrimmedLeft (40.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    };

    //==================================================================================================
    // Macros : les 8 réglages qui changent le plus le son, toujours visibles en haut (vue « Performance »)
    class Macros : public juce::Component
    {
    public:
        explicit Macros (VariantProcessor& p)
        {
            struct M { const char* id; const char* name; const char* tip; };
            static const M ms[] = {
                { "gain", "Volume", "Volume général de Variant" },
                { "attack", "Attaque", "Temps pour que le son arrive à fond" },
                { "decay", "Déclin", "Temps pour redescendre au niveau de maintien" },
                { "release", "Relâche", "Temps que le son met à s'éteindre quand tu lâches la touche" },
                { "glideTime", "Glide", "Durée du slide entre deux notes (si le glide est allumé)" },
                { "varAmount", "Variations", "À quel point chaque note change un peu (rendu vivant)" },
                { "spcWidth", "Largeur", "Largeur stéréo à la sortie" },
                { "synMix", "Synthé", "Volume du synthé de Variant dans le son" } };
            for (auto& m : ms)
            {
                auto* k = knobs.add (new LabeledKnob (p.apvts, m.id, juce::String::fromUTF8 (m.name), Palette::blue, juce::String::fromUTF8 (m.tip)));
                k->makeRotary();
                addAndMakeVisible (k);
            }
            head.key = "macros"; head.title = fr ("Macros");
            const juce::Component::SafePointer<Macros> safe (this);
            head.onToggle = [safe] { juce::MessageManager::callAsync ([safe] { if (auto* m = safe.getComponent()) if (m->onLayout) m->onLayout(); }); };
            addAndMakeVisible (head);
        }
        std::function<void()> onLayout;
        static bool isOpen() { return fold::isOpen ("macros", true); }
        static int heightFor (bool open) { return open ? 112 : 44; }

        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (Palette::panel);
            g.fillRoundedRectangle (r, 14.0f);
            g.setColour (Palette::line.withAlpha (0.7f));
            g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.0f);
            titleText (g, fr ("Macros"), titleArea, 19.0f);
            if (head.open)
            {
                g.setColour (Palette::dim);
                g.setFont (uiFont (12.5f));
                g.drawFittedText (fr ("Ctrl + glisser : réglage fin"), titleArea.translated (0, 30).withHeight (34), juce::Justification::topLeft, 2, 0.8f);
            }
        }
        void resized() override
        {
            head.open = isOpen();
            auto r = getLocalBounds().reduced (16, 6);
            titleArea = r.removeFromLeft (120).withHeight (32).withY (r.getY() + (head.open ? 4 : 0));
            head.setBounds (head.open ? titleArea.withWidth (110) : getLocalBounds());
            for (auto* k : knobs) k->setVisible (head.open);
            if (! head.open) return;
            const int w = r.getWidth() / juce::jmax (1, knobs.size());
            for (auto* k : knobs) k->setBounds (r.removeFromLeft (w));
        }
    private:
        juce::OwnedArray<LabeledKnob> knobs;
        fold::Toggle head;
        juce::Rectangle<int> titleArea;
    };
}
