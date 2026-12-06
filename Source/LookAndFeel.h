#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include "I18n.h"
#include <atomic>

// Couleurs du thème actif (modifiables : voir themes::apply)
namespace Palette
{
    inline juce::Colour bg       { 0xff0d0d0f };
    inline juce::Colour panel    { 0xff161619 };
    inline juce::Colour panel2   { 0xff1f1f23 };
    inline juce::Colour line     { 0xff2c2c32 };
    inline juce::Colour text     { 0xffededf0 };
    inline juce::Colour dim      { 0xff85858e };

    inline juce::Colour blue     { 0xffa8c8f0 };
    inline juce::Colour mint     { 0xffb5e3c8 };
    inline juce::Colour pink     { 0xfff2b8c6 };
    inline juce::Colour lavender { 0xffc9b8f0 };
    inline juce::Colour peach    { 0xfff5d0a9 };

    inline juce::Colour keyWhite { 0xffe4e4e8 };
    inline juce::Colour keyBlack { 0xff1a1a1d };
    inline bool light = false;
    inline bool y2k = false;     // thème Y2K : décor (grille, étoiles, titre chromé)
    inline int decor = 0;        // 2 Palestine, 3 LFI, 4 Brésil : emblème dans l'en-tête ; 5 jungle, 6 désert : décor de fond
}

// Niveau d'interface (choisi à la compilation : 1 un peu optimisée, 2 optimisée, 3 ultra optimisée).
// Version créateur : la variable VARIANT_UI permet de comparer les 3 sans recompiler.
#ifndef VARIANT_UI_LEVEL
 #define VARIANT_UI_LEVEL 3
#endif
namespace ui
{
    inline int readLevel()
    {
       #if ! VARIANT_PUBLIC
        const auto e = juce::SystemStats::getEnvironmentVariable ("VARIANT_UI", {});
        if (e.isNotEmpty()) return juce::jlimit (0, 3, e.getIntValue());
       #endif
        return VARIANT_UI_LEVEL;
    }
    inline const int level = readLevel();
    inline bool atLeast (int l) { return level >= l; }
    // V1 : retouches (même disposition) · V2 : nouvelle disposition (barre latérale) · V3 : refonte compacte
    inline bool v1() { return level == 1; }
    inline bool sidebar() { return level == 2; }
    inline bool flat() { return level >= 3; }
}

// Direction de design (refonte décembre 2026), choisie à la compilation (-DVARIANT_DESIGN=1|2|3) :
//   0 = interface actuelle · 1 = « Console » (sombre, angles nets, ambre) · 2 = « Papier » (clair, encre, barre latérale)
//   3 = « Studio » (sombre neutre, barre d'icônes à gauche) · 4 = « Orbite » (verre, arrondis, dégradés, dock en bas)
// Version créateur : la variable VARIANT_DESIGN permet de comparer sans recompiler.
#ifndef VARIANT_DESIGN
 #define VARIANT_DESIGN 0
#endif
namespace design
{
    inline int read()
    {
       #if ! VARIANT_PUBLIC
        const auto e = juce::SystemStats::getEnvironmentVariable ("VARIANT_DESIGN", {});
        if (e.isNotEmpty()) return juce::jlimit (0, 4, e.getIntValue());
       #endif
        return VARIANT_DESIGN;
    }
    inline const int id = read();
    inline bool on()      { return id > 0; }
    inline bool console() { return id == 1; }
    inline bool paper()   { return id == 2; }
    inline bool studio()  { return id == 3; }
    inline bool orbit()   { return id == 4; }   // D : tout rond, verre et dégradés, navigation en dock en bas
    // angles : nets partout (le grand arrondi « pilule » est retiré)
    inline float radius (float r)
    {
        if (id == 0) return r;
        if (id == 4) return r * 1.25f < 6.0f ? 6.0f : r * 1.25f;   // D : arrondi franc mais pas en pilules (l inverse des angles nets de A/B/C)
        const float cap = id == 1 ? 2.0f : (id == 2 ? 0.0f : 3.0f);
        return r < cap ? r : cap;
    }
}

// Remplacent g.fillRoundedRectangle / drawRoundedRectangle / p.addRoundedRectangle : l'arrondi suit la direction de design
namespace dz
{
    inline void fillRR (juce::Graphics& g, juce::Rectangle<float> r, float cs) { g.fillRoundedRectangle (r, design::radius (cs)); }
    inline void fillRR (juce::Graphics& g, float x, float y, float w, float h, float cs) { g.fillRoundedRectangle (x, y, w, h, design::radius (cs)); }
    inline void drawRR (juce::Graphics& g, juce::Rectangle<float> r, float cs, float t) { g.drawRoundedRectangle (r, design::radius (cs), t); }
    inline void drawRR (juce::Graphics& g, float x, float y, float w, float h, float cs, float t) { g.drawRoundedRectangle (x, y, w, h, design::radius (cs), t); }
    template <typename T> inline void addRR (juce::Path& p, juce::Rectangle<T> r, float cs) { p.addRoundedRectangle (r.toFloat(), design::radius (cs)); }
    inline void addRR (juce::Path& p, float x, float y, float w, float h, float cs) { p.addRoundedRectangle (x, y, w, h, design::radius (cs)); }
    inline void addRR (juce::Path& p, float x, float y, float w, float h, float cx, float cy) { p.addRoundedRectangle (x, y, w, h, design::radius (cx), design::radius (cy)); }
    inline void addRR (juce::Path& p, float x, float y, float w, float h, float cx, float cy, bool a, bool b, bool c, bool d)
    { p.addRoundedRectangle (x, y, w, h, design::radius (cx), design::radius (cy), a, b, c, d); }
}

// Vibration des textes avec les basses (à la place de toute la fenêtre qui tremblait)
namespace Vibe
{
    inline float amount = 0.0f;   // en pixels
    inline float phase = 0.0f;    // avance à chaque image
    // décalage propre à chaque texte (selon son composant / sa position) : les textes ne bougent pas tous pareil
    inline juce::Point<float> offsetFor (const void* key, float salt = 0.0f)
    {
        if (amount < 0.05f) return {};
        const auto h = (float) (((juce::pointer_sized_uint) key >> 4) % 997u) + salt * 13.7f;
        return { amount * std::sin (phase * 1.9f + h * 0.71f), amount * 0.8f * std::cos (phase * 2.3f + h * 1.37f) };
    }
}

namespace themes
{
    struct Theme { const char* name; juce::uint32 c[13]; };

