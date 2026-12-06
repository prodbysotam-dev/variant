#pragma once
#include "Pages.h"

//==============================================================================
// Refonte (versions A / B / C) : la fenêtre est organisée comme un logiciel de travail —
//   barre d'espaces à gauche (Son · Notes · Effets · Sampler), panneau latéral qui change selon l'espace
//   (la liste des sons, le générateur, la chaîne d'effets), et la grande zone de travail à droite.
// Ce fichier contient les éléments propres à ce panneau latéral.
//==============================================================================

namespace workspace
{
    // Panneau latéral qui défile : une pile d'éléments (réglages déjà existants du plugin, déplacés ici),
    // avec des titres de section. Chaque élément a une hauteur (fixe ou calculée).
    class SidePane : public juce::Component
    {
    public:
        struct Item
        {
            juce::Component* comp = nullptr;          // nullptr = juste un titre de section
            std::function<int()> height;
            juce::String title;                        // titre de section affiché au-dessus (facultatif)
            int gapBefore = 8;
            int width = 0;                             // 0 = toute la largeur ; sinon moitié gauche/droite (voir halfRow)
            bool halfRight = false;                    // deuxième moitié d'une rangée partagée
        };

        SidePane()
        {
            view.setViewedComponent (&holder, false);
            view.setScrollBarsShown (true, false);
            view.setScrollBarThickness (6);
            view.getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, Palette::line.brighter (0.3f));
            addAndMakeVisible (view);
            holder.owner = this;
        }

        void setItems (std::vector<Item> list)
        {
            // les éléments précédents quittent le panneau (ils restent possédés par leur page d'origine)
            for (auto& it : items) if (it.comp != nullptr && it.comp->getParentComponent() == &holder) holder.removeChildComponent (it.comp);
            items = std::move (list);
            for (auto& it : items) if (it.comp != nullptr) holder.addAndMakeVisible (it.comp);
            relayout();
        }

        void relayout()
        {
            const int w = juce::jmax (100, view.getWidth() - (contentH > view.getHeight() ? 10 : 0));
            const int pad = 14;
            titles.clear();
            int y = 12;
            for (size_t i = 0; i < items.size(); ++i)
            {
                auto& it = items[i];
                const int h = it.height ? it.height() : 0;
                if (! it.halfRight)
                {
                    y += it.gapBefore;
                    if (it.title.isNotEmpty())
                    {
                        titles.push_back ({ juce::Rectangle<int> (pad, y, w - 2 * pad, 20), it.title });
                        y += 26;
                    }
                }
                if (it.comp != nullptr)
                {
                    const int inner = w - 2 * pad;
                    if (it.width == 0 && ! it.halfRight) it.comp->setBounds (pad, y, inner, h);
                    else
                    {
                        const int half = (inner - 6) / 2;
                        it.comp->setBounds (it.halfRight ? pad + half + 6 : pad, y, half, h);
                    }
                }
                const bool nextIsRight = i + 1 < items.size() && items[i + 1].halfRight;
                if (! nextIsRight) y += h;
            }
            contentH = y + 18;
            holder.setSize (w, juce::jmax (contentH, view.getHeight()));
            holder.repaint();
        }

        void resized() override { view.setBounds (getLocalBounds()); relayout(); relayout(); }

        void paint (juce::Graphics& g) override { if (! design::orbit()) g.fillAll (Palette::panel); }   // D : posé sur une carte de verre

