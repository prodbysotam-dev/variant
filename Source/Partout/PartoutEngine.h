#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <complex>
#include <atomic>

// Variant Partout : écoute ton mix comme sur un téléphone, dans une voiture, en club, en concert…
// Chaque lieu = un « appareil » (bande passante, résonances, saturation, limiteur, stéréo)
// + une pièce (réflexions et réverbération qui augmentent avec la distance) + un bruit de fond du lieu.
namespace partout
{
    enum Place { Studio = 0, Phone, Earbuds, Laptop, Speaker, TV, Car, Living, Club, Concert, NumPlaces };

    struct Peak { float f, gainDb, q; };
    struct Profile
    {
        const char* name;
        const char* tip;          // conseil de mix pour ce lieu
        float hp; int hpOrder;    // coupe-bas (Hz), 1 ou 2 étages de 12 dB
        float lp;                 // coupe-haut (Hz)
        std::array<Peak, 4> peaks;
        float width;              // 0 = mono, 1 = stéréo d'origine
        float drive;              // saturation de l'appareil à fond
        float limitDb;            // seuil du limiteur interne (appareils à DSP), 0 = aucun
        float roomSize, roomDamp, roomBase;   // réverbération du lieu
        float distMin, distMax;   // distance en mètres (potard 0..1)
        int ambience;             // 0 aucun, 1 pièce calme, 2 route, 3 foule, 4 rue
        float ambienceDb;         // niveau du bruit de fond à 100 %
        float defaultPos;         // place d'écoute par défaut (-1 gauche … 1 droite)
    };