    inline const std::vector<Theme>& list()
    {
        //                         bg          panel       panel2      line        text        dim         accent1     accent2     accent3     accent4     accent5     keyWhite    keyBlack
        static const std::vector<Theme> t = [] { std::vector<Theme> v {
            { "Minuit", { 0xff0e1016, 0xff161921, 0xff1d212c, 0xff2a2f3d, 0xffe9ecf3, 0xff878da0, 0xff6ea8ff, 0xff5ccfc4, 0xffe58fb8, 0xff9a8cff, 0xffffb36b, 0xffe6e9f0, 0xff15181f } },
            { "Graphite", { 0xff141518, 0xff1b1c20, 0xff23252a, 0xff31333a, 0xffeeeff1, 0xff8d9099, 0xff8fb4d9, 0xff9cc9b4, 0xffd9a0ad, 0xffb3a7d9, 0xffd9b48f, 0xffe8e9ec, 0xff1a1b1f } },
            { "Néon", { 0xff0c0a14, 0xff14111f, 0xff1c1829, 0xff2d2740, 0xfff1edff, 0xff958cb3, 0xff4dd8ff, 0xff4dffc3, 0xffff4fd8, 0xffa66bff, 0xffffb84d, 0xffece8ff, 0xff15121f } },
            { "Aurore", { 0xff0b1416, 0xff112023, 0xff17292d, 0xff22393e, 0xffe6f4f2, 0xff86a3a0, 0xff58c7e0, 0xff6be3a6, 0xffe08ab8, 0xffa48cf0, 0xfff0d080, 0xffe4f1ef, 0xff102023 } },
            { "Braise", { 0xff141010, 0xff1d1716, 0xff261e1c, 0xff3a2d29, 0xfff5ebe6, 0xffa3918a, 0xffff9a5a, 0xffe8c46a, 0xffff6b6b, 0xffd98a7a, 0xffffc48a, 0xfff2e8e3, 0xff1c1514 } },
            { "Océan", { 0xff08131f, 0xff0e1c2c, 0xff142538, 0xff1f3650, 0xffe4f1fb, 0xff7f9ab3, 0xff4fb3ff, 0xff4fe0d0, 0xffff8a9a, 0xff7f9cff, 0xffffd08a, 0xffe2eef8, 0xff0e1a28 } },
            { "Noir & blanc",   { 0xff000000, 0xff0c0c0c, 0xff181818, 0xff2e2e2e, 0xffffffff, 0xff8a8a8a, 0xffffffff, 0xffd6d6d6, 0xffbdbdbd, 0xffe8e8e8, 0xfff2f2f2, 0xfff0f0f0, 0xff111111 } },
            { "Café", { 0xff1a1613, 0xff221d19, 0xff2b2520, 0xff3d342d, 0xffefe5d8, 0xffa3968a, 0xffd9a66b, 0xffa8c08a, 0xffd98b7a, 0xffb39bc4, 0xffe8c48f, 0xffece3d6, 0xff1f1a16 } },
            { "Porcelaine", { 0xfff4f5f7, 0xffffffff, 0xffeef0f3, 0xffdde1e7, 0xff1b1e24, 0xff7d8492, 0xff3d7bff, 0xff2fae8a, 0xffe0577a, 0xff7a5cff, 0xfff08a3c, 0xffffffff, 0xff23262d } },
            { "Papier", { 0xfff5f1ea, 0xfffdfbf7, 0xffeee8de, 0xffddd5c7, 0xff2a2520, 0xff8c8478, 0xff3f7fc0, 0xff4c9a74, 0xffc4566e, 0xff7d62c0, 0xffc87a3a, 0xfffdfbf7, 0xff2b2722 } },
            { "Sakura", { 0xfffbf4f6, 0xffffffff, 0xfff5e9ee, 0xffead6df, 0xff2b1f25, 0xff9a8590, 0xffd4568a, 0xff5fae9a, 0xffe07a9a, 0xffa07ad4, 0xffe0a070, 0xffffffff, 0xff2e2228 } },
            { "Matcha", { 0xfff2f5ee, 0xffffffff, 0xffe8eee2, 0xffd5dfcc, 0xff1f2a1d, 0xff7f8f79, 0xff4f9a6a, 0xff7ab06a, 0xffd07a7a, 0xff8a86c4, 0xffd0a050, 0xffffffff, 0xff25302a } },
            { "Sable", { 0xfff8f2ea, 0xfffffdf9, 0xfff2e9dd, 0xffe6d8c6, 0xff2e261e, 0xff978977, 0xffc8763a, 0xff6fa07a, 0xffcf6f6f, 0xff9a7ec4, 0xffd9a04a, 0xffffffff, 0xff2e2620 } },
            { "Y2K skate",      { 0xff120f24, 0xff1c1838, 0xff262148, 0xff3a3366, 0xfff4f1ff, 0xff9d96c4, 0xff5ce1ff, 0xffc6ff4d, 0xffff5fbf, 0xffb18cff, 0xffffa94d, 0xffeeeaff, 0xff17132c } },
            { "Y2K chrome",     { 0xffdfe6f0, 0xfff4f7fb, 0xffe6ecf4, 0xffc3cddb, 0xff1b1d3a, 0xff6d7494, 0xff2f8cff, 0xff2fbf62, 0xffff3fa4, 0xff8a5cff, 0xffff8a1f, 0xffffffff, 0xff22243f } },
            { "Palestine",      { 0xff0f0f0f, 0xff181818, 0xff222222, 0xff343434, 0xfff5f5f5, 0xff9a9a9a, 0xff2fa35c, 0xff7bcf98, 0xffe5484d, 0xffdedede, 0xffc9a227, 0xfff2f2f2, 0xff141414 } },
            { "La France insoumise", { 0xff1a0f2a, 0xff25163c, 0xff301d4d, 0xff4b2d70, 0xfff8f0ff, 0xffb9a0d6, 0xffb04fd6, 0xffe8332f, 0xffff5c8a, 0xff8e44ff, 0xffff8a3d, 0xfffaf5ff, 0xff1d1030 } },
            { "Brésil", { 0xff0a1420, 0xff0f1c2c, 0xff152437, 0xff22344d, 0xfff4f7ec, 0xff98a6b5, 0xff2fbf71, 0xffffd23f, 0xff4f86ff, 0xff7fa8ff, 0xffffb020, 0xfff2f5ee, 0xff0d1826 } },
            { "FL Studio",      { 0xff2b3137, 0xff353c43, 0xff3e464e, 0xff4d565f, 0xffdde3e8, 0xff8f99a2, 0xff5fb3e6, 0xff8fd14f, 0xffe56f9c, 0xffa98ee8, 0xffff9b3d, 0xffe9edf0, 0xff23282d } },
            { "Ableton Live",   { 0xff1e1e1e, 0xff2a2a2a, 0xff333333, 0xff464646, 0xffe6e6e6, 0xff9a9a9a, 0xff5bc0eb, 0xffb6e3a0, 0xffff6f61, 0xffc4a5ff, 0xffff9f43, 0xfff0f0f0, 0xff171717 } },
            { "Logic Pro",      { 0xff232427, 0xff2e3034, 0xff383a3f, 0xff4a4d53, 0xffe9eaec, 0xff9b9ea4, 0xff4b8bf5, 0xff63d07a, 0xffef6a8d, 0xffa48cf0, 0xfff2c94c, 0xfff2f3f5, 0xff1b1c1f } },
            { "Bitwig",         { 0xff1c1c1c, 0xff262626, 0xff2f2f2f, 0xff424242, 0xffececec, 0xff8f8f8f, 0xff53b8e6, 0xff8fcf5a, 0xffe85a8c, 0xffb294f0, 0xffff6a00, 0xfff4f4f4, 0xff141414 } },
            { "Pro Tools",      { 0xff262b33, 0xff2f353e, 0xff39404b, 0xff4b5361, 0xffe3e8ef, 0xff95a0ae, 0xff3db3e3, 0xff6cbf4a, 0xffd9567a, 0xff9d8de6, 0xffe8a23a, 0xffeef2f7, 0xff1e2229 } },
            { "Cubase",         { 0xff20232a, 0xff2a2e37, 0xff333844, 0xff454b59, 0xffe4e8f0, 0xff97a0b2, 0xff4a90e2, 0xff5fd3a0, 0xffe0607e, 0xffa98bf0, 0xfff09a3a, 0xffeef1f8, 0xff191b21 } },
            { "Jungle", { 0xff0d1410, 0xff131c16, 0xff19251d, 0xff26362b, 0xffeef3e6, 0xff93a58f, 0xff7fd36b, 0xff4fc3a0, 0xffff8a5c, 0xffc6e86a, 0xffffd45c, 0xffeef4e6, 0xff0e1a12 } },
            { "Désert",         { 0xff22160e, 0xff2e2015, 0xff3a2a1c, 0xff58422b, 0xfffaeedd, 0xffbaa084, 0xff6ab0d0, 0xff9cc46a, 0xffe8664a, 0xffd9b36a, 0xffe8a25a, 0xfff6ead6, 0xff20150d } },
            // Orchid : raccord avec le thème « orchidée » de FL Studio (noir profond, texte rose pâle, un seul accent rose-violet, pas d orange)
            { "Orchid",         { 0xff0f0f10, 0xff171618, 0xff1f1d20, 0xff2e2a2f, 0xfff3e6f0, 0xff9c8899, 0xffe6a8dc, 0xffc994d6, 0xfff0a8d0, 0xff9a68ae, 0xffefb6e2, 0xfff4ecf2, 0xff151316 } },
            // thèmes des directions de design : une seule couleur d'action, le reste en neutres
            { "Console",        { 0xff111214, 0xff18191c, 0xff202226, 0xff2e3035, 0xffeae7e0, 0xff8e8f93, 0xffffb000, 0xffd8d3c6, 0xffff5533, 0xffa4a7ac, 0xffffb000, 0xffe6e3dc, 0xff151618 } },
            { "Papier",         { 0xffededea, 0xfff8f8f6, 0xffe2e2dd, 0xffc4c4bd, 0xff111111, 0xff66655f, 0xffe5281c, 0xff111111, 0xffe5281c, 0xff66655f, 0xff111111, 0xfffbfbf9, 0xff1a1a1a } },
            { "Studio",         { 0xff0c0c0d, 0xff151516, 0xff1d1d1f, 0xff2b2b2e, 0xfff1f0ed, 0xff818186, 0xff2fd67b, 0xffe9e8e4, 0xffff453a, 0xff9c9ca2, 0xff2fd67b, 0xffeceae6, 0xff141415 } },
            { "Orbite",         { 0xff161514, 0xff1f1e1c, 0xff292725, 0xff3a3734, 0xfff2eee8, 0xff9a948c, 0xffff5a1f, 0xff8fb8a8, 0xffd9826b, 0xffb3aa9f, 0xffe8b04a, 0xfff0ece6, 0xff181716 } },
        };
        if (! design::on()) v.resize (v.size() - 4);   // interface actuelle : pas de thèmes de design dans la liste
        else
        {
            // refonte : seulement des thèmes bien différents les uns des autres (les sombres « presque pareils » et les DAW gris sont retirés)
            static const juce::StringArray keep { "Minuit", juce::String::fromUTF8 ("Néon"), "Braise", "Noir & blanc", "Porcelaine", "Sakura", "Jungle",
                                                  "FL Studio", "Palestine", "La France insoumise", juce::String::fromUTF8 ("Brésil"), "Orchid", "Console", "Papier", "Studio", "Orbite" };
            const int n = (int) v.size();
            std::vector<Theme> kept;
            for (int i = 0; i < n; ++i)
                if (i >= n - 4 || (keep.contains (juce::String::fromUTF8 (v[(size_t) i].name)) && juce::String::fromUTF8 (v[(size_t) i].name) != "Papier"))
                    kept.push_back (v[(size_t) i]);
            v = kept;
        }
        return v; } ();
        return t;
    }

    // thème par défaut de la direction de design active (les 3 derniers de la liste)
    inline int designIndex() { return (int) list().size() - 4 + juce::jlimit (0, 3, design::id - 1); }
    inline juce::String settingsKey() { return design::on() ? "themeD" + juce::String (design::id) : juce::String ("theme"); }

    // thème choisi, retrouvé par son nom (un thème ajouté dans la liste ne décale plus le choix de la personne).
    // Anciens réglages (numéro seul) : dans les versions de design, « Orchid » s est glissé avant les 4 thèmes de design.
    inline int savedIndex (juce::PropertiesFile& st, int fallback)
    {
        const auto& l = list();
        const auto nm = st.getValue (settingsKey() + "Name");
        if (nm.isNotEmpty())
            for (int i = 0; i < (int) l.size(); ++i) if (juce::String::fromUTF8 (l[(size_t) i].name) == nm) return i;
        if (! st.containsKey (settingsKey())) return fallback;
        int idx = st.getIntValue (settingsKey(), fallback);
        if (design::on() && idx >= (int) l.size() - 5) ++idx;
        return juce::jlimit (0, (int) l.size() - 1, idx);
    }
    inline void storeIndex (juce::PropertiesFile& st, int index)
    {
        const auto& l = list();
        st.setValue (settingsKey(), index);
        if (juce::isPositiveAndBelow (index, (int) l.size())) st.setValue (settingsKey() + "Name", juce::String::fromUTF8 (l[(size_t) index].name));
    }

    inline void apply (int index)
    {
        const auto& th = list()[(size_t) juce::jlimit (0, (int) list().size() - 1, index)];
        juce::Colour* targets[] = { &Palette::bg, &Palette::panel, &Palette::panel2, &Palette::line, &Palette::text, &Palette::dim,
                                    &Palette::blue, &Palette::mint, &Palette::pink, &Palette::lavender, &Palette::peach,
                                    &Palette::keyWhite, &Palette::keyBlack };
        for (int i = 0; i < 13; ++i) *targets[i] = juce::Colour (th.c[i]);
        Palette::light = Palette::bg.getPerceivedBrightness() > 0.5f;
        Palette::y2k = juce::String (th.name).startsWith ("Y2K");
        const auto nm = juce::String::fromUTF8 (th.name);
        Palette::decor = nm == "Palestine" ? 2 : (nm == "La France insoumise" ? 3 : (nm == juce::String::fromUTF8 ("Brésil") ? 4 : (nm == "Jungle" ? 5 : (nm.startsWith ("D") && nm.endsWith ("sert") ? 6 : 0))));
    }

    inline juce::StringArray names()
    {
        juce::StringArray a;
        for (auto& t : list()) a.add (fr (t.name));
        return a;
    }
}