    private:
        struct Holder : public juce::Component
        {
            SidePane* owner = nullptr;
            void paint (juce::Graphics& g) override
            {
                for (auto& [r, t] : owner->titles)
                {
                    g.setColour (Palette::text.withAlpha (0.55f));
                    g.setFont (uiFont (12.5f, juce::Font::bold));
                    g.drawText (t, r, juce::Justification::bottomLeft, true);
                }
            }
        };
        wheel::LatchViewport view;
        Holder holder;
        std::vector<Item> items;
        std::vector<std::pair<juce::Rectangle<int>, juce::String>> titles;
        int contentH = 0;
    };

    //==========================================================================
    // Le synthé, présenté comme une source de son (comme une couche) : clic = l'ouvrir, interrupteur = l'allumer
    class SynthRow : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
    {
    public:
        explicit SynthRow (VariantProcessor& p) : proc (p)
        {
            setTooltip (fr ("Synthé à tables d'ondes : il joue les mêmes notes que tes couches et passe dans tes effets. Clic : ouvrir ses réglages."));
            startTimerHz (4);
        }
        std::function<void()> onOpen;
        std::function<bool()> isOpen;

        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (0.5f);
            const bool on = proc.wtSynth.enabled.load();
            const bool sel = isOpen && isOpen();
            g.setColour (Palette::text.withAlpha (sel ? 0.10f : (isMouseOver() ? 0.06f : 0.035f)));
            dz::fillRR (g, r, 4.0f);
            if (sel) { g.setColour (Palette::blue); g.fillRect (r.getX(), r.getY() + 6.0f, 3.0f, r.getHeight() - 12.0f); }
            auto row = r.reduced (12.0f, 0.0f);
            sw = row.removeFromRight (34.0f).withSizeKeepingCentre (34.0f, 18.0f);
            // interrupteur : rectangle, plein quand le synthé joue
            g.setColour (on ? Palette::blue : Palette::text.withAlpha (0.18f));
            dz::fillRR (g, sw, 3.0f);
            g.setColour (on ? LookAndFeelHelpers_ink (Palette::blue) : Palette::text.withAlpha (0.6f));
            const auto knob = on ? sw.removeFromRight (16.0f).reduced (3.0f) : sw.removeFromLeft (16.0f).reduced (3.0f);
            dz::fillRR (g, knob, 2.0f);
            sw = getLocalBounds().toFloat().reduced (12.0f, 0.0f).removeFromRight (34.0f).withSizeKeepingCentre (34.0f, 18.0f);
            // petite onde
            auto ic = row.removeFromLeft (22.0f).withSizeKeepingCentre (20.0f, 14.0f);
            juce::Path wv;
            for (int i = 0; i <= 20; ++i)
            {
                const float x = ic.getX() + ic.getWidth() * (float) i / 20.0f;
                const float y = ic.getCentreY() - std::sin ((float) i / 20.0f * juce::MathConstants<float>::twoPi) * ic.getHeight() * 0.45f;
                if (i == 0) wv.startNewSubPath (x, y); else wv.lineTo (x, y);
            }
            g.setColour (Palette::text.withAlpha (on ? 0.9f : 0.45f));
            g.strokePath (wv, juce::PathStrokeType (1.6f));
            row.removeFromLeft (8.0f);
            g.setColour (Palette::text.withAlpha (on ? 1.0f : 0.7f));
            g.setFont (uiFont (14.5f, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText (fr ("Synthé"), row, juce::Justification::centredLeft, true);
        }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (! e.mouseWasClicked()) return;
            if (sw.expanded (6.0f).contains (e.position)) { proc.wtSynth.enabled.store (! proc.wtSynth.enabled.load()); repaint(); return; }
            if (onOpen) onOpen();
        }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }

    private:
        static juce::Colour LookAndFeelHelpers_ink (juce::Colour fill) { return fill.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff111111) : juce::Colours::white; }
        void timerCallback() override { const bool on = proc.wtSynth.enabled.load(); if (on != lastOn) { lastOn = on; repaint(); } }
        VariantProcessor& proc;
        juce::Rectangle<float> sw;
        bool lastOn = false;
    };

    //==========================================================================
    // Petit « + » sous les couches : il y a d'autres couches si on en veut (clic = une couche vide de plus)
    class AddLayerRow : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        AddLayerRow()
        {
            setTooltip (fr ("Ajouter une couche"));
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }
        std::function<void()> onClick;
        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().removeFromLeft ((float) getHeight()).reduced (1.0f);
            g.setColour (Palette::text.withAlpha (over ? 0.10f : 0.04f));
            dz::fillRR (g, b, 4.0f);
            g.setColour (Palette::text.withAlpha (over ? 0.9f : 0.55f));
            const auto c = b.getCentre();
            g.drawLine (c.x - 5.0f, c.y, c.x + 5.0f, c.y, 1.6f);
            g.drawLine (c.x, c.y - 5.0f, c.x, c.y + 5.0f, 1.6f);
        }
        bool hitTest (int x, int) override { return x < getHeight(); }
        void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override { over = false; repaint(); }
        void mouseUp (const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onClick) onClick(); }
    private:
        bool over = false;
    };

    //==========================================================================
    // Plugins VST dans Variant, en tête du panneau de la page Son (avant : seulement en bas de la page, il fallait défiler) :
    // un plugin chargé = une ligne (clic = sa fenêtre), puis le bouton pour en ouvrir un.
    class PluginsPane : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
    {
    public:
        explicit PluginsPane (VariantProcessor& p) : proc (p)
        {
            addAndMakeVisible (addBtn);
            addBtn.getProperties().set ("primary", true);
            addBtn.setTooltip (fr ("Ouvre un VST3 (Serum, Vital, Zenology, Diva…) dans Variant : il joue tes notes, tes accords et ton arpège, et son son passe dans tes effets. Tu peux aussi glisser un .vst3 sur la page Son."));
            addBtn.onClick = [this] { if (onAdd) onAdd (&addBtn); };
            setTooltip (fr ("Clic sur un plugin : ouvrir sa fenêtre. Croix ou clic droit : le retirer de Variant."));
            startTimerHz (4);
            refresh();
        }
        std::function<void (juce::Component*)> onAdd;
        std::function<void (int)> onOpen;
        std::function<void()> onHeightChanged;

        int preferredHeight() const { return (int) loaded.size() * rowH + 40; }

        void paint (juce::Graphics& g) override
        {
            for (size_t i = 0; i < loaded.size(); ++i)
            {
                auto r = rowRect ((int) i).toFloat().reduced (0.0f, 2.0f);
                const auto& h = proc.hostedSlots[(size_t) loaded[i]];
                g.setColour (Palette::text.withAlpha (hover == (int) i ? 0.08f : 0.035f));
                dz::fillRR (g, r, 4.0f);
                auto row = r.reduced (12.0f, 0.0f);
                // petite prise (le plugin) puis son nom ; à droite : « ouvrir »
                auto ic = row.removeFromLeft (16.0f).withSizeKeepingCentre (14.0f, 12.0f);
                g.setColour (Palette::lavender.withAlpha (h.enabled.load() ? 0.95f : 0.35f));
                dz::fillRR (g, ic, 2.0f);
                g.setColour (Palette::panel);
                g.fillRect (ic.getX() + 3.0f, ic.getCentreY() - 1.0f, ic.getWidth() - 6.0f, 2.0f);
                row.removeFromLeft (10.0f);
                // croix = retirer le plugin de Variant
                auto x = row.removeFromRight (16.0f);
                g.setColour (Palette::text.withAlpha (hover == (int) i ? 0.8f : 0.35f));
                g.drawLine (x.getCentreX() - 4.0f, x.getCentreY() - 4.0f, x.getCentreX() + 4.0f, x.getCentreY() + 4.0f, 1.4f);
                g.drawLine (x.getCentreX() + 4.0f, x.getCentreY() - 4.0f, x.getCentreX() - 4.0f, x.getCentreY() + 4.0f, 1.4f);
                row.removeFromRight (10.0f);
                g.setColour (Palette::dim);
                g.setFont (uiFont (12.5f));
                g.drawText (fr ("Ouvrir"), row.removeFromRight (60.0f), juce::Justification::centredRight, false);
                g.setColour (Palette::text.withAlpha (h.enabled.load() ? 1.0f : 0.55f));
                g.setFont (uiFont (14.0f, juce::Font::bold));
                g.drawText (h.name, row, juce::Justification::centredLeft, true);
            }
        }
        void resized() override { addBtn.setBounds (getLocalBounds().removeFromBottom (34)); }
        void mouseMove (const juce::MouseEvent& e) override { const int h = hit (e.position); if (h != hover) { hover = h; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { if (hover >= 0) { hover = -1; repaint(); } }
        void mouseUp (const juce::MouseEvent& e) override
        {
            const int h = hit (e.position);
            if (! e.mouseWasClicked() || h < 0) return;
            const int k = loaded[(size_t) h];
            if (e.mods.isPopupMenu())
            {
                juce::PopupMenu m;
                m.addItem (1, fr ("Ouvrir"));
                m.addItem (2, fr ("Retirer"));
                juce::Component::SafePointer<PluginsPane> self (this);
                m.showMenuAsync (juce::PopupMenu::Options(), [self, k] (int r)
                {
                    if (self == nullptr) return;
                    if (r == 1 && self->onOpen) self->onOpen (k);
                    else if (r == 2) self->removeSlot (k);
                });
                return;
            }
            const auto x = rowRect (h).toFloat().reduced (12.0f, 0.0f).removeFromRight (16.0f);
            if (x.expanded (6.0f, 10.0f).contains (e.position)) { removeSlot (k); return; }
            if (onOpen) onOpen (k);
        }
        void removeSlot (int k)
        {
            proc.hostedSlots[(size_t) k].unload();
            hover = -1;
            refresh();
            if (onRemoved) onRemoved();
        }
        std::function<void()> onRemoved;

    private:
        static constexpr int rowH = 38;
        VariantProcessor& proc;
        juce::TextButton addBtn { "+  " + fr ("Ouvrir un plugin VST3") };
        std::vector<int> loaded;
        juce::int64 sig = -1;
        int hover = -1;

        juce::Rectangle<int> rowRect (int i) const { return { 0, i * rowH, getWidth(), rowH }; }
        int hit (juce::Point<float> p) const { for (int i = 0; i < (int) loaded.size(); ++i) if (rowRect (i).toFloat().contains (p)) return i; return -1; }
        void refresh()
        {
            std::vector<int> now;
            juce::int64 s = 17;
            for (int k = 0; k < VariantProcessor::numHosted; ++k)
            {
                const auto& h = proc.hostedSlots[(size_t) k];
                if (h.isLoaded()) now.push_back (k);
                s = s * 31 + h.version.load() * 7 + (h.enabled.load() ? 1 : 0) + (h.isLoaded() ? 3 : 0);
            }
            const bool heightChange = now.size() != loaded.size();
            loaded = now;
            addBtn.setButtonText ("+  " + (loaded.empty() ? fr ("Ouvrir un plugin VST3") : fr ("Ajouter un plugin VST3")));
            if (s != sig) { sig = s; repaint(); }
            if (heightChange && onHeightChanged) onHeightChanged();
        }
        void timerCallback() override { refresh(); }
    };

    //==========================================================================
    // La chaîne d'effets, en liste compacte : l'ordre du son se lit de haut en bas.
    // Clic sur un effet = l'ouvrir à droite · interrupteur = l'allumer / le contourner · ✕ = le retirer · clic droit = monter / descendre
    class FxLane : public juce::Component, private juce::Timer
    {
    public:
        explicit FxLane (VariantProcessor& p) : proc (p) { startTimerHz (8); refresh(); }
        std::function<void (int)> onOpen;      // slot
        std::function<void()> onChanged;

        int preferredHeight() const { return juce::jmax (1, (int) slots.size()) * rowH; }

        void paint (juce::Graphics& g) override
        {
            if (slots.empty())
            {
                g.setColour (Palette::dim);
                g.setFont (uiFont (13.5f));
                g.drawFittedText (fr ("Aucun effet pour l'instant"), getLocalBounds().reduced (4, 0), juce::Justification::centredLeft, 2);
                return;
            }
            for (int i = 0; i < (int) slots.size(); ++i)
            {
                const int s = slots[(size_t) i];
                auto r = rowRect (i).toFloat();
                const bool on = proc.getParam (VariantProcessor::slotId (s, "On")) > 0.5f;
                const bool over = hoverRow == i;
                g.setColour (Palette::text.withAlpha (over ? 0.07f : 0.035f));
                dz::fillRR (g, r.reduced (0.0f, 2.0f), 4.0f);
                auto row = r.reduced (10.0f, 0.0f);
                g.setColour (Palette::text.withAlpha (0.45f));
                g.setFont (uiFont (12.5f));
                g.drawText (juce::String (i + 1), row.removeFromLeft (16.0f), juce::Justification::centredLeft);
                auto x = row.removeFromRight (16.0f);
                g.setColour (Palette::text.withAlpha (over ? 0.8f : 0.35f));
                g.drawLine (x.getCentreX() - 4.0f, x.getCentreY() - 4.0f, x.getCentreX() + 4.0f, x.getCentreY() + 4.0f, 1.4f);
                g.drawLine (x.getCentreX() + 4.0f, x.getCentreY() - 4.0f, x.getCentreX() - 4.0f, x.getCentreY() + 4.0f, 1.4f);
                row.removeFromRight (8.0f);
                auto sw = row.removeFromRight (30.0f).withSizeKeepingCentre (30.0f, 16.0f);
                g.setColour (on ? Palette::blue : Palette::text.withAlpha (0.18f));
                dz::fillRR (g, sw, 3.0f);
                g.setColour (on ? (Palette::blue.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff111111) : juce::Colours::white) : Palette::text.withAlpha (0.6f));
                dz::fillRR (g, (on ? sw.removeFromRight (15.0f) : sw.removeFromLeft (15.0f)).reduced (3.0f), 2.0f);
                row.removeFromRight (8.0f);
                g.setColour (Palette::text.withAlpha (on ? 1.0f : 0.5f));
                g.setFont (uiFont (14.5f));
                g.drawText (nameOf (s), row, juce::Justification::centredLeft, true);
            }
        }

        void mouseMove (const juce::MouseEvent& e) override { const int h = rowAt (e.position.y); if (h != hoverRow) { hoverRow = h; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { hoverRow = -1; repaint(); }
        void mouseUp (const juce::MouseEvent& e) override
        {
            const int i = rowAt (e.position.y);
            if (i < 0 || ! e.mouseWasClicked()) return;
            const int s = slots[(size_t) i];
            auto r = rowRect (i).toFloat().reduced (10.0f, 0.0f);
            const auto x = r.removeFromRight (16.0f);
            r.removeFromRight (8.0f);
            const auto sw = r.removeFromRight (30.0f);
            if (e.mods.isPopupMenu()) { showMenu (i); return; }
            if (x.expanded (4.0f, 8.0f).contains (e.position)) { proc.removeEffect (s); changed(); return; }
            if (sw.expanded (4.0f, 8.0f).contains (e.position))
            {
                if (auto* prm = proc.apvts.getParameter (VariantProcessor::slotId (s, "On")))
                    prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f);
                repaint();
                return;
            }
            if (onOpen) onOpen (s);
        }

    private:
        static constexpr int rowH = 38;
        juce::Rectangle<int> rowRect (int i) const { return { 0, i * rowH, getWidth(), rowH }; }
        int rowAt (float y) const { const int i = (int) (y / (float) rowH); return juce::isPositiveAndBelow (i, (int) slots.size()) ? i : -1; }
        juce::String nameOf (int s) const
        {
            const auto custom = proc.fxNames[(size_t) s];
            return custom.isNotEmpty() ? custom : fr (fxs::def (proc.getSlotType (s)).name);
        }
        void showMenu (int i)
        {
            const int s = slots[(size_t) i];
            juce::PopupMenu m;
            m.addItem (1, fr ("Monter"), i > 0);
            m.addItem (2, fr ("Descendre"), i < (int) slots.size() - 1);
            m.addSeparator();
            m.addItem (3, fr ("Retirer"));
            juce::Component::SafePointer<FxLane> self (this);
            m.showMenuAsync (juce::PopupMenu::Options(), [self, s] (int r)
            {
                if (self == nullptr || r == 0) return;
                if (r == 1) self->proc.moveEffect (s, -1);
                else if (r == 2) self->proc.moveEffect (s, 1);
                else self->proc.removeEffect (s);
                self->changed();
            });
        }
        void changed() { refresh(); if (onChanged) onChanged(); }
        void refresh()
        {
            std::vector<int> now;
            for (int s = 0; s < fxs::numSlots; ++s) if (proc.getSlotType (s) > 0) now.push_back (s);
            std::vector<int> types;
            for (int s : now) types.push_back (proc.getSlotType (s));
            if (now != slots || types != lastTypes)
            {
                const bool sizeChanged = now.size() != slots.size();
                slots = now; lastTypes = types;
                if (sizeChanged && onChanged) onChanged();
            }
            repaint();
        }
        void timerCallback() override { if (isShowing()) refresh(); }

        VariantProcessor& proc;
        std::vector<int> slots, lastTypes;
        int hoverRow = -1;
    };
}