    inline const std::array<Profile, NumPlaces>& profiles()
    {
        static const std::array<Profile, NumPlaces> p { {
            { "Studio", "Ton écoute de référence : le son tel qu'il sort de ton mix.",
              10.0f, 1, 22000.0f, { { { 1000, 0, 1 }, { 1000, 0, 1 }, { 1000, 0, 1 }, { 1000, 0, 1 } } }, 1.0f, 0.0f, 0.0f, 0.15f, 0.6f, 0.0f, 1.0f, 3.0f, 1, -70.0f, 0.0f },
            { "Téléphone", "Plus de basses sous 700 Hz : si ta basse disparaît, ajoute des harmoniques (saturation) pour qu'on la devine. Vérifie que la voix et le kick passent encore.",
              720.0f, 2, 9500.0f, { { { 1250, 4.0f, 1.4f }, { 2700, 6.0f, 1.2f }, { 5200, -4.0f, 1.0f }, { 900, 2.0f, 2.0f } } }, 0.0f, 0.55f, -10.0f, 0.12f, 0.5f, 0.06f, 0.15f, 2.0f, 4, -42.0f, 0.0f },
            { "Écouteurs", "Petits écouteurs : basses courtes, aigus un peu agressifs. Écoute si les sifflantes et les hi-hats piquent.",
              55.0f, 1, 16000.0f, { { { 110, 3.0f, 0.9f }, { 450, -2.5f, 1.0f }, { 3200, 3.0f, 1.5f }, { 7000, 4.5f, 2.0f } } }, 1.0f, 0.15f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.1f, 4, -48.0f, 0.0f },
            { "Ordinateur", "Haut-parleurs d'ordinateur : pas de basses, stéréo presque nulle, médiums en avant. Le kick doit rester lisible grâce à son attaque.",
              320.0f, 2, 15000.0f, { { { 520, 3.0f, 2.2f }, { 1100, 2.5f, 1.6f }, { 3200, 4.0f, 1.3f }, { 8500, -3.0f, 1.0f } } }, 0.25f, 0.35f, -8.0f, 0.18f, 0.55f, 0.08f, 0.4f, 1.5f, 1, -56.0f, 0.0f },
            { "Enceinte Bluetooth", "Enceinte portable : grosse bosse vers 100 Hz et un limiteur qui pompe quand la basse est forte. Si tout le mix respire avec le kick, calme le bas.",
              70.0f, 2, 15500.0f, { { { 105, 6.0f, 1.1f }, { 300, -2.0f, 1.0f }, { 2600, 2.0f, 1.2f }, { 9000, -3.0f, 0.8f } } }, 0.0f, 0.3f, -14.0f, 0.3f, 0.55f, 0.12f, 0.5f, 5.0f, 1, -54.0f, 0.0f },
            { "Télé", "Télé : petits haut-parleurs tournés vers le bas, voix au centre très présente. Les basses partent, le reste doit tenir.",
              160.0f, 2, 12500.0f, { { { 240, 2.0f, 1.2f }, { 2800, 4.0f, 1.0f }, { 6000, -3.0f, 1.0f }, { 600, -2.0f, 1.0f } } }, 0.35f, 0.15f, -10.0f, 0.35f, 0.6f, 0.12f, 1.5f, 4.5f, 1, -52.0f, 0.0f },
            { "Voiture", "Voiture : l'habitacle gonfle les basses (souvent trop) et creuse vers 200 Hz, tu es plus près de l'enceinte gauche, et la route couvre les détails. Ton 808 ne doit pas tout écraser.",
              32.0f, 1, 13000.0f, { { { 55, 7.0f, 0.8f }, { 190, -4.5f, 1.3f }, { 2400, 2.5f, 1.0f }, { 8000, -4.0f, 0.8f } } }, 1.0f, 0.12f, 0.0f, 0.12f, 0.3f, 0.10f, 0.4f, 1.6f, 2, -36.0f, -0.65f },
            { "Salon", "Chaîne hi-fi dans un salon : la pièce ajoute des bosses dans les basses et un peu de réverbération. Le mix doit rester clair de loin.",
              35.0f, 1, 18000.0f, { { { 70, 3.5f, 2.0f }, { 140, -3.0f, 2.5f }, { 4000, -1.0f, 1.0f }, { 1000, 0.0f, 1.0f } } }, 0.85f, 0.05f, 0.0f, 0.45f, 0.5f, 0.15f, 1.0f, 6.0f, 1, -54.0f, 0.0f },
            { "Club", "Club : gros système de basses, salle qui résonne, son très fort. Le sub doit être propre et le kick doit couper à travers.",
              28.0f, 1, 16000.0f, { { { 52, 6.5f, 0.9f }, { 300, -2.0f, 0.9f }, { 2500, 2.0f, 1.0f }, { 11000, -3.0f, 0.7f } } }, 0.6f, 0.2f, -6.0f, 0.72f, 0.55f, 0.22f, 2.0f, 30.0f, 3, -32.0f, 0.0f },
            { "Concert", "Concert : grosse sono, salle immense, son qui arrive en retard et se mélange à la réverbération plus tu es loin. Les éléments trop proches en fréquence se confondent.",
              30.0f, 1, 15000.0f, { { { 60, 5.0f, 0.8f }, { 250, -1.5f, 0.8f }, { 3000, 3.0f, 0.9f }, { 12000, -4.0f, 0.7f } } }, 0.7f, 0.15f, -4.0f, 0.92f, 0.45f, 0.25f, 5.0f, 120.0f, 3, -30.0f, 0.0f },
        } };
        return p;
    }