// Police : plus grande, adaptée à la langue (japonais / chinois)
inline juce::Font uiFont (float h, int style = juce::Font::plain)
{
    { const float mn = ui::flat() ? 14.0f : 12.5f; h = h < mn ? mn : h; }   // V3 : jamais de texte minuscule
    const int l = i18n::current().load();
   #if JUCE_WINDOWS
    // directions de design : une police propre à chacune (plus de Segoe UI partout)
    if (design::on() && l != i18n::JA && l != i18n::ZH)
    {
        if (design::console()) return juce::Font (juce::FontOptions ("Bahnschrift", h, style));
        if (design::studio())  return juce::Font (juce::FontOptions ("Corbel", h + 0.5f, style));
        if (design::orbit())   return juce::Font (juce::FontOptions ("Trebuchet MS", h, style));
    }
   #endif
    if (l != i18n::JA && l != i18n::ZH)
   #if JUCE_MAC   // polices du Mac (Segoe UI n existe que sur Windows)
    if (l == i18n::JA) return juce::Font (juce::FontOptions ("Hiragino Sans", h, style));
    if (l == i18n::ZH) return juce::Font (juce::FontOptions ("PingFang SC", h, style));
    return juce::Font (juce::FontOptions ("Helvetica Neue", h, style));
   #else
    if (l == i18n::JA) return juce::Font (juce::FontOptions ("Yu Gothic UI", h, style));
    if (l == i18n::ZH) return juce::Font (juce::FontOptions ("Microsoft YaHei UI", h, style));
    return juce::Font (juce::FontOptions ("Segoe UI", h, style));
   #endif
}

// Icônes dessinées en vectoriel (pas d'emoji) : remplacent les symboles ⚙ ⧉ ✂ ★ ● ■ ▶ ◀ en tête du texte des boutons
namespace icons
{
    inline bool isIcon (juce::juce_wchar c)
    {
        return c == 0x2699 || c == 0x29C9 || c == 0x2702 || c == 0x2605 || c == 0x25CF || c == 0x25A0 || c == 0x25B6 || c == 0x25C0 || c == 0x25A3;
    }

    inline void draw (juce::Graphics& g, juce::juce_wchar c, juce::Rectangle<float> b, juce::Colour col)
    {
        g.setColour (col);
        const float s = juce::jmin (b.getWidth(), b.getHeight());
        b = b.withSizeKeepingCentre (s, s);
        const float lw = juce::jmax (1.3f, s * 0.11f);
        const float x = b.getX(), y = b.getY();
        const auto ctr = b.getCentre();
        const float pi2 = juce::MathConstants<float>::twoPi;
        switch (c)
        {
            case 0x2699:   // réglages : roue dentée
            {
                juce::Path p;
                const int teeth = 8;
                const float R = s * 0.49f, r = s * 0.36f;
                for (int i = 0; i < teeth; ++i)
                {
                    const float a = (float) i * pi2 / (float) teeth;
                    const float pts[4][2] = { { r, a - 0.36f }, { R, a - 0.17f }, { R, a + 0.17f }, { r, a + 0.36f } };
                    for (int k = 0; k < 4; ++k)
                    {
                        const juce::Point<float> q (ctr.x + pts[k][0] * std::sin (pts[k][1]), ctr.y - pts[k][0] * std::cos (pts[k][1]));
                        if (i == 0 && k == 0) p.startNewSubPath (q); else p.lineTo (q);
                    }
                }
                p.closeSubPath();
                p.addEllipse (juce::Rectangle<float> (s * 0.30f, s * 0.30f).withCentre (ctr));
                p.setUsingNonZeroWinding (false);
                g.fillPath (p);
                break;
            }
            case 0x29C9:   // détacher : deux fenêtres qui se chevauchent
            {
                const juce::Rectangle<float> back (x + s * 0.32f, y + s * 0.06f, s * 0.60f, s * 0.60f);
                juce::Rectangle<float> front (x + s * 0.08f, y + s * 0.34f, s * 0.60f, s * 0.60f);
                dz::drawRR (g, back, s * 0.10f, lw);
                dz::drawRR (g, front, s * 0.10f, lw);
                g.fillRect (front.removeFromTop (s * 0.16f).reduced (lw * 0.5f, 0.0f));   // barre de titre de la fenêtre détachée
                break;
            }
            case 0x2702:   // ciseaux (couper)
            {
                const float rr = s * 0.15f;
                g.drawEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre ({ x + s * 0.22f, y + s * 0.27f }), lw);
                g.drawEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre ({ x + s * 0.22f, y + s * 0.73f }), lw);
                g.drawLine (x + s * 0.34f, y + s * 0.35f, x + s * 0.96f, y + s * 0.72f, lw);
                g.drawLine (x + s * 0.34f, y + s * 0.65f, x + s * 0.96f, y + s * 0.28f, lw);
                break;
            }
            case 0x2605:   // étoile (presets)
            {
                juce::Path p;
                p.addStar (ctr, 5, s * 0.22f, s * 0.50f, 0.0f);
                g.fillPath (p);
                break;
            }
            case 0x25A3:   // sauver : disquette
            {
                juce::Path p;
                const float k = s * 0.14f;
                p.startNewSubPath (x + s * 0.1f, y + s * 0.1f); p.lineTo (x + s * 0.74f, y + s * 0.1f); p.lineTo (x + s * 0.9f, y + s * 0.26f);
                p.lineTo (x + s * 0.9f, y + s * 0.9f); p.lineTo (x + s * 0.1f, y + s * 0.9f); p.closeSubPath();
                g.strokePath (p, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.fillRect (juce::Rectangle<float> (x + s * 0.28f, y + s * 0.1f, s * 0.36f, s * 0.24f));   // volet
                dz::drawRR (g, juce::Rectangle<float> (x + s * 0.24f, y + s * 0.54f, s * 0.52f, s * 0.36f), k * 0.3f, lw * 0.8f);   // étiquette
                break;
            }
            case 0x25CF: g.fillEllipse (b.reduced (s * 0.2f)); break;                  // enregistrer
            case 0x25A0: dz::fillRR (g, b.reduced (s * 0.24f), s * 0.06f); break;   // stop
            case 0x25B6: case 0x25C0:                                                  // flèches
            {
                juce::Path p;
                if (c == 0x25B6) p.addTriangle (x + s * 0.25f, y + s * 0.18f, x + s * 0.25f, y + s * 0.82f, x + s * 0.82f, y + s * 0.5f);
                else             p.addTriangle (x + s * 0.75f, y + s * 0.18f, x + s * 0.75f, y + s * 0.82f, x + s * 0.18f, y + s * 0.5f);
                g.fillPath (p);
                break;
            }
            default: break;
        }
    }
}

// Icônes des pages (barre latérale de la V2) : Son, Effets, Accords & MIDI, Arpège, Sampler, Synthé
inline void drawTabIcon (juce::Graphics& g, int idx, juce::Rectangle<float> b, juce::Colour col)
{
    g.setColour (col);
    const juce::PathStrokeType st (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;
    const float x = b.getX(), y = b.getY(), w = b.getWidth(), h = b.getHeight();
    switch (idx)
    {
        case 0:   // son : forme d'onde
            for (int i = 0; i < 6; ++i)
            {
                const float hh = h * (i % 3 == 0 ? 0.35f : (i % 3 == 1 ? 0.9f : 0.6f));
                const float xx = x + w * (0.1f + 0.16f * i);
                p.startNewSubPath (xx, y + (h - hh) * 0.5f); p.lineTo (xx, y + (h + hh) * 0.5f);
            }
            g.strokePath (p, st); break;
        case 1:   // effets : deux potards
            g.drawEllipse (x + 1.0f, y + h * 0.15f, w * 0.42f, w * 0.42f, 1.6f);
            g.drawEllipse (x + w * 0.5f, y + h * 0.45f, w * 0.42f, w * 0.42f, 1.6f);
            p.startNewSubPath (x + 1.0f + w * 0.21f, y + h * 0.15f + w * 0.21f); p.lineTo (x + 1.0f + w * 0.21f, y + h * 0.15f + 2.0f);
            p.startNewSubPath (x + w * 0.71f, y + h * 0.45f + w * 0.21f); p.lineTo (x + w * 0.88f, y + h * 0.45f + w * 0.1f);
            g.strokePath (p, st); break;
        case 2:   // accords : 3 notes empilées
            for (int i = 0; i < 3; ++i) dz::fillRR (g, x + w * (0.1f + 0.12f * i), y + h * (0.68f - 0.26f * i), w * 0.5f, h * 0.18f, 2.0f);
            break;
        case 3:   // arpège : escalier
            p.startNewSubPath (x + 1.0f, y + h - 2.0f);
            for (int i = 0; i < 4; ++i) { p.lineTo (x + 1.0f + w * 0.24f * i, y + h - 2.0f - h * 0.24f * i); p.lineTo (x + 1.0f + w * 0.24f * (i + 1), y + h - 2.0f - h * 0.24f * i); }
            g.strokePath (p, st); break;
        case 4:   // sampler : ciseaux / tranches
            for (int i = 0; i < 3; ++i) dz::drawRR (g, x + w * (0.05f + 0.31f * i), y + h * 0.25f, w * 0.26f, h * 0.5f, 2.0f, 1.6f);
            break;
        default:  // synthé : sinus
            p.startNewSubPath (x, y + h * 0.5f);
            for (int i = 1; i <= 24; ++i) p.lineTo (x + w * i / 24.0f, y + h * 0.5f - std::sin (i / 24.0f * juce::MathConstants<float>::twoPi) * h * 0.38f);
            g.strokePath (p, st); break;
    }
}

class VariantLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VariantLookAndFeel() { refreshColours(); }

    void refreshColours()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Palette::bg);
        setColour (juce::Label::textColourId, Palette::text);
        setColour (juce::TextButton::buttonColourId, Palette::panel2);
        setColour (juce::TextButton::buttonOnColourId, Palette::blue);
        setColour (juce::TextButton::textColourOffId, Palette::text);
        setColour (juce::TextButton::textColourOnId, Palette::light ? juce::Colours::white : Palette::bg);
        setColour (juce::Slider::textBoxTextColourId, Palette::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ToggleButton::textColourId, Palette::text);
        setColour (juce::TooltipWindow::backgroundColourId, Palette::panel2);
        setColour (juce::TooltipWindow::textColourId, Palette::text);
        setColour (juce::TooltipWindow::outlineColourId, Palette::line);
        setColour (juce::ComboBox::backgroundColourId, Palette::panel2);
        setColour (juce::ComboBox::textColourId, Palette::text);
        setColour (juce::ComboBox::outlineColourId, Palette::line);
        setColour (juce::ComboBox::arrowColourId, Palette::dim);
        setColour (juce::PopupMenu::backgroundColourId, Palette::panel.withAlpha (0.99f));   // non opaque : coins arrondis
        setColour (juce::PopupMenu::textColourId, Palette::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::blue.withAlpha (0.25f));
        setColour (juce::PopupMenu::highlightedTextColourId, Palette::text);
        setColour (juce::PopupMenu::headerTextColourId, Palette::dim);
        setColour (juce::ListBox::textColourId, Palette::text);
        setColour (juce::ScrollBar::thumbColourId, Palette::line.brighter (0.3f));
    }


#include "DesignLnf.inc"

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        if (design::on()) { drawRotaryD (g, juce::Rectangle<int> (x, y, w, h).toFloat(), pos, a0, a1, s); return; }
        const auto b      = juce::Rectangle<int> (x, y, w, h).toFloat();
        const auto c      = b.getCentre();
        const float rad   = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f;
        const float st    = rad > 30.0f ? 4.5f : 3.5f;
        const float arcR  = rad - st;
        const auto accent = s.isEnabled() ? s.findColour (juce::Slider::rotarySliderFillColourId) : Palette::dim;

        if (ui::flat())
        {
            // V3 : anneau fin ouvert en bas, valeur au centre en gras (se lit d'un coup d'œil, prend peu de place)
            const float ar = rad - 2.0f;
            juce::Path tr; tr.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
            g.setColour (Palette::text.withAlpha (Palette::light ? 0.12f : 0.10f));
            g.strokePath (tr, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
            const float an = a0 + pos * (a1 - a0);
            float fr0 = a0;
            if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) fr0 = a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0);
            if (std::abs (an - fr0) > 0.001f)
            {
                juce::Path v; v.addCentredArc (c.x, c.y, ar, ar, 0.0f, juce::jmin (fr0, an), juce::jmax (fr0, an), true);
                g.setColour (accent);
                g.strokePath (v, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
            }
            g.setColour (accent);
            g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (c.getPointOnCircumference (ar, an)));
            if (s.isMouseOverOrDragging())
            {
                g.setColour (accent.withAlpha (0.10f));
                g.fillEllipse (c.x - ar + 3.0f, c.y - ar + 3.0f, (ar - 3.0f) * 2.0f, (ar - 3.0f) * 2.0f);
            }
            g.setColour (Palette::text.withAlpha (s.isEnabled() ? 1.0f : 0.35f));
            g.setFont (uiFont (rad > 26.0f ? 13.5f : 12.5f, juce::Font::bold));
            g.drawFittedText (s.getTextFromValue (s.getValue()),
                              juce::Rectangle<float> (ar * 1.7f, 18.0f).withCentre (c.translated (0.0f, 1.0f)).toNearestInt(),
                              juce::Justification::centred, 1, 0.55f);
            return;
        }

        if (ui::level >= 2)
        {
            // potard épuré : un anneau fin, le corps plat, un trait pour la position, la valeur au centre
            const float st2 = rad > 30.0f ? 3.5f : 3.0f;
            const float ar = rad - st2 * 0.5f;
            juce::Path tr; tr.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
            g.setColour (Palette::line.withAlpha (0.9f));
            g.strokePath (tr, juce::PathStrokeType (st2, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const float an = a0 + pos * (a1 - a0);
            float fr0 = a0;
            if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) fr0 = a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0);
            if (std::abs (an - fr0) > 0.001f)
            {
                juce::Path v; v.addCentredArc (c.x, c.y, ar, ar, 0.0f, juce::jmin (fr0, an), juce::jmax (fr0, an), true);
                g.setColour (accent);
                g.strokePath (v, juce::PathStrokeType (st2, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            const float br = ar - st2 - 3.0f;
            g.setColour (Palette::panel2.brighter (Palette::light ? 0.0f : 0.05f));
            g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
            g.setColour (accent.withAlpha (s.isEnabled() ? 1.0f : 0.4f));
            g.drawLine (juce::Line<float> (c.getPointOnCircumference (br * 0.55f, an), c.getPointOnCircumference (br - 2.0f, an)), 2.2f);
            g.setColour (Palette::text.withAlpha (s.isEnabled() ? 0.92f : 0.35f));
            g.setFont (uiFont (rad > 30.0f ? 13.0f : 12.5f));
            g.drawFittedText (s.getTextFromValue (s.getValue()),
                              juce::Rectangle<float> (br * 1.7f, 18.0f).withCentre (c.translated (0.0f, 1.0f)).toNearestInt(),
                              juce::Justification::centred, 1, 0.6f);
            return;
        }

        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, a0, a1, true);
        g.setColour (Palette::line);
        g.strokePath (track, juce::PathStrokeType (st, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float ang = a0 + pos * (a1 - a0);
        float from = a0;
        if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0)
            from = a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0);

        if (std::abs (ang - from) > 0.001f)
        {
            juce::Path v;
            v.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (from, ang), juce::jmax (from, ang), true);
            if (ui::level < 1)
            {
                g.setColour (accent.withAlpha (0.18f));   // halo doux (V1 : retiré, l arc seul se lit mieux)
                g.strokePath (v, juce::PathStrokeType (st * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour (accent);
            g.strokePath (v, juce::PathStrokeType (st, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float bodyR = arcR - (rad > 30.0f ? 8.0f : 6.0f);
        juce::ColourGradient body (Palette::panel2.brighter (Palette::light ? 0.02f : 0.12f), c.x, c.y - bodyR,
                                   Palette::panel2.darker (Palette::light ? 0.04f : 0.15f), c.x, c.y + bodyR, false);
        g.setGradientFill (body);
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (Palette::line.withAlpha (0.8f));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

        g.setColour (accent);
        g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (c.getPointOnCircumference (bodyR - 6.0f, ang)));

        g.setColour (Palette::text.withAlpha (s.isEnabled() ? (ui::v1() ? 1.0f : 0.92f) : 0.35f));
        g.setFont (uiFont (rad > 30.0f ? 13.0f : 12.5f, ui::v1() ? juce::Font::bold : juce::Font::plain));   // V1 : valeur en gras, plus lisible
        g.drawFittedText (s.getTextFromValue (s.getValue()),
                          juce::Rectangle<float> (bodyR * 1.8f, 18.0f).withCentre (c.translated (0.0f, ui::v1() ? 1.0f : 3.0f) + Vibe::offsetFor (&s)).toNearestInt(),
                          juce::Justification::centred, 1, 0.6f);
    }

    // Fader façon table de mixage (réglages moins utilisés : prend moins de place, se lit d'un coup d'œil)
    juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override
    {
        if (s.getProperties().contains ("hfill")) { juce::Slider::SliderLayout hl; hl.sliderBounds = s.getLocalBounds(); return hl; }
        if (! s.getProperties().contains ("fader")) return juce::LookAndFeel_V4::getSliderLayout (s);
        juce::Slider::SliderLayout l;
        auto b = s.getLocalBounds();
        if (s.isHorizontal()) { b.removeFromRight (juce::jmin (58, b.getWidth() / 3)); l.sliderBounds = b.reduced (2, 0); }
        else { b.removeFromTop (22); l.sliderBounds = b.reduced (0, 2); }
        return l;
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float minPos, float maxPos,
                           juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        if (s.getProperties().contains ("hfill"))
        {
            // barre horizontale qui se remplit de la couleur du thème jusqu'à la valeur, nom + valeur écrits dedans
            const auto accent = s.isEnabled() ? s.findColour (juce::Slider::rotarySliderFillColourId) : Palette::dim;
            const auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) s.getWidth(), (float) s.getHeight()).reduced (1.0f);
            const float rr = juce::jmin (10.0f, b.getHeight() * 0.5f);
            const auto solid = ! s.isEnabled() ? Palette::dim : (accent.getSaturation() < 0.25f ? (Palette::light ? juce::Colours::black : juce::Colours::white) : accent);
            g.setColour (Palette::light ? juce::Colours::black.withAlpha (0.10f) : juce::Colours::black.withAlpha (0.45f));
            dz::fillRR (g, b, rr);
            g.setColour (Palette::text.withAlpha (0.10f));
            dz::drawRR (g, b.reduced (0.5f), rr, 1.0f);
            const float zero = (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) ? b.getX() + (float) s.valueToProportionOfLength (0.0) * b.getWidth() : b.getX();
            const float px = juce::jlimit (b.getX(), b.getRight(), sliderPos);
            juce::Path clip; dz::addRR (clip, b, rr);
            g.saveState();
            g.reduceClipRegion (clip);
            const auto fillR = juce::Rectangle<float> (juce::jmin (zero, px), b.getY(), std::abs (px - zero), b.getHeight());
            g.setColour (solid);   // couleur franche, pas de dégradé pastel
            g.fillRect (fillR);
            g.restoreState();
            if (s.isMouseOverOrDragging()) { g.setColour (accent.withAlpha (0.7f)); dz::drawRR (g, b, rr, 1.4f); }
            // texte lisible des deux côtés du remplissage
            const auto t = b.reduced (12.0f, 0.0f);
            const auto onFill = solid.getPerceivedBrightness() > 0.55f ? juce::Colours::black : juce::Colours::white;
            auto drawTexts = [&] (juce::Colour ink)
            {
                g.setColour (ink.withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.45f));
                g.setFont (uiFont (15.0f, juce::Font::bold));
                g.drawText (s.getTextFromValue (s.getValue()), t, juce::Justification::centredRight, false);
                g.setFont (uiFont (15.0f));
                g.drawText (s.getProperties()["hname"].toString(), t.withTrimmedRight (70.0f), juce::Justification::centredLeft, true);
            };
            drawTexts (Palette::text);
            g.saveState();
            g.reduceClipRegion (fillR.toNearestInt());
            drawTexts (onFill);
            g.restoreState();
            return;
        }
        if (! s.getProperties().contains ("fader"))
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, s);
            return;
        }
        const auto accent = s.isEnabled() ? s.findColour (juce::Slider::rotarySliderFillColourId) : Palette::dim;
        const bool horiz = s.isHorizontal();
        const auto solid = ! s.isEnabled() ? Palette::dim : (accent.getSaturation() < 0.25f ? (Palette::light ? juce::Colours::black : juce::Colours::white) : accent);
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
        const float zero = (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
        const auto txt = s.getTextFromValue (s.getValue());
        // barre qui se remplit de la couleur du thème (plus de petit curseur de console)
        auto fillBar = [&] (juce::Rectangle<float> track, juce::Rectangle<float> filled)
        {
            const float rr = juce::jmin (track.getWidth(), track.getHeight()) * 0.5f;
            // couleur franche : la couleur du thème bien pleine, ou blanc / noir pur pour les réglages neutres — jamais pastel
            g.setColour (Palette::light ? juce::Colours::black.withAlpha (0.10f) : juce::Colours::black.withAlpha (0.45f));
            dz::fillRR (g, track, rr);
            g.setColour (Palette::text.withAlpha (0.10f));
            dz::drawRR (g, track.reduced (0.5f), rr, 1.0f);
            juce::Path clip; dz::addRR (clip, track, rr);
            g.saveState();
            g.reduceClipRegion (clip);
            g.setColour (solid);
            g.fillRect (filled);
            g.restoreState();
            if (s.isMouseOverOrDragging()) { g.setColour (accent.withAlpha (0.75f)); dz::drawRR (g, track, rr, 1.3f); }
        };
        g.setFont (uiFont (14.0f, juce::Font::bold));
        if (horiz)
        {
            const auto track = area.withSizeKeepingCentre (area.getWidth(), juce::jmin (area.getHeight(), 16.0f));
            const float zx = track.getX() + zero * track.getWidth();
            const float px = juce::jlimit (track.getX(), track.getRight(), sliderPos);
            fillBar (track, { juce::jmin (zx, px), track.getY(), std::abs (px - zx), track.getHeight() });
            g.setColour (Palette::text.withAlpha (s.isEnabled() ? 0.95f : 0.4f));
            g.drawFittedText (txt, juce::Rectangle<int> ((int) area.getRight() + 8, 0, s.getWidth() - (int) area.getRight() - 8, s.getHeight()), juce::Justification::centredLeft, 1, 0.6f);
            return;
        }
        const auto track = area.withSizeKeepingCentre (juce::jmin (area.getWidth(), 30.0f), area.getHeight());
        const float zy = track.getBottom() - zero * track.getHeight();
        const float py = juce::jlimit (track.getY(), track.getBottom(), sliderPos);
        fillBar (track, { track.getX(), juce::jmin (zy, py), track.getWidth(), std::abs (zy - py) });
        g.setColour (Palette::text.withAlpha (s.isEnabled() ? 0.95f : 0.4f));
        g.drawFittedText (txt, juce::Rectangle<int> (0, 0, s.getWidth(), 18), juce::Justification::centred, 1, 0.6f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        if (design::on()) { drawButtonBackgroundD (g, b, over, down); return; }
        // style moderne : pilule arrondie, verre sombre quand éteint, dégradé lumineux + halo quand allumé,
        // le bouton se resserre légèrement au clic
        auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        if (down) r = r.reduced (1.0f);
        const bool on = b.getToggleState();
        const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
        const auto base = b.findColour (juce::TextButton::buttonColourId);
        const float radius = juce::jmin (r.getHeight() * 0.5f, 12.0f);

        if (ui::level >= 1 && b.getProperties().contains ("tab"))
        {
            auto t = b.getLocalBounds().toFloat();
            if (ui::v1())
            {
                // V1 : onglets en commande segmentée, l'actif plein (couleur de la page), les autres en texte seul
                t = t.reduced (2.0f, 3.0f);
                if (on) { g.setColour (accent); dz::fillRR (g, t, t.getHeight() * 0.5f); }
                else if (over) { g.setColour (Palette::text.withAlpha (0.07f)); dz::fillRR (g, t, t.getHeight() * 0.5f); }
                return;
            }
            if (ui::sidebar())
            {
                // V2 : rangée de la barre latérale, fond teinté + barre de couleur à gauche pour la page ouverte
                t = t.reduced (0.0f, 1.0f);
                if (on || over)
                {
                    g.setColour (on ? accent.withAlpha (Palette::light ? 0.16f : 0.14f) : Palette::text.withAlpha (0.05f));
                    dz::fillRR (g, t, 8.0f);
                }
                if (on) { g.setColour (accent); dz::fillRR (g, t.getX(), t.getY() + 9.0f, 3.0f, t.getHeight() - 18.0f, 1.5f); }
                return;
            }
            // V3 : texte seul, trait de couleur sous l'onglet actif sur toute sa largeur
            if (over && ! on) { g.setColour (Palette::text.withAlpha (0.05f)); dz::fillRR (g, t.reduced (2.0f, 6.0f), 6.0f); }
            if (on)
            {
                g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.0f), 0.0f, t.getY() + 4.0f, accent.withAlpha (Palette::light ? 0.16f : 0.20f), 0.0f, t.getBottom(), false));
                dz::fillRR (g, t.reduced (2.0f, 5.0f), 6.0f);
                g.setColour (accent); dz::fillRR (g, t.getX() + 8.0f, t.getBottom() - 3.0f, t.getWidth() - 16.0f, 3.0f, 1.5f);
            }
            return;
        }

        if (ui::flat())
        {
            // V3 : boutons plats rectangulaires (rayon 5), sans contour au repos : la couleur ne sert qu'à l'action principale
            const float rr = juce::jmin (r.getHeight() * 0.5f, 5.0f);
            if (on) { g.setColour (accent.brighter (over ? 0.1f : 0.0f)); dz::fillRR (g, r, rr); return; }
            const bool tinted = base.getAlpha() > 0 && base.getAlpha() < 250 && base.getSaturation() > 0.15f;
            auto fill = tinted ? base.withAlpha (juce::jmin (0.30f, base.getFloatAlpha())) : Palette::text.withAlpha (Palette::light ? 0.06f : 0.07f);
            if (over) fill = fill.withMultipliedAlpha (1.6f);
            g.setColour (fill);
            dz::fillRR (g, r, rr);
            if (b.hasKeyboardFocus (false)) { g.setColour (accent.withAlpha (0.6f)); dz::drawRR (g, r.reduced (0.5f), rr, 1.0f); }
            return;
        }

        if (ui::level >= 2)
        {
            // style plat : pas de halo ni de reflet, un fond net et un liseré fin
            const float rr = juce::jmin (r.getHeight() * 0.5f, 8.0f);
            if (on)
            {
                g.setColour (accent.brighter (over ? 0.1f : 0.0f));
                dz::fillRR (g, r, rr);
            }
            else
            {
                g.setColour (base.brighter (Palette::light ? 0.0f : (over ? 0.10f : 0.04f)));
                dz::fillRR (g, r, rr);
                g.setColour (over ? accent.withAlpha (0.8f) : Palette::text.withAlpha (Palette::light ? 0.16f : 0.09f));
                dz::drawRR (g, r.reduced (0.5f), rr, 1.0f);
            }
            return;
        }

        if (on && ui::v1())
        {
            g.setColour (accent.brighter (over ? 0.1f : 0.0f));   // V1 : plein, sans halo ni reflet
            dz::fillRR (g, r, juce::jmin (r.getHeight() * 0.5f, 8.0f));
        }
        else if (on)
        {
            for (int k = 3; k >= (ui::level >= 1 ? 3 : 1); --k)   // halo doux autour (un seul anneau, plus discret, en interface optimisée)
            {
                g.setColour (accent.withAlpha (0.07f * (float) (4 - k)));
                dz::fillRR (g, r.expanded ((float) k * 1.2f), radius + (float) k * 1.2f);
            }
            const auto a2 = accent.withRotatedHue (-0.06f).brighter (0.15f);
            g.setGradientFill (juce::ColourGradient (a2.brighter (over ? 0.12f : 0.0f), r.getX(), r.getY(),
                                                     accent.darker (0.12f), r.getRight(), r.getBottom(), false));
            dz::fillRR (g, r, radius);
            g.setColour (juce::Colours::white.withAlpha (0.28f));
            dz::drawRR (g, r.reduced (0.5f), radius, 1.0f);
        }
        else if (ui::v1())
        {
            // V1 : rectangle arrondi (plus de pilule), couleurs adoucies : un bouton coloré ne crie plus plus fort que le reste
            const float rr = juce::jmin (r.getHeight() * 0.5f, 8.0f);
            const bool tinted = base.getAlpha() > 0 && base.getSaturation() > 0.15f;
            const auto b2 = tinted ? base.withMultipliedAlpha (0.55f) : base;
            g.setColour (b2.brighter (Palette::light ? 0.0f : (over ? 0.14f : 0.06f)));
            dz::fillRR (g, r, rr);
            g.setColour (over ? accent.withAlpha (0.7f) : (tinted ? base.withAlpha (0.55f) : Palette::text.withAlpha (Palette::light ? 0.18f : 0.10f)));
            dz::drawRR (g, r.reduced (0.5f), rr, 1.0f);
        }
        else
        {
            const auto top = base.brighter (Palette::light ? 0.03f : (over ? 0.16f : 0.09f));
            g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), base.darker (Palette::light ? 0.02f : 0.08f), r.getX(), r.getBottom(), false));
            dz::fillRR (g, r, radius);
            // fin liseré : clair en haut (reflet de verre), accent au survol
            g.setColour (over ? accent.withAlpha (0.75f) : Palette::text.withAlpha (Palette::light ? 0.22f : 0.12f));
            dz::drawRR (g, r.reduced (0.5f), radius, over ? 1.3f : 1.0f);
            if (! Palette::light)
            {
                g.setColour (juce::Colours::white.withAlpha (0.06f));
                g.drawLine (r.getX() + radius, r.getY() + 1.0f, r.getRight() - radius, r.getY() + 1.0f, 1.0f);
            }
        }
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return uiFont (juce::jmin (14.0f, h * 0.48f)); }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        if (design::on()) { drawToggleD (g, b, over); return; }
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const auto accent = b.isColourSpecified (juce::ToggleButton::tickColourId)
                              ? b.findColour (juce::ToggleButton::tickColourId) : Palette::mint;
        if (ui::flat() && b.getHeight() >= 30)
        {
            // V3, quand il y a la place : grande tuile cliquable (toute la case), voyant + grand interrupteur, texte lisible
            auto t = r.reduced (1.0f);
            g.setColour (on ? accent.withAlpha (Palette::light ? 0.18f : 0.16f) : Palette::text.withAlpha (over ? 0.09f : 0.055f));
            dz::fillRR (g, t, 8.0f);
            g.setColour (on ? accent.withAlpha (0.85f) : Palette::text.withAlpha (over ? 0.25f : 0.10f));
            dz::drawRR (g, t.reduced (0.5f), 8.0f, on ? 1.4f : 1.0f);
            auto sw = t.removeFromLeft (52.0f).withSizeKeepingCentre (38.0f, 20.0f);
            g.setColour (on ? accent : Palette::text.withAlpha (0.16f));
            dz::fillRR (g, sw, 10.0f);
            const float d = 16.0f;
            if (on) { g.setColour (accent.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (d + 8.0f, d + 8.0f).withCentre ({ sw.getRight() - d * 0.5f - 2.0f, sw.getCentreY() })); }
            g.setColour (on ? (Palette::light ? juce::Colours::white : Palette::bg) : Palette::text.withAlpha (0.8f));
            g.fillEllipse (on ? sw.getRight() - d - 2.0f : sw.getX() + 2.0f, sw.getCentreY() - d * 0.5f, d, d);
            g.setColour (on ? Palette::text : Palette::text.withAlpha (0.78f));
            const auto text = b.getButtonText();
            auto area = t.withTrimmedRight (8.0f);
            float fs = 15.0f;
            while (fs > 13.0f && (float) juce::GlyphArrangement::getStringWidthInt (uiFont (fs, juce::Font::bold), text) > area.getWidth()) fs -= 0.5f;
            g.setFont (uiFont (fs, on ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText (text, area.toNearestInt(), juce::Justification::centredLeft, 2, 0.8f);
            return;
        }
        if (ui::flat())
        {
            // V3 : petit interrupteur (30 x 16), texte juste à côté
            const auto s3 = r.removeFromLeft (34.0f).withSizeKeepingCentre (30.0f, 16.0f);
            g.setColour (on ? accent : Palette::text.withAlpha (over ? 0.20f : 0.13f));
            dz::fillRR (g, s3, 8.0f);
            const float d3 = 12.0f;
            g.setColour (on ? (Palette::light ? juce::Colours::white : Palette::bg) : Palette::text.withAlpha (0.75f));
            g.fillEllipse (on ? s3.getRight() - d3 - 2.0f : s3.getX() + 2.0f, s3.getCentreY() - d3 * 0.5f, d3, d3);
            g.setColour (on ? Palette::text : Palette::text.withAlpha (0.7f));
            const auto text = b.getButtonText();
            const auto area = r.withTrimmedLeft (4.0f);
            float fs = 13.5f;
            while (fs > 10.0f && (float) juce::GlyphArrangement::getStringWidthInt (uiFont (fs), text) > area.getWidth()) fs -= 0.5f;
            g.setFont (uiFont (fs));
            g.drawFittedText (text, area.toNearestInt(), juce::Justification::centredLeft, area.getHeight() >= fs * 2.1f ? 2 : 1, 0.7f);
            return;
        }
        const auto sw = r.removeFromLeft (44.0f).withSizeKeepingCentre (38.0f, 20.0f);

        g.setColour (on ? accent : (over ? Palette::panel2.brighter (0.1f) : Palette::panel2));
        dz::fillRR (g, sw, 10.0f);
        g.setColour (on ? accent.brighter (0.3f) : Palette::text.withAlpha (over ? 0.6f : 0.3f));
        dz::drawRR (g, sw, 10.0f, 1.0f);

        const float d  = 14.0f;
        const float kx = on ? sw.getRight() - d - 3.0f : sw.getX() + 3.0f;
        g.setColour (on ? (Palette::light ? juce::Colours::white : Palette::bg) : Palette::dim);
        g.fillEllipse (kx, sw.getCentreY() - d * 0.5f, d, d);

        g.setColour (on ? Palette::text : Palette::dim);
        // mots longs (allemand, russe…) : la police rétrécit puis le texte passe sur 2 lignes, jamais coupé par « … »
        const auto text = b.getButtonText();
        const auto area = r.withTrimmedLeft (6.0f) + Vibe::offsetFor (&b);
        float fs = 14.0f;
        while (fs > 10.0f && (float) juce::GlyphArrangement::getStringWidthInt (uiFont (fs), text) > area.getWidth()) fs -= 0.5f;
        g.setFont (uiFont (fs));
        const int lines = area.getHeight() >= fs * 2.1f ? 2 : 1;
        g.drawFittedText (text, area.toNearestInt(), juce::Justification::centredLeft, lines, 0.7f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool down, int, int, int, int, juce::ComboBox& box) override
    {
        if (design::on()) { drawComboD (g, w, h, down, box); return; }
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w - 2.0f, (float) h - 2.0f).reduced (0.5f);
        const bool over = box.isMouseOver (true);
        const float rad = juce::jmin (7.0f, r.getHeight() * 0.3f);
        if (ui::flat())
        {
            // V3 : champ avec un léger dégradé, une barre de couleur à gauche, un chevron dans sa pastille ; s'allume au survol
            const auto acc = Palette::blue;
            g.setGradientFill (juce::ColourGradient (Palette::text.withAlpha (over || down ? 0.13f : 0.09f), 0.0f, 0.0f,
                                                     Palette::text.withAlpha (over || down ? 0.07f : 0.04f), 0.0f, (float) h, false));
            dz::fillRR (g, r, 7.0f);
            g.setColour (acc.withAlpha (over || down ? 0.95f : 0.6f));
            dz::fillRR (g, r.getX() + 3.0f, r.getY() + 6.0f, 3.0f, r.getHeight() - 12.0f, 1.5f);
            g.setColour (over || down || box.hasKeyboardFocus (true) ? acc.withAlpha (0.7f) : Palette::text.withAlpha (0.08f));
            dz::drawRR (g, r.reduced (0.5f), 7.0f, 1.0f);
            auto pill = juce::Rectangle<float> ((float) w - 28.0f, (float) h * 0.5f - 10.0f, 20.0f, 20.0f);
            g.setColour (acc.withAlpha (over || down ? 0.30f : 0.14f));
            g.fillEllipse (pill);
            juce::Path chev;
            const float ax = pill.getCentreX(), ay = pill.getCentreY() + (down ? 1.0f : 0.0f);
            chev.startNewSubPath (ax - 4.0f, ay - 1.8f); chev.lineTo (ax, ay + 2.2f); chev.lineTo (ax + 4.0f, ay - 1.8f);
            g.setColour (over || down ? Palette::text : acc);
            g.strokePath (chev, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            return;
        }
        // fond légèrement creusé (comme un champ), bordure qui s'allume au survol
        g.setGradientFill (juce::ColourGradient (Palette::panel2.darker (Palette::light ? 0.02f : 0.18f), 0.0f, 0.0f,
                                                 Palette::panel2.brighter (over ? 0.10f : 0.03f), 0.0f, (float) h, false));
        dz::fillRR (g, r, rad);
        g.setColour (down || box.hasKeyboardFocus (true) ? Palette::blue : (over ? Palette::text.withAlpha (0.7f) : Palette::text.withAlpha (0.3f)));
        dz::drawRR (g, r, rad, 1.0f);

        // bouton flèche : pastille de la couleur du thème à droite
        auto btn = juce::Rectangle<float> ((float) w - 26.0f, 3.0f, 20.0f, (float) h - 8.0f);
        g.setColour (Palette::blue.withAlpha (over || down ? 0.30f : 0.16f));
        dz::fillRR (g, btn, juce::jmin (6.0f, btn.getHeight() * 0.4f));
        juce::Path arrow;
        const float ax = btn.getCentreX(), ay = btn.getCentreY() + (down ? 1.0f : 0.0f);
        arrow.startNewSubPath (ax - 4.0f, ay - 1.8f);
        arrow.lineTo (ax, ay + 2.2f);
        arrow.lineTo (ax + 4.0f, ay - 1.8f);
        g.setColour (over || down ? Palette::text : Palette::blue);
        g.strokePath (arrow, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return uiFont (14.0f); }
    juce::Font getPopupMenuFont() override                  { return uiFont (14.0f); }
    juce::Font getLabelFont (juce::Label& l) override       { return uiFont (juce::jmax (12.5f, l.getFont().getHeight())); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 36, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    // textes : vibrent légèrement avec les basses (voir Vibe)
    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        g.fillAll (label.findColour (juce::Label::backgroundColourId));
        if (! label.isBeingEdited())
        {
            const float alpha = label.isEnabled() ? 1.0f : 0.5f;
            g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (alpha));
            g.setFont (getLabelFont (label));
            auto textArea = getLabelBorderSize (label).subtractedFrom (label.getLocalBounds()).toFloat() + Vibe::offsetFor (&label);
            g.drawFittedText (label.getText(), textArea.toNearestInt(), label.getJustificationType(),
                              juce::jmax (1, (int) ((float) textArea.getHeight() / g.getCurrentFont().getHeight())), label.getMinimumHorizontalScale());
            g.setColour (label.findColour (juce::Label::outlineColourId).withMultipliedAlpha (alpha));
        }
        else if (label.isEnabled())
            g.setColour (label.findColour (juce::Label::outlineColourId));
        g.drawRect (label.getLocalBounds());
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        if (design::on()) { drawButtonTextD (g, button); return; }
        const auto font = getTextButtonFont (button, button.getHeight());
        g.setFont (font);
        auto textCol = button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId)
                         .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f);
        if (ui::level >= 1 && button.getProperties().contains ("tab"))
        {
            const bool on = button.getToggleState();
            if (ui::v1())   // onglet actif plein : texte foncé sur la couleur de la page
                textCol = on ? (Palette::light ? juce::Colours::white : Palette::bg) : Palette::text.withAlpha (button.isOver() ? 0.95f : 0.72f);
            else
                textCol = on ? Palette::text : Palette::text.withAlpha (button.isOver() ? 0.85f : 0.6f);
            if (ui::sidebar())
            {
                // V2 : icône de la page + nom, alignés à gauche
                auto row = button.getLocalBounds().toFloat().reduced (14.0f, 0.0f);
                const auto accent = button.findColour (juce::TextButton::buttonOnColourId);
                drawTabIcon (g, (int) button.getProperties()["tabIndex"], row.removeFromLeft (18.0f).withSizeKeepingCentre (18.0f, 18.0f), on ? accent : textCol);
                row.removeFromLeft (10.0f);
                g.setColour (textCol);
                g.setFont (uiFont (14.5f, on ? juce::Font::bold : juce::Font::plain));
                g.drawFittedText (button.getButtonText(), row.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
                return;
            }
            if (ui::flat())
            {
                // V3 : icône de la page + nom, centrés dans l onglet (les onglets prennent toute la barre)
                const auto accent = button.findColour (juce::TextButton::buttonOnColourId);
                const auto font = uiFont (15.0f, on ? juce::Font::bold : juce::Font::plain);
                const auto txt = button.getButtonText();
                const float tw = (float) juce::GlyphArrangement::getStringWidthInt (font, txt);
                auto row = button.getLocalBounds().toFloat().withTrimmedBottom (2.0f);
                const bool room = row.getWidth() > tw + 30.0f;
                const float total = tw + (room ? 23.0f : 0.0f);
                auto inner = row.withSizeKeepingCentre (juce::jmin (row.getWidth(), total), row.getHeight());
                if (room) { drawTabIcon (g, (int) button.getProperties()["tabIndex"], inner.removeFromLeft (16.0f).withSizeKeepingCentre (16.0f, 16.0f), on ? accent : textCol); inner.removeFromLeft (7.0f); }
                g.setColour (textCol);
                g.setFont (font);
                g.drawFittedText (txt, inner.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
                return;
            }
        }
        g.setColour (textCol);
        const int yIndent = juce::jmin (4, button.proportionOfHeight (0.3f));
        const int cornerSize = juce::jmin (button.getHeight(), button.getWidth()) / 2;
        const int fontHeight = juce::roundToInt (font.getHeight() * 0.6f);
        const int leftIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnLeft() ? 4 : 2));
        const int rightIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnRight() ? 4 : 2));
        const int textWidth = button.getWidth() - leftIndent - rightIndent;
        if (textWidth > 0)
        {
            auto off = Vibe::offsetFor (&button) + (button.isDown() ? juce::Point<float> (0.0f, 0.5f) : juce::Point<float>());
            const auto area = juce::Rectangle<int> (leftIndent, yIndent, textWidth, button.getHeight() - yIndent * 2).translated (juce::roundToInt (off.x), juce::roundToInt (off.y));
            const auto text = button.getButtonText();
            if (text.isNotEmpty() && icons::isIcon (text[0]))
            {
                // symbole dessiné en vectoriel (roue, ciseaux, étoile…) au lieu d'un emoji
                const auto rest = text.substring (1).trimStart();
                const float isz = juce::jmin ((float) area.getHeight(), font.getHeight() * 1.15f);
                const float tw = rest.isEmpty() ? 0.0f : (float) juce::GlyphArrangement::getStringWidthInt (font, rest);
                const float gap = rest.isEmpty() ? 0.0f : isz * 0.4f;
                const float total = juce::jmin ((float) area.getWidth(), isz + gap + tw);
                auto row = area.toFloat().withSizeKeepingCentre (total, (float) area.getHeight());
                icons::draw (g, text[0], row.removeFromLeft (isz).withSizeKeepingCentre (isz, isz), textCol);
                g.setColour (textCol);
                if (rest.isNotEmpty()) { row.removeFromLeft (gap); g.drawFittedText (rest, row.toNearestInt(), juce::Justification::centredLeft, 1); }
                return;
            }
            g.drawFittedText (text, area, juce::Justification::centred, 2);
        }
    }

    // menus (clic droit, listes) dans le style du plugin : carte arrondie aux couleurs du thème,
    // plus de liste « Windows » grise
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        if (design::on()) { drawPopupBgD (g, w, h); return; }
        const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setGradientFill (juce::ColourGradient (Palette::panel2, 0, 0, Palette::panel, 0, (float) h, false));
        dz::fillRR (g, r, 10.0f);
        // liseré de couleur en haut (dégradé du thème)
        juce::ColourGradient top (Palette::blue, r.getX(), 0, Palette::pink, r.getRight(), 0, false);
        top.addColour (0.5, Palette::lavender);
        g.saveState();
        juce::Path clip; dz::addRR (clip, r, 10.0f);
        g.reduceClipRegion (clip);
        g.setGradientFill (top);
        g.fillRect (r.withHeight (ui::flat() ? 4.0f : 3.0f));
        if (ui::flat())
        {
            // V3 : un peu de matière — lueur de couleur en haut, petits points en filigrane, ombre intérieure en bas
            g.setGradientFill (juce::ColourGradient (Palette::lavender.withAlpha (0.10f), 0.0f, 0.0f, Palette::lavender.withAlpha (0.0f), 0.0f, 70.0f, false));
            g.fillRect (r.withHeight (70.0f));
            g.setColour (Palette::text.withAlpha (0.025f));
            for (float y = 10.0f; y < r.getBottom(); y += 14.0f)
                for (float x = 10.0f + std::fmod (y, 28.0f) * 0.5f; x < r.getRight(); x += 14.0f)
                    g.fillEllipse (x, y, 2.0f, 2.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), 0.0f, r.getBottom() - 30.0f, juce::Colours::black.withAlpha (Palette::light ? 0.04f : 0.18f), 0.0f, r.getBottom(), false));
            g.fillRect (r.withTrimmedTop (r.getHeight() - 30.0f));
        }
        g.restoreState();
        g.setColour (Palette::text.withAlpha (Palette::light ? 0.16f : 0.12f));
        dz::drawRR (g, r, 10.0f, 1.0f);
    }

    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcut,
                            const juce::Drawable* icon, const juce::Colour* textColour) override
    {
        if (design::on()) { drawPopupItemD (g, area, isSeparator, isActive, isHighlighted, isTicked, hasSubMenu, text, shortcut, icon, textColour); return; }
        if (ui::flat() && ! isSeparator)
        {
            // V3 : élément survolé = pilule colorée avec barre à gauche ; coché = coche dessinée ; texte bien lisible
            auto r = area.reduced (6, 1).toFloat();
            const auto ink = textColour != nullptr ? *textColour : Palette::text;
            if (isHighlighted && isActive)
            {
                g.setGradientFill (juce::ColourGradient (Palette::blue.withAlpha (0.32f), r.getX(), 0, Palette::lavender.withAlpha (0.12f), r.getRight(), 0, false));
                dz::fillRR (g, r, 8.0f);
                g.setColour (Palette::blue);
                dz::fillRR (g, r.getX() + 2.0f, r.getY() + 7.0f, 3.0f, r.getHeight() - 14.0f, 1.5f);
            }
            auto t = area.reduced (16, 0);
            auto box = juce::Rectangle<float> (16.0f, 16.0f).withCentre ({ (float) t.getX() + 7.0f, (float) t.getCentreY() });
            if (isTicked)
            {
                g.setColour (Palette::mint); dz::fillRR (g, box, 4.0f);
                juce::Path ck; ck.startNewSubPath (box.getX() + 4.0f, box.getCentreY()); ck.lineTo (box.getX() + 7.0f, box.getBottom() - 4.0f); ck.lineTo (box.getRight() - 3.5f, box.getY() + 4.0f);
                g.setColour (Palette::bg); g.strokePath (ck, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            else
            {
                g.setColour ((isHighlighted && isActive ? Palette::blue : Palette::text.withAlpha (0.18f)));
                g.fillEllipse (box.withSizeKeepingCentre (6.0f, 6.0f));
            }
            t.removeFromLeft (24);
            if (icon != nullptr)
            {
                auto ia = t.removeFromLeft (t.getHeight() * 3 / 2 + 6).reduced (0, 3).toFloat();
                icon->drawWithin (g, ia.withTrimmedRight (6.0f), juce::RectanglePlacement::centred, 1.0f);
            }
            if (hasSubMenu)
            {
                auto a = t.removeFromRight (16).toFloat();
                juce::Path p; p.startNewSubPath (a.getX() + 4, a.getCentreY() - 4.0f); p.lineTo (a.getX() + 8.0f, a.getCentreY()); p.lineTo (a.getX() + 4, a.getCentreY() + 4.0f);
                g.setColour (isHighlighted ? Palette::text : Palette::blue);
                g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            if (shortcut.isNotEmpty()) { g.setColour (Palette::dim); g.setFont (uiFont (13.0f)); g.drawText (shortcut, t, juce::Justification::centredRight); }
            g.setColour (isActive ? (isHighlighted || isTicked ? ink : ink.withAlpha (0.88f)) : Palette::dim.withAlpha (0.5f));
            g.setFont (uiFont (14.5f, isTicked ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText (text, t, juce::Justification::centredLeft, 1, 0.8f);
            return;
        }
        if (isSeparator)
        {
            if (ui::flat())   // séparateur en pointillés
            {
                g.setColour (Palette::text.withAlpha (0.14f));
                for (int x = area.getX() + 16; x < area.getRight() - 16; x += 6) g.fillRect (x, area.getCentreY(), 3, 1);
                return;
            }
            g.setColour (Palette::line.withAlpha (0.8f));
            g.fillRect (area.reduced (12, 0).withSizeKeepingCentre (area.getWidth() - 24, 1));
            return;
        }
        auto r = area.reduced (5, 1).toFloat();
        if (isHighlighted && isActive)
        {
            g.setGradientFill (juce::ColourGradient (Palette::blue.withAlpha (0.34f), r.getX(), 0, Palette::blue.withAlpha (0.10f), r.getRight(), 0, false));
            dz::fillRR (g, r, 7.0f);
        }
        auto t = area.reduced (14, 0);
        // pastille à gauche : cochée = pleine, survolée = contour
        auto dot = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ (float) t.getX() + 4.0f, (float) t.getCentreY() });
        if (isTicked) { g.setColour (Palette::mint); g.fillEllipse (dot); }
        else if (isHighlighted && isActive) { g.setColour (Palette::blue.withAlpha (0.8f)); g.drawEllipse (dot.reduced (1.0f), 1.3f); }
        t.removeFromLeft (16);
        if (icon != nullptr)   // aperçu (thème, skin de Kick…) avant le nom
        {
            auto ia = t.removeFromLeft (t.getHeight() * 3 / 2 + 6).reduced (0, 2).toFloat();
            icon->drawWithin (g, ia.withTrimmedRight (6.0f), juce::RectanglePlacement::centred, 1.0f);
        }
        auto ink = textColour != nullptr ? *textColour : Palette::text;
        g.setColour (isActive ? (isHighlighted ? ink : ink.withAlpha (0.86f)) : Palette::dim.withAlpha (0.5f));
        g.setFont (getPopupMenuFont());
        if (hasSubMenu)
        {
            auto a = t.removeFromRight (14).toFloat();
            juce::Path p; p.startNewSubPath (a.getX() + 4, a.getCentreY() - 3.5f); p.lineTo (a.getX() + 7.5f, a.getCentreY()); p.lineTo (a.getX() + 4, a.getCentreY() + 3.5f);
            g.setColour (isHighlighted ? Palette::blue : Palette::dim);
            g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (isActive ? (isHighlighted ? ink : ink.withAlpha (0.86f)) : Palette::dim.withAlpha (0.5f));
        }
        if (shortcut.isNotEmpty()) { g.setColour (Palette::dim); g.drawText (shortcut, t, juce::Justification::centredRight); g.setColour (ink); }
        g.drawFittedText (text, t, juce::Justification::centredLeft, 1);
    }

    void getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int standardMenuItemHeight, int& idealWidth, int& idealHeight) override
    {
        juce::LookAndFeel_V4::getIdealPopupMenuItemSize (text, isSeparator, standardMenuItemHeight, idealWidth, idealHeight);
        if (isSeparator) idealHeight = 9;
        else { idealHeight = juce::jmax (idealHeight, ui::flat() ? 34 : 30); idealWidth += 70; }   // place pour un aperçu éventuel
    }

    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) override
    {
        if (design::on()) { g.setColour (Palette::dim); g.setFont (uiFont (13.0f, juce::Font::bold)); g.drawFittedText (name, area.reduced (14, 0), juce::Justification::bottomLeft, 1); return; }
        // titre de rubrique : petites capitales de couleur + filet qui file jusqu au bord
        g.setColour (Palette::blue);
        g.setFont (uiFont (ui::flat() ? 12.5f : 11.5f, juce::Font::bold).withExtraKerningFactor (0.08f));
        const auto txt = name.toUpperCase();
        auto a = area.reduced (16, 0);
        g.drawFittedText (txt, a, juce::Justification::bottomLeft, 1);
        if (ui::flat())
        {
            const int tw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), txt) + 10;
            g.setGradientFill (juce::ColourGradient (Palette::blue.withAlpha (0.5f), (float) a.getX() + tw, 0.0f, Palette::blue.withAlpha (0.0f), (float) a.getRight(), 0.0f, false));
            g.fillRect ((float) a.getX() + tw, (float) a.getBottom() - 8.0f, (float) juce::jmax (0, a.getWidth() - tw), 1.0f);
        }
    }

    int getPopupMenuBorderSize() override { return 6; }

    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                        int thumbStart, int thumbSize, bool over, bool) override
    {
        auto thumb = vertical ? juce::Rectangle<int> (x, thumbStart, w, thumbSize) : juce::Rectangle<int> (thumbStart, y, thumbSize, h);
        g.setColour (Palette::text.withAlpha (over ? 0.35f : 0.18f));
        dz::fillRR (g, thumb.toFloat().reduced (2.0f), 3.0f);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        g.setColour (Palette::panel2);
        dz::fillRR (g, 0, 0, (float) w, (float) h, 6.0f);
        g.setColour (Palette::line);
        dz::drawRR (g, 0.5f, 0.5f, (float) w - 1, (float) h - 1, 6.0f, 1.0f);
        g.setColour (Palette::text);
        g.setFont (uiFont (13.5f));
        g.drawFittedText (text, juce::Rectangle<int> (8, 4, w - 16, h - 8), juce::Justification::centredLeft, 6);
    }

    juce::Rectangle<int> getTooltipBounds (const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent) override
    {
        const int w = juce::jmin (420, 24 + (int) (tip.length() * 7.2f));
        const int lines = juce::jmax (1, (int) std::ceil (tip.length() * 7.2f / 400.0f)) + tip.retainCharacters ("\n").length();
        const int h = 14 + lines * 19;
        return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                                     pos.y > parent.getCentreY() ? pos.y - (h + 12) : pos.y + 18, w, h).constrainedWithin (parent);
    }
};