    // filtre RBJ
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float z1[2] {}, z2[2] {};
        void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.0f; }
        void identity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
        float run (float x, int c) { const float y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return y; }
        void set (double B0, double B1, double B2, double A0, double A1, double A2)
        { b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0); }
        void lowpass (double sr, double f, double q)
        {
            f = juce::jlimit (10.0, sr * 0.45, f);
            const double w = juce::MathConstants<double>::twoPi * f / sr, cs = std::cos (w), al = std::sin (w) / (2.0 * q);
            set ((1 - cs) / 2, 1 - cs, (1 - cs) / 2, 1 + al, -2 * cs, 1 - al);
        }
        void highpass (double sr, double f, double q)
        {
            f = juce::jlimit (5.0, sr * 0.45, f);
            const double w = juce::MathConstants<double>::twoPi * f / sr, cs = std::cos (w), al = std::sin (w) / (2.0 * q);
            set ((1 + cs) / 2, -(1 + cs), (1 + cs) / 2, 1 + al, -2 * cs, 1 - al);
        }
        void peak (double sr, double f, double q, double db)
        {
            f = juce::jlimit (10.0, sr * 0.45, f);
            const double A = std::pow (10.0, db / 40.0), w = juce::MathConstants<double>::twoPi * f / sr, cs = std::cos (w), al = std::sin (w) / (2.0 * q);
            set (1 + al * A, -2 * cs, 1 - al * A, 1 + al / A, -2 * cs, 1 - al / A);
        }
        // gain (linéaire) à la fréquence f : pour dessiner la courbe de l'appareil
        double magnitude (double sr, double f) const
        {
            const double w = juce::MathConstants<double>::twoPi * f / sr;
            const std::complex<double> z1c = std::polar (1.0, -w), z2c = std::polar (1.0, -2.0 * w);
            return std::abs (((double) b0 + (double) b1 * z1c + (double) b2 * z2c) / (1.0 + (double) a1 * z1c + (double) a2 * z2c));
        }
    };

    struct Settings
    {
        int place = Studio;
        float distance = 0.3f, room = 0.5f, ambience = 0.3f, loud = 0.5f, pos = 0.0f;
        bool compare = false, match = true;
        float outDb = 0.0f;
    };

    class Engine
    {
    public:
        static constexpr int numBands = 7;   // 2 coupe-bas + coupe-haut + 4 résonances

        void prepare (double rate, int maxBlock)
        {
            sr = rate;
            dryBuf.setSize (2, juce::jmax (1, maxBlock));
            reverb.setSampleRate (rate);
            const int maxDelay = (int) (rate * 0.12) + 8;
            for (auto& d : early) { d.assign ((size_t) maxDelay, 0.0f); }
            ewrite = 0;
            const int maxDist = (int) (rate * 0.02) + 8;
            for (auto& d : posDelay) d.assign ((size_t) maxDist, 0.0f);
            pwrite = 0;
            lastPlace = -1;
            crowdReady = false;
            reset();
        }

        void reset()
        {
            for (auto& b : bands) b.reset();
            air.reset(); ambLp.reset(); ambHp.reset();
            for (auto& b : crowd) b.reset();
            reverb.reset();
            for (auto& d : early) std::fill (d.begin(), d.end(), 0.0f);
            for (auto& d : posDelay) std::fill (d.begin(), d.end(), 0.0f);
            limEnv = 0.0f; inPow = outPow = 1.0e-6f; matchGain = 1.0f; cmp = 0.0f;
            pink = {}; brown = 0.0f;
            for (auto& a : crowdAm) a = 0.5f;
        }

        // courbe de l'appareil en dB (pour l'affichage), sur la fréquence f
        double responseDb (const Settings& s, double f) const
        {
            std::array<Biquad, numBands> b;
            design (b, profiles()[(size_t) juce::jlimit (0, NumPlaces - 1, s.place)], 48000.0);
            double m = 1.0;
            for (auto& q : b) m *= q.magnitude (48000.0, f);
            return juce::Decibels::gainToDecibels ((float) m, -60.0f);
        }

        float meter() const { return level.load(); }

        void process (juce::AudioBuffer<float>& buf, const Settings& s)
        {
            const int n = buf.getNumSamples();
            if (n <= 0 || buf.getNumChannels() < 1) return;
            float* L = buf.getWritePointer (0);
            float* R = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : L;
            const auto& pr = profiles()[(size_t) juce::jlimit (0, NumPlaces - 1, s.place)];

            if (s.place != lastPlace)
            {
                design (bands, pr, sr);
                juce::Reverb::Parameters rp;
                rp.roomSize = pr.roomSize; rp.damping = pr.roomDamp; rp.width = 1.0f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f;
                reverb.setParameters (rp);
                if (lastPlace >= 0) { reverb.reset(); for (auto& b : bands) b.reset(); }
                lastPlace = s.place;
            }

            // distance en mètres, absorption de l'air, part de réverbération
            const float meters = pr.distMin + (pr.distMax - pr.distMin) * s.distance * s.distance;
            air.lowpass (sr, juce::jlimit (2500.0, 20000.0, 20000.0 / (1.0 + meters * 0.025)), 0.6);
            const float critical = juce::jmax (0.3f, pr.distMin + (pr.distMax - pr.distMin) * 0.15f);
            const bool noRoom = s.place == Studio || s.place == Earbuds;   // référence et écouteurs : pas de pièce
            const float direct = noRoom ? 1.0f : 1.0f / (1.0f + meters / critical);
            const float roomAmt = s.room * 2.0f;   // 50 % = le lieu tel quel
            const float wet = noRoom ? 0.0f : juce::jlimit (0.0f, 1.2f, (pr.roomBase + 0.35f * (1.0f - direct)) * roomAmt);
            const float drive = pr.drive * (0.2f + 1.6f * s.loud);
            const float driveGain = 1.0f + drive * 6.0f;
            const float limThr = pr.limitDb < 0.0f ? juce::Decibels::decibelsToGain (pr.limitDb + (0.5f - s.loud) * 8.0f) : 100.0f;
            const float limAtk = 1.0f - std::exp (-1.0f / (float) (sr * 0.004)), limRel = 1.0f - std::exp (-1.0f / (float) (sr * 0.25));
            const float pw = 1.0f - std::exp (-1.0f / (float) (sr * 1.5));   // mesure de volume lente (volume égal)

            // place d'écoute : plus près d'une enceinte = elle arrive plus tôt et plus fort
            const float pos = juce::jlimit (-1.0f, 1.0f, pr.defaultPos + s.pos);
            const float gL = 1.0f - juce::jmax (0.0f, pos) * 0.35f, gR = 1.0f + juce::jmin (0.0f, pos) * 0.35f;
            const int dL = (int) (juce::jmax (0.0f, pos) * sr * 0.0012), dR = (int) (juce::jmax (0.0f, -pos) * sr * 0.0012);

            // réflexions précoces (taille de la pièce)
            const float roomMs = 3.0f + pr.roomSize * 40.0f + meters * 0.15f;
            const int taps[4] = { (int) (sr * roomMs * 0.00031), (int) (sr * roomMs * 0.00047), (int) (sr * roomMs * 0.00073), (int) (sr * roomMs * 0.00101) };
            const float tapG[4] = { 0.55f, -0.42f, 0.33f, -0.26f };
            const int esz = (int) early[0].size(), psz = (int) posDelay[0].size();

            const float ambGain = s.ambience <= 0.001f ? 0.0f : juce::Decibels::decibelsToGain (pr.ambienceDb) * s.ambience * 2.0f;
            ambLp.lowpass (sr, pr.ambience == 2 ? 260.0 : (pr.ambience == 3 ? 2600.0 : 3500.0), 0.7);
            ambHp.highpass (sr, pr.ambience == 2 ? 25.0 : (pr.ambience == 3 ? 220.0 : 120.0), 0.7);
            if (pr.ambience == 3 && ! crowdReady) { const double fs[4] = { 350, 700, 1300, 2300 }; for (int k = 0; k < 4; ++k) crowd[k].peak (sr, fs[k], 2.0, 9.0); crowdReady = true; }

            dryBuf.setSize (2, n, false, false, true);
            dryBuf.copyFrom (0, 0, L, n);
            dryBuf.copyFrom (1, 0, R, n);

            float peakOut = 0.0f;
            const float cmpStep = 1.0f / (float) (sr * 0.03);
            for (int i = 0; i < n; ++i)
            {
                const float inL = L[i], inR = R[i];
                inPow += pw * (0.5f * (inL * inL + inR * inR) - inPow);

                // 1) stéréo de l'appareil
                const float mid = 0.5f * (inL + inR), side = 0.5f * (inL - inR) * pr.width;
                float x[2] = { mid + side, mid - side };

                // 2) haut-parleur : bande passante + résonances + saturation
                for (int c = 0; c < 2; ++c)
                {
                    float v = x[c];
                    for (auto& b : bands) v = b.run (v, c);
                    if (drive > 0.001f) v = std::tanh (v * driveGain) / std::tanh (driveGain);
                    x[c] = v;
                }
                // 3) limiteur de l'appareil (enceinte Bluetooth, téléphone… : le son « pompe »)
                {
                    const float lv = juce::jmax (std::abs (x[0]), std::abs (x[1]));
                    limEnv += (lv > limEnv ? limAtk : limRel) * (lv - limEnv);
                    if (limEnv > limThr) { const float gr = limThr / limEnv; x[0] *= gr; x[1] *= gr; }
                }
                // 4) place d'écoute
                posDelay[0][(size_t) pwrite] = x[0]; posDelay[1][(size_t) pwrite] = x[1];
                float yL = posDelay[0][(size_t) ((pwrite - dL + psz) % psz)] * gL;
                float yR = posDelay[1][(size_t) ((pwrite - dR + psz) % psz)] * gR;
                pwrite = (pwrite + 1) % psz;

                // 5) pièce : réflexions + réverbération, plus présentes avec la distance
                early[0][(size_t) ewrite] = yL; early[1][(size_t) ewrite] = yR;
                float eL = 0.0f, eR = 0.0f;
                for (int k = 0; k < 4; ++k)
                {
                    eL += tapG[k] * early[(size_t) (k & 1)][(size_t) ((ewrite - taps[k] + esz) % esz)];
                    eR += tapG[k] * early[(size_t) (1 - (k & 1))][(size_t) ((ewrite - taps[(k + 1) & 3] + esz) % esz)];
                }
                ewrite = (ewrite + 1) % esz;
                float rv[2] = { yL * 0.3f + eL * 0.4f, yR * 0.3f + eR * 0.4f };
                reverb.processStereo (&rv[0], &rv[1], 1);
                float oL = yL * direct + (eL * 0.5f + rv[0]) * wet;
                float oR = yR * direct + (eR * 0.5f + rv[1]) * wet;
                oL = air.run (oL, 0); oR = air.run (oR, 1);

                // 6) volume égal : on garde le même volume que l'original pour comparer honnêtement
                outPow += pw * (0.5f * (oL * oL + oR * oR) - outPow);
                if (s.match) { const float want = juce::jlimit (0.1f, 4.0f, std::sqrt ((inPow + 1.0e-9f) / (outPow + 1.0e-9f))); matchGain += 0.0005f * (want - matchGain); }
                else matchGain += 0.001f * (1.0f - matchGain);
                oL *= matchGain; oR *= matchGain;

                // 7) bruit de fond du lieu
                if (ambGain > 0.0f)
                {
                    const float w = rnd();
                    float nz;
                    if (pr.ambience == 2) { brown = brown * 0.996f + w * 0.06f; nz = brown * 2.2f + 0.05f * w; }   // route : grondement grave
                    else
                    {
                        pink[0] = 0.99765f * pink[0] + w * 0.0990460f; pink[1] = 0.96300f * pink[1] + w * 0.2965164f; pink[2] = 0.57000f * pink[2] + w * 1.0526913f;
                        nz = (pink[0] + pink[1] + pink[2] + w * 0.1848f) * 0.25f;
                        if (pr.ambience == 3)   // foule : plusieurs « voix » qui montent et descendent
                        {
                            float sum = 0.0f;
                            for (int k = 0; k < 4; ++k)
                            {
                                if (rnd01() < 0.0004f) crowdTarget[k] = rnd01();
                                crowdAm[k] += 0.0002f * (crowdTarget[k] - crowdAm[k]);
                                sum += crowd[k].run (nz, 0) * crowdAm[k];
                            }
                            nz = sum * 0.6f;
                        }
                    }
                    nz = ambHp.run (ambLp.run (nz, 0), 0) * ambGain;
                    const float spread = rnd() * 0.3f;
                    oL += nz * (1.0f + spread); oR += nz * (1.0f - spread);
                }

                // 8) A/B : original (fondu court pour ne pas claquer)
                cmp += (s.compare ? cmpStep : -cmpStep);
                cmp = juce::jlimit (0.0f, 1.0f, cmp);
                oL = oL + (inL - oL) * cmp;
                oR = oR + (inR - oR) * cmp;

                // sécurité : jamais au-dessus de 0 dB (protège les oreilles pendant qu on change de lieu)
                if (std::abs (oL) > 0.9f) oL = (oL > 0 ? 1.0f : -1.0f) * (0.9f + 0.1f * std::tanh ((std::abs (oL) - 0.9f) * 10.0f));
                if (std::abs (oR) > 0.9f) oR = (oR > 0 ? 1.0f : -1.0f) * (0.9f + 0.1f * std::tanh ((std::abs (oR) - 0.9f) * 10.0f));
                if (! std::isfinite (oL) || ! std::isfinite (oR)) { oL = oR = 0.0f; reset(); }
                L[i] = oL; if (R != L) R[i] = oR;
                peakOut = juce::jmax (peakOut, std::abs (oL), std::abs (oR));
            }
            const float og = juce::Decibels::decibelsToGain (s.outDb);
            if (std::abs (og - 1.0f) > 1.0e-4f) buf.applyGain (og);
            level.store (juce::jmax (peakOut * og, level.load() * 0.85f));
        }

    private:
        double sr = 44100.0;
        std::array<Biquad, numBands> bands;
        Biquad air, ambLp, ambHp;
        std::array<Biquad, 4> crowd;
        bool crowdReady = false;
        float crowdAm[4] { 0.5f, 0.5f, 0.5f, 0.5f }, crowdTarget[4] { 0.5f, 0.3f, 0.7f, 0.4f };
        juce::Reverb reverb;
        std::array<std::vector<float>, 2> early, posDelay;
        int ewrite = 0, pwrite = 0, lastPlace = -1;
        float limEnv = 0.0f, inPow = 1.0e-6f, outPow = 1.0e-6f, matchGain = 1.0f, cmp = 0.0f;
        std::array<float, 3> pink {};
        float brown = 0.0f;
        juce::AudioBuffer<float> dryBuf;
        std::atomic<float> level { 0.0f };
        juce::uint32 seed = 0x2468ace;
        float rnd() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 8388608.0f - 1.0f; }
        float rnd01() { return 0.5f + 0.5f * rnd(); }

        static void design (std::array<Biquad, numBands>& b, const Profile& pr, double sr)
        {
            b[0].highpass (sr, pr.hp, 0.707);
            if (pr.hpOrder > 1) b[1].highpass (sr, pr.hp, 0.707); else b[1].identity();
            if (pr.lp < 20000.0f) b[2].lowpass (sr, pr.lp, 0.707); else b[2].identity();
            for (int k = 0; k < 4; ++k)
            {
                const auto& pk = pr.peaks[(size_t) k];
                if (std::abs (pk.gainDb) < 0.01f) b[(size_t) (3 + k)].identity();
                else b[(size_t) (3 + k)].peak (sr, pk.f, pk.q, pk.gainDb);
            }
        }
    };
}