// Titre de section : sans le sous-titre (après « · ») et, en interface optimisée, en casse normale
// minuscules qui gèrent aussi les accents et le cyrillique (towlower de Windows ne touche qu'à l'ASCII : « TONALITÉ » donnait « TonalitÉ »)
inline juce::String lowerAll (const juce::String& s)
{
    juce::String out;
    out.preallocateBytes (s.getNumBytesAsUTF8() + 8);
    for (auto c : s)
    {
        if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x410 && c <= 0x42F)) c += 0x20;   // À..Þ, А..Я
        else if (c >= 0x400 && c <= 0x40F) c += 0x50;                                         // Ѐ..Џ (Ё…)
        else if (c == 0x152 || c == 0x178) c = c == 0x152 ? 0x153 : 0xFF;                      // Œ, Ÿ
        else c = juce::CharacterFunctions::toLowerCase (c);
        out += juce::String::charToString (c);
    }
    return out;
}

inline juce::String headTitle (const juce::String& title)
{
    juce::String t1 = title;
    if (ui::level >= 1)
    {
        const int dot = t1.indexOf (juce::String::fromUTF8 (" \xc2\xb7 "));
        if (dot > 0) t1 = t1.substring (0, dot).trimEnd();
        if ((ui::sidebar() || design::on()) && t1 == t1.toUpperCase())
            t1 = t1.substring (0, 1) + lowerAll (t1.substring (1));
        if (ui::sidebar() || design::on())   // noms propres et sigles gardés (Variant, MIDI, VST, FL…)
        {
            juce::StringArray w; w.addTokens (t1, " ", "");
            for (auto& x : w)
            {
                const auto u = x.toUpperCase();
                if (u == "VARIANT") x = "Variant";
                else if (u == "MIDI" || u == "VST" || u == "FL" || u == "LFO" || u == "EQ" || u == "WAV" || u == "BPM" || u == "ADSR") x = u;
            }
            t1 = w.joinIntoString (" ");
        }
    }
    return t1;
}
inline juce::Font headFont()
{
    if (design::paper()) return juce::Font (juce::FontOptions ("Franklin Gothic Medium", 18.0f, juce::Font::plain));
    if (design::orbit()) return uiFont (16.0f, juce::Font::bold);
    if (design::on()) return uiFont (15.0f, juce::Font::bold);
    if (ui::flat()) return uiFont (12.5f, juce::Font::bold).withExtraKerningFactor (0.10f);
    return ui::level >= 2 ? uiFont (14.0f, juce::Font::bold) : uiFont (12.5f, juce::Font::bold).withExtraKerningFactor (0.08f);
}

// Carte arrondie avec ombre douce, un titre et un point de couleur
inline void drawCard (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, juce::Colour accent)
{
    const auto rf = r.toFloat();
    if (design::on())
    {
        if (r.isEmpty()) return;
        juce::ignoreUnused (accent);
        if (design::orbit())
        {
            // D : carte pleine, bien arrondie, un filet discret (pas de verre ni de dégradé)
            const float rr = 14.0f;
            g.setColour (Palette::panel);
            g.fillRoundedRectangle (rf, rr);
            g.setColour (Palette::line.withAlpha (0.7f));
            g.drawRoundedRectangle (rf.reduced (0.5f), rr, 1.0f);
        }
        else if (design::paper())
        {
            // mise en page « journal » : un fond blanc, un filet d'encre en haut, le titre dessous (pas de boîte)
            g.setColour (Palette::panel);
            g.fillRect (rf);
            g.setColour (Palette::text);
            g.fillRect (rf.withHeight (2.0f));
        }
        else
        {
            g.setColour (Palette::panel);
            g.fillRoundedRectangle (rf, design::radius (4.0f));
            if (design::console()) { g.setColour (Palette::line); g.drawRoundedRectangle (rf.reduced (0.5f), design::radius (4.0f), 1.0f); }
        }
        if (title.isEmpty()) return;
        auto t = r.reduced (design::orbit() ? 18 : 14, 8).removeFromTop (design::paper() || design::orbit() ? 24 : 20);
        g.setColour (design::studio() ? Palette::text.withAlpha (0.62f) : Palette::text);
        g.setFont (headFont());
        g.drawText (headTitle (title), t, juce::Justification::centredLeft, true);
        return;
    }
    if (ui::flat())
    {
        // V3 : panneau plat (pas de contour ni d'ombre), titre en petites capitales de la couleur de la section
        g.setColour (Palette::panel.withAlpha (0.9f));   // très léger voile : le fond animé se devine derrière
        dz::fillRR (g, rf, 6.0f);
        if (title.isEmpty()) return;
        auto t = r.reduced (12, 8).removeFromTop (18);
        g.setColour (accent.interpolatedWith (Palette::text, 0.15f));
        g.setFont (headFont());
        g.drawText (headTitle (title).toUpperCase(), t, juce::Justification::centredLeft, true);
        return;
    }
    const float rad = ui::level >= 2 ? 10.0f : 14.0f;
    juce::Path p;
    dz::addRR (p, rf, rad);
    if (ui::level < 2)   // interface optimisée : cartes plates (plus d'ombre), moins de bruit visuel
        juce::DropShadow (juce::Colours::black.withAlpha (Palette::light ? 0.06f : 0.30f), 14, { 0, 4 }).drawForPath (g, p);
    g.setColour (Palette::panel);
    g.fillPath (p);
    g.setColour (Palette::line.withAlpha (ui::level >= 2 ? 0.6f : 0.8f));
    g.strokePath (p, juce::PathStrokeType (1.0f));

    if (title.isEmpty()) return;
    // titre seul : le sous-titre (après « · ») est retiré, l'explication reste dans les infobulles
    const juce::String t1 = headTitle (title);
    auto t = r.reduced (16, 10).removeFromTop (20);
    g.setColour (accent);
    if (ui::level >= 2) g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ (float) t.getX() + 3.0f, (float) t.getCentreY() }));
    else dz::fillRR (g, juce::Rectangle<float> (4.0f, 14.0f).withCentre ({ (float) t.getX() + 2.0f, (float) t.getCentreY() }), 2.0f);
    g.setColour (Palette::text.withAlpha (ui::level >= 2 ? 0.88f : (ui::v1() ? 0.85f : 0.65f)));   // V1 : titres plus contrastés
    g.setFont (ui::level >= 2 ? uiFont (14.0f, juce::Font::bold) : uiFont (12.5f, juce::Font::bold).withExtraKerningFactor (0.08f));
    g.drawText (t1, t.withTrimmedLeft (12).toFloat() + Vibe::offsetFor (nullptr, (float) (r.getX() + r.getY() * 3) * 0.1f), juce::Justification::centredLeft, true);
}


// Les menus (clic droit, listes) s'ouvrent dans leur propre fenêtre : sans ça ils prennent le style Windows/JUCE par défaut.
// Un seul style partagé par toutes les fenêtres du plugin, installé comme style par défaut tant qu'une fenêtre est ouverte.
struct GlobalLookAndFeel
{
    GlobalLookAndFeel() { juce::LookAndFeel::setDefaultLookAndFeel (&lnf); }
    ~GlobalLookAndFeel() { juce::LookAndFeel::setDefaultLookAndFeel (nullptr); }
    VariantLookAndFeel lnf;
};
