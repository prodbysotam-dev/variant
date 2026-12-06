#pragma once

// Mises à jour de Variant envoyées depuis Variant lui-même (plus besoin d'envoyer un lien à chaque personne).
//
//  - Le créateur publie une version : écran du créateur > Mises à jour (choisit le dossier des plugins compilés ou un .zip).
//    Le paquet est envoyé au serveur des statistiques (Cloudflare) en morceaux d'1 Mo.
//  - À l'ouverture de Variant (5 s après, sans rien bloquer), Variant demande au serveur s'il y a plus récent.
//    Si oui : une petite carte en bas « Variant 3.30 est disponible » [Installer] [Plus tard] [Ignorer cette version].
//  - « Installer » : téléchargement (barre de progression), vérification (taille + empreinte SHA-256), puis copie
//    des plugins à leur place. Le plugin ouvert ne peut pas être remplacé tant que FL Studio l'utilise : sous Windows,
//    l'ancien fichier est renommé (c'est permis) et le nouveau prend sa place ; au prochain lancement de FL, c'est la
//    nouvelle version. Si le dossier des plugins demande les droits administrateur, Windows / macOS les demandent une fois.

#include "Telemetry.h"

namespace updater
{
    inline juce::String platform()
    {
       #if JUCE_WINDOWS
        return "win";
       #else
        return "mac";
       #endif
    }

    // « 3.30.1 » > « 3.29.0 » ?  (>0 : a plus récent que b)
    inline int compare (const juce::String& a, const juce::String& b)
    {
        juce::StringArray x, y;
        x.addTokens (a.trim(), ".", ""); y.addTokens (b.trim(), ".", "");
        for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i)
        {
            const int p = x[i].getIntValue(), q = y[i].getIntValue();
            if (p != q) return p > q ? 1 : -1;
        }
        return 0;
    }

    // SHA-256 (vérifie que le paquet reçu est exactement celui envoyé)
    struct Sha256
    {
        juce::uint32 h[8] { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
        juce::uint8 buf[64] {};
        size_t used = 0;
        juce::uint64 total = 0;

        static juce::uint32 rotr (juce::uint32 v, int n) { return (v >> n) | (v << (32 - n)); }
        void block (const juce::uint8* p)
        {
            static const juce::uint32 k[64] = {
                0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,
                0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
                0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,
                0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
                0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
                0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
            juce::uint32 w[64];
            for (int i = 0; i < 16; ++i) w[i] = (juce::uint32) p[i * 4] << 24 | (juce::uint32) p[i * 4 + 1] << 16 | (juce::uint32) p[i * 4 + 2] << 8 | p[i * 4 + 3];
            for (int i = 16; i < 64; ++i)
            {
                const auto s0 = rotr (w[i - 15], 7) ^ rotr (w[i - 15], 18) ^ (w[i - 15] >> 3);
                const auto s1 = rotr (w[i - 2], 17) ^ rotr (w[i - 2], 19) ^ (w[i - 2] >> 10);
                w[i] = w[i - 16] + s0 + w[i - 7] + s1;
            }
            auto a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
            for (int i = 0; i < 64; ++i)
            {
                const auto t1 = hh + (rotr (e, 6) ^ rotr (e, 11) ^ rotr (e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
                const auto t2 = (rotr (a, 2) ^ rotr (a, 13) ^ rotr (a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
                hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
            }
            h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
        }
        void add (const void* data, size_t n)
        {
            auto* p = static_cast<const juce::uint8*> (data);
            total += n;
            while (n > 0)
            {
                const size_t take = juce::jmin (n, (size_t) 64 - used);
                memcpy (buf + used, p, take);
                used += take; p += take; n -= take;
                if (used == 64) { block (buf); used = 0; }
            }
        }
        juce::String hex()
        {
            const juce::uint64 bits = total * 8;
            const juce::uint8 one = 0x80, zero = 0;
            add (&one, 1);
            while (used != 56) add (&zero, 1);
            juce::uint8 len[8];
            for (int i = 0; i < 8; ++i) len[i] = (juce::uint8) (bits >> (56 - 8 * i));
            add (len, 8);
            juce::String s;
            for (auto v : h) s << juce::String::toHexString ((juce::int64) v).paddedLeft ('0', 8);
            return s.toLowerCase();
        }
        static juce::String ofFile (const juce::File& f)
        {
            Sha256 s;
            juce::FileInputStream in (f);
            if (! in.openedOk()) return {};
            juce::HeapBlock<char> b (1 << 16);
            for (;;) { const int n = in.read (b, 1 << 16); if (n <= 0) break; s.add (b, (size_t) n); }
            return s.hex();
        }
    };

    // les plugins (dossiers .vst3 / .component) d'un dossier, sans descendre dans un plugin
    inline juce::Array<juce::File> findBundles (const juce::File& dir)
    {
        juce::Array<juce::File> out;
        if (dir.hasFileExtension ("vst3;component") && dir.isDirectory()) { out.add (dir); return out; }
        for (const auto& e : juce::RangedDirectoryIterator (dir, false, "*", juce::File::findDirectories))
        {
            const auto f = e.getFile();
            if (f.hasFileExtension ("vst3;component")) out.add (f);
            else out.addArray (findBundles (f));
        }
        return out;
    }

    // le plugin en cours (le dossier .vst3 / .component qui contient ce code), vide en version autonome
    inline juce::File runningBundle()
    {
        juce::File top;
        for (auto p = juce::File::getSpecialLocation (juce::File::currentExecutableFile); p.getParentDirectory() != p; p = p.getParentDirectory())
            if (p.hasFileExtension ("vst3;component")) top = p;
        return top;
    }

    inline bool canWriteIn (const juce::File& dir)
    {
        if (! dir.isDirectory() && ! dir.createDirectory().wasOk()) return false;
        const auto t = dir.getChildFile (".variant-write-test");
        const bool ok = t.replaceWithText ("x");
        t.deleteFile();
        return ok;
    }

    inline juce::File workDir() { return telemetry::dataFile ("update"); }

    inline juce::String humanSize (juce::int64 b)
    {
        return b >= 1024 * 1024 ? juce::String ((double) b / (1024.0 * 1024.0), 1) + " Mo" : juce::String (juce::jmax ((juce::int64) 1, b / 1024)) + " Ko";
    }

    //==========================================================================
    class Manager : private juce::Thread
    {
    public:
        enum Phase { Idle = 0, Checking, UpToDate, Available, Downloading, Installing, Installed, Failed };

        Manager() : juce::Thread ("Variant update") { restore(); }
        ~Manager() override { signalThreadShouldExit(); req.cancel(); stopThread (8000); }

        // à l'ouverture : une fois par session (et jamais dans la version du créateur, sauf test)
        void autoCheck()
        {
            if (telemetry::ownerTools() && telemetry::devEnv ("VARIANT_UPDATE_TEST", {}).isEmpty()) return;
            if (memo().checked) return;
            memo().checked = true;
            begin (Task::check, false);
        }
        void check (bool manualCheck) { begin (Task::check, manualCheck); }
        void install()
        {
            if (telemetry::ownerTools() && telemetry::devEnv ("VARIANT_UPDATE_TEST", {}).isEmpty())
            {
                set (Failed, -1.0f, juce::String::fromUTF8 ("Version créateur : elle ne se remplace pas toute seule (tu y perdrais tes outils). Installe la mise à jour avec ton installeur."));
                return;
            }
            begin (Task::install, true);
        }

        int phase() const { return memo().phase.load(); }
        float progress() const { return memo().progress.load(); }
        bool manual() const { return memo().manual.load(); }
        juce::String message() const { const juce::ScopedLock l (memo().lock); return memo().message; }
        juce::String version() const { const juce::ScopedLock l (memo().lock); return memo().version; }
        juce::String notes() const { const juce::ScopedLock l (memo().lock); return memo().notes; }
        juce::int64 size() const { const juce::ScopedLock l (memo().lock); return memo().size; }
        bool busy() const { return isThreadRunning(); }

        void skipThisVersion() { library::settings().setValue ("updSkip", version()); library::settings().saveIfNeeded(); dismiss(); }
        void dismiss() { memo().dismissed = memo().phase.load(); }
        bool dismissed() const { return memo().dismissed == memo().phase.load(); }

    private:
        enum class Task { check, install };
        Task task = Task::check;
        telemetry::Request req;

        // l'état survit à la fermeture de la fenêtre de Variant (la carte réapparaît telle quelle)
        struct Memo
        {
            juce::CriticalSection lock;
            std::atomic<int> phase { Idle };
            std::atomic<float> progress { -1.0f };
            std::atomic<bool> manual { false };
            juce::String message, version, notes, sha;
            juce::int64 size = 0;
            int parts = 0;
            bool checked = false;
            int dismissed = -1;
        };
        static Memo& memo() { static Memo m; return m; }
        void restore() {}

        void set (int ph, float p, const juce::String& m)
        {
            { const juce::ScopedLock l (memo().lock); memo().message = m; }
            memo().progress = p;
            memo().phase = ph;
        }

        void begin (Task t, bool manualCheck)
        {
            if (isThreadRunning()) return;
            task = t;
            memo().manual = manualCheck;
            memo().dismissed = -1;
            startThread();
        }

        void run() override
        {
            if (task == Task::check) doCheck();
            else doInstall();
        }

        void doCheck()
        {
            set (Checking, -1.0f, fr ("Recherche d'une mise à jour…"));
            const auto server = telemetry::serverUrl();
            if (server.isEmpty()) { set (Failed, -1.0f, fr ("Pas de serveur de mises à jour")); return; }
            juce::var v;
            for (int attempt = 0; attempt < 3 && ! threadShouldExit(); ++attempt)
            {
                int status = 0;
                const auto body = req.run (juce::URL (server + "/v1/update?plat=" + platform()), {}, status, 15000);
                v = juce::JSON::parse (body);
                if (status == 200 && v.isObject()) break;
                v = juce::var();
                if (! memo().manual) wait (attempt == 0 ? 4000 : 15000); else wait (2000);
            }
            if (threadShouldExit()) return;
            if (! v.isObject())
            {
                set (memo().manual ? Failed : Idle, -1.0f, fr ("Impossible de vérifier les mises à jour (pas de connexion ?)"));
                return;
            }
            const auto ver = v["version"].toString();
            const auto current = telemetry::versionString();
            {
                const juce::ScopedLock l (memo().lock);
                memo().version = ver; memo().notes = v["notes"].toString(); memo().sha = v["sha256"].toString();
                memo().size = (juce::int64) v["size"]; memo().parts = (int) v["parts"];
            }
            const bool newer = ver.isNotEmpty() && v["version"].isString() && compare (ver, current) > 0;
            if (! newer) { set (UpToDate, -1.0f, fr ("Variant est à jour") + " (v" + current + ")"); return; }
            if (compare (library::settings().getValue ("updInstalled"), ver) >= 0)
            {
                set (Installed, 1.0f, fr ("Variant ") + ver + fr (" est installé : relance FL Studio (ou ton logiciel) pour l'utiliser."));
                return;
            }
            if (! memo().manual && library::settings().getValue ("updSkip") == ver) { set (Idle, -1.0f, {}); return; }
            set (Available, -1.0f, fr ("Variant ") + ver + fr (" est disponible"));
        }

        bool download (const juce::File& pkg, juce::String& err)
        {
            juce::String ver, sha; juce::int64 total = 0; int parts = 0;
            { const juce::ScopedLock l (memo().lock); ver = memo().version; sha = memo().sha; total = memo().size; parts = memo().parts; }
            if (parts <= 0 || ver.isEmpty()) { err = fr ("mise à jour introuvable sur le serveur"); return false; }
            pkg.getParentDirectory().createDirectory();
            pkg.deleteFile();
            {
                juce::FileOutputStream os (pkg);
                if (! os.openedOk()) { err = fr ("impossible d'écrire dans ") + pkg.getParentDirectory().getFullPathName(); return false; }
                const auto server = telemetry::serverUrl();
                for (int n = 0; n < parts; ++n)
                {
                    juce::String body;
                    for (int attempt = 0; attempt < 4 && ! threadShouldExit(); ++attempt)
                    {
                        int status = 0;
                        body = req.run (juce::URL (server + "/v1/upd-part?plat=" + platform() + "&v=" + ver + "&n=" + juce::String (n)), {}, status, 30000);
                        if (status == 200 && body.isNotEmpty()) break;
                        body.clear();
                        wait (1500 * (attempt + 1));
                    }
                    if (threadShouldExit()) return false;
                    if (body.isEmpty() || ! juce::Base64::convertFromBase64 (os, body.trim()))
                    {
                        err = fr ("téléchargement interrompu (connexion ?)");
                        return false;
                    }
                    const float p = (float) (n + 1) / (float) parts;
                    set (Downloading, p * 0.9f, fr ("Téléchargement de Variant ") + ver + "…  " + humanSize ((juce::int64) ((double) total * p)) + " / " + humanSize (total));
                }
                os.flush();
            }
            if (pkg.getSize() != total || Sha256::ofFile (pkg) != sha.toLowerCase())
            {
                pkg.deleteFile();
                err = fr ("le fichier reçu est abîmé, réessaie");
                return false;
            }
            return true;
        }

        // lance une commande et attend (10 min max) ; false si annulé
        bool runAndWait (const juce::StringArray& args)
        {
            juce::ChildProcess cp;
            if (! cp.start (args, 0)) return false;
            for (int i = 0; i < 6000 && cp.isRunning(); ++i)
            {
                if (threadShouldExit()) { cp.kill(); return false; }
                wait (100);
            }
            return true;
        }

        static juce::String psQuote (const juce::String& s) { return "'" + s.replace ("'", "''") + "'"; }
        static juce::String shQuote (const juce::String& s) { return "'" + s.replace ("'", "'\\''") + "'"; }

       #if JUCE_WINDOWS
        static juce::String encoded (const juce::String& command)
        {
            juce::MemoryOutputStream m;
            for (auto c : command)   // PowerShell -EncodedCommand : UTF-16LE en base64 (aucun souci de guillemets ni d'espaces)
            {
                if (c > 0xffff) { const auto cc = (juce::uint32) c - 0x10000; m.writeShort ((short) (0xd800 + (cc >> 10))); m.writeShort ((short) (0xdc00 + (cc & 0x3ff))); }
                else m.writeShort ((short) c);
            }
            return juce::Base64::toBase64 (m.getData(), m.getDataSize());
        }
       #endif

        void doInstall()
        {
            if (memo().phase.load() != Available && memo().phase.load() != Failed && memo().phase.load() != UpToDate) doCheck();
            if (threadShouldExit()) return;
            const auto ver = version();
            if (ver.isEmpty() || compare (ver, telemetry::versionString()) <= 0) { set (UpToDate, -1.0f, fr ("Variant est à jour")); return; }
            set (Downloading, 0.0f, fr ("Téléchargement de Variant ") + ver + "…");
            const auto dir = workDir().getChildFile (platform() + "-" + ver);
            dir.deleteRecursively();
            const auto pkg = dir.getChildFile ("package.zip");
            juce::String err;
            if (! download (pkg, err)) { if (! threadShouldExit()) set (Failed, -1.0f, fr ("Mise à jour impossible : ") + err); return; }

            set (Installing, 0.92f, fr ("Installation…"));
            const auto staging = dir.getChildFile ("staging");
            staging.createDirectory();
           #if JUCE_WINDOWS
            if (juce::ZipFile (pkg).uncompressTo (staging, true).failed()) { set (Failed, -1.0f, fr ("Mise à jour impossible : paquet illisible")); return; }
           #else
            runAndWait ({ "/usr/bin/ditto", "-x", "-k", pkg.getFullPathName(), staging.getFullPathName() });
           #endif
            const auto bundles = findBundles (staging);
            if (bundles.isEmpty()) { set (Failed, -1.0f, fr ("Mise à jour impossible : aucun plugin dans le paquet")); return; }

            // où va chaque plugin : à côté du Variant en cours (sinon le dossier standard)
            const auto running = runningBundle();
            const auto result = dir.getChildFile ("result.txt");
            result.deleteFile();
            bool needAdmin = false;
            juce::StringArray pairs;   // source -> destination
           #if JUCE_WINDOWS
            auto vst3Dir = running.hasFileExtension ("vst3") ? running.getParentDirectory()
                           : juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files").getChildFile ("VST3");
            if (const auto t = telemetry::devEnv ("VARIANT_UPDATE_DEST", {}); t.isNotEmpty()) vst3Dir = juce::File (t);   // outil de test
            for (auto& b : bundles)
                if (b.hasFileExtension ("vst3")) pairs.add (psQuote (b.getFullPathName()) + "," + psQuote (vst3Dir.getChildFile (b.getFileName()).getFullPathName()));
            needAdmin = ! canWriteIn (vst3Dir);
            juce::String ps;
            ps << "$ErrorActionPreference = 'Stop'\n"
               << "$result = " << psQuote (result.getFullPathName()) << "\n"
               << "try {\n"
               << "  $pairs = New-Object System.Collections.ArrayList\n"   // (une liste d'une seule paire serait « aplatie » par PowerShell)
               << [&] { juce::String r; for (auto& p : pairs) r << "  [void]$pairs.Add(@(" << p << "))\n"; return r; }()
               << "  foreach ($p in $pairs) {\n"
               << "    $src = $p[0]; $dst = $p[1]\n"
               << "    if (Test-Path -LiteralPath $dst) { Get-ChildItem -LiteralPath $dst -Recurse -File -Filter '*.variantold*' | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force -ErrorAction SilentlyContinue } }\n"
               << "    Get-ChildItem -LiteralPath $src -Recurse -File | ForEach-Object {\n"
               << "      $rel = $_.FullName.Substring($src.Length).TrimStart('\\')\n"
               << "      $t = Join-Path $dst $rel\n"
               << "      New-Item -ItemType Directory -Force -Path (Split-Path -Parent $t) | Out-Null\n"
               << "      if (Test-Path -LiteralPath $t) {\n"
               << "        try { Remove-Item -LiteralPath $t -Force } catch { Rename-Item -LiteralPath $t -NewName ((Split-Path -Leaf $t) + '.variantold' + (Get-Random)) -Force }\n"
               << "      }\n"
               << "      Copy-Item -LiteralPath $_.FullName -Destination $t -Force\n"
               << "    }\n"
               << "  }\n"
               << "  Set-Content -LiteralPath $result -Value 'OK' -Encoding UTF8\n"
               << "} catch { Set-Content -LiteralPath $result -Value ('ERR ' + $_.Exception.Message) -Encoding UTF8 }\n";
            const auto script = dir.getChildFile ("apply.ps1");
            script.replaceWithText (ps, true, true, "\r\n");   // UTF-16 avec en-tête : chemins avec accents (C:\Users\Léo…) lus correctement
            const auto inner = "& " + psQuote (script.getFullPathName());
            if (! needAdmin)
                runAndWait ({ "powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-WindowStyle", "Hidden", "-EncodedCommand", encoded (inner) });
            else
            {
                set (Installing, 0.95f, fr ("Installation… Windows demande l'autorisation de modifier les plugins"));
                const auto outer = "Start-Process -FilePath powershell.exe -Verb RunAs -Wait -WindowStyle Hidden -ArgumentList '-NoProfile -ExecutionPolicy Bypass -EncodedCommand "
                                   + encoded (inner) + "'";
                runAndWait ({ "powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-WindowStyle", "Hidden", "-EncodedCommand", encoded (outer) });
            }
           #else
            const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
            juce::String sh = "#!/bin/sh\nR=" + shQuote (result.getFullPathName()) + "\n";
            for (auto& b : bundles)
            {
                const bool isVst3 = b.hasFileExtension ("vst3");
                const auto sub = isVst3 ? juce::String ("VST3") : juce::String ("Components");
                const auto system = juce::File ("/Library/Audio/Plug-Ins/" + sub);
                juce::File d = home.getChildFile ("Library/Audio/Plug-Ins/" + sub);
                if (running.hasFileExtension (isVst3 ? "vst3" : "component")) d = running.getParentDirectory();
                else if (system.getChildFile (b.getFileName()).exists()) d = system;
                if (! canWriteIn (d)) needAdmin = true;
                const auto dst = d.getChildFile (b.getFileName()).getFullPathName();
                sh << "mkdir -p " << shQuote (d.getFullPathName()) << " && rm -rf " << shQuote (dst) << " && /usr/bin/ditto " << shQuote (b.getFullPathName()) << " " << shQuote (dst)
                   << " || { echo 'ERR copie impossible' > \"$R\"; exit 1; }\n"
                   << "/usr/bin/xattr -dr com.apple.quarantine " << shQuote (dst) << " 2>/dev/null\n";
            }
            sh << "echo OK > \"$R\"\n";
            const auto script = dir.getChildFile ("apply.sh");
            script.replaceWithText (sh);
            script.setExecutePermission (true);
            if (! needAdmin) runAndWait ({ "/bin/sh", script.getFullPathName() });
            else
            {
                set (Installing, 0.95f, fr ("Installation… macOS demande ton mot de passe pour modifier les plugins"));
                const auto path = script.getFullPathName().replace ("\\", "\\\\").replace ("\"", "\\\"");
                runAndWait ({ "/usr/bin/osascript", "-e", "do shell script \"/bin/sh \" & quoted form of \"" + path + "\" with administrator privileges" });
            }
           #endif
            if (threadShouldExit()) return;
            const auto res = result.loadFileAsString().trim();
            if (res == "OK")
            {
                library::settings().setValue ("updInstalled", ver);
                library::settings().saveIfNeeded();
                staging.deleteRecursively();
                pkg.deleteFile();
                set (Installed, 1.0f, fr ("Variant ") + ver + fr (" est installé : relance FL Studio (ou ton logiciel) pour l'utiliser."));
            }
            else if (res.isEmpty())
                set (Failed, -1.0f, needAdmin ? fr ("Installation annulée : l'autorisation administrateur a été refusée.") : fr ("Installation impossible : réessaie."));
            else
                set (Failed, -1.0f, fr ("Installation impossible : ") + res.fromFirstOccurrenceOf ("ERR ", false, false).substring (0, 160));
        }
    };

    //==========================================================================
    // Carte en bas de la fenêtre : nouvelle version / progression / installé. Ne bloque rien (on peut continuer à jouer).
    class Banner : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
    {
    public:
        Banner()
        {
            for (auto* b : { &primary, &later, &skip }) addAndMakeVisible (b);
            primary.getProperties().set ("primary", true);
            primary.onClick = [this]
            {
                const int ph = mgr->phase();
                if (ph == Manager::Available || (ph == Manager::Failed && mgr->version().isNotEmpty() && ! mgr->manual())) mgr->install();
                else if (ph == Manager::Failed && mgr->manual()) mgr->check (true);
                else { mgr->dismiss(); refresh(); }
            };
            later.onClick = [this] { mgr->dismiss(); refresh(); };
            skip.onClick = [this] { mgr->skipThisVersion(); refresh(); };
            skip.setTooltip (fr ("Ne plus proposer cette version (Réglages > Rechercher une mise à jour pour la retrouver)"));
            setVisible (false);
            startTimerHz (5);
            juce::Timer::callAfterDelay (5000, [s = juce::Component::SafePointer<Banner> (this)] { if (s != nullptr) s->mgr->autoCheck(); });
        }

        void checkNow() { mgr->check (true); refresh(); }

        static constexpr int preferredHeight = 78;
        static int preferredWidth (int avail) { return juce::jmin (640, avail - 32); }

        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            dz::fillRR (g, r.translated (0.0f, 3.0f), 12.0f);
            g.setColour (Palette::panel);
            dz::fillRR (g, r, 12.0f);
            const int ph = mgr->phase();
            const auto accent = ph == Manager::Failed ? juce::Colour (0xffff6b6b) : ph == Manager::Installed || ph == Manager::UpToDate ? juce::Colour (0xff7ee0a8) : Palette::peach;
            g.setColour (accent.withAlpha (0.8f));
            dz::drawRR (g, r.reduced (0.5f), 12.0f, 1.2f);
            g.fillRoundedRectangle (r.getX() + 1.0f, r.getY() + 12.0f, 4.0f, r.getHeight() - 24.0f, 2.0f);

            auto t = textArea.toFloat();
            g.setColour (Palette::text);
            g.setFont (uiFont (15.0f, juce::Font::bold));
            g.drawFittedText (title(), t.removeFromTop (t.getHeight() * 0.5f).toNearestInt(), juce::Justification::bottomLeft, 1, 0.85f);
            t.removeFromTop (4.0f);
            const float p = mgr->progress();
            if ((ph == Manager::Downloading || ph == Manager::Installing) && p >= 0.0f)
            {
                auto bar = t.removeFromTop (8.0f).withWidth (juce::jmin (t.getWidth(), 260.0f));
                g.setColour (Palette::bg); dz::fillRR (g, bar, 4.0f);
                g.setColour (accent); dz::fillRR (g, bar.withWidth (juce::jmax (8.0f, bar.getWidth() * p)), 4.0f);
                t.removeFromTop (2.0f);
            }
            g.setColour (Palette::dim);
            g.setFont (uiFont (13.0f));
            g.drawFittedText (subtitle(), t.toNearestInt(), juce::Justification::topLeft, 1, 0.8f);
        }

        void resized() override
        {
            // les boutons prennent leur largeur, le texte tout le reste
            auto r = getLocalBounds().reduced (16, 12);
            auto row = r.withSizeKeepingCentre (r.getWidth(), 32);
            for (auto* b : { &primary, &later, &skip })
            {
                if (! b->isVisible()) continue;
                const int w = juce::jmax (78, juce::roundToInt (juce::GlyphArrangement::getStringWidth (uiFont (14.0f), b->getButtonText())) + 26);
                b->setBounds (row.removeFromRight (w));
                row.removeFromRight (6);
            }
            textArea = r.withRight (row.getRight() - 8).withTrimmedLeft (6);
        }

    private:
        juce::SharedResourcePointer<Manager> mgr;
        juce::TextButton primary { fr ("Installer") }, later { fr ("Plus tard") }, skip { fr ("Ignorer cette version") };
        juce::Rectangle<int> textArea;
        int shownPhase = -1;
        juce::uint32 doneAt = 0;

        juce::String title() const
        {
            const auto v = mgr->version();
            switch (mgr->phase())
            {
                case Manager::Available:   return fr ("Mise à jour disponible : Variant ") + v;
                case Manager::Downloading: return fr ("Téléchargement de Variant ") + v;
                case Manager::Installing:  return fr ("Installation de Variant ") + v;
                case Manager::Installed:   return juce::String::fromUTF8 ("\xe2\x9c\x93 ") + fr ("Variant ") + v + fr (" est installé");
                case Manager::UpToDate:    return juce::String::fromUTF8 ("\xe2\x9c\x93 ") + fr ("Variant est à jour");
                case Manager::Checking:    return fr ("Recherche d'une mise à jour…");
                case Manager::Failed:      return fr ("Mise à jour : un souci");
                default: return {};
            }
        }
        juce::String subtitle() const
        {
            switch (mgr->phase())
            {
                case Manager::Available:
                {
                    auto n = mgr->notes().upToFirstOccurrenceOf ("\n", false, false).trim();
                    return (n.isNotEmpty() ? n + juce::String::fromUTF8 ("  \xc2\xb7  ") : juce::String()) + humanSize (mgr->size());
                }
                case Manager::Installed: return fr ("Relance FL Studio pour l'utiliser. Tes sons et réglages sont gardés.");
                case Manager::UpToDate:  return fr ("Tu as la dernière version") + " (v" + telemetry::versionString() + ")";
                default: return mgr->message();
            }
        }

        bool wanted() const
        {
            const int ph = mgr->phase();
            if (mgr->dismissed()) return false;
            if (ph == Manager::Available || ph == Manager::Downloading || ph == Manager::Installing || ph == Manager::Installed) return true;
            if (ph == Manager::Failed) return mgr->manual() || mgr->version().isNotEmpty();
            if (ph == Manager::UpToDate || ph == Manager::Checking) return mgr->manual();
            return false;
        }

        void refresh()
        {
            const int ph = mgr->phase();
            const bool w = wanted();
            if (ph != shownPhase)
            {
                shownPhase = ph;
                doneAt = juce::Time::getMillisecondCounter();
                primary.setVisible (ph == Manager::Available || ph == Manager::Failed || ph == Manager::Installed || ph == Manager::UpToDate);
                later.setVisible (ph == Manager::Available || ph == Manager::Failed);
                skip.setVisible (ph == Manager::Available && ! mgr->manual());
                primary.setButtonText (ph == Manager::Available ? fr ("Installer") : ph == Manager::Failed ? fr ("Réessayer") : juce::String ("OK"));
                later.setButtonText (ph == Manager::Failed ? fr ("Fermer") : fr ("Plus tard"));
                setTooltip (ph == Manager::Available ? mgr->notes() : juce::String());
                resized();
            }
            // « à jour » : disparaît seul après 6 s
            if (ph == Manager::UpToDate && w && juce::Time::getMillisecondCounter() - doneAt > 6000) { mgr->dismiss(); return refresh(); }
            if (isVisible() != w) { setVisible (w); if (w) toFront (false); }
            if (w) repaint();
        }

        void timerCallback() override { refresh(); }
    };

    //==========================================================================
   #if ! VARIANT_PUBLIC
    // Écran du créateur > Mises à jour : publier une version pour Windows et pour Mac
    class PublishPane : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
    {
    public:
        PublishPane()
        {
            addAndMakeVisible (versionField);
            addAndMakeVisible (notesField);
            versionField.setText (bumped (telemetry::versionString()), false);
            versionField.setInputRestrictions (12, "0123456789.");
            versionField.setTooltip (juce::String::fromUTF8 ("Numéro de la version publiée : elle doit être plus grande que celle des gens (et que CMakeLists « project VERSION » du build envoyé)."));
            notesField.setMultiLine (true, true);
            notesField.setReturnKeyStartsNewLine (true);
            notesField.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Ce qui change (la 1re ligne s'affiche dans la notification)"), juce::Colours::grey);
            for (int i = 0; i < 2; ++i)
            {
                auto& row = rows[(size_t) i];
                row.plat = i == 0 ? "win" : "mac";
                addAndMakeVisible (row.choose); addAndMakeVisible (row.publish); addAndMakeVisible (row.withdraw);
                row.choose.onClick = [this, i] { choose (i); };
                row.publish.onClick = [this, i] { publish (i); };
                row.withdraw.onClick = [this, i] { withdraw (i); };
                row.publish.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff9d8df1).withAlpha (0.6f));
                row.withdraw.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffb34d4d).withAlpha (0.45f));
                row.withdraw.setTooltip (juce::String::fromUTF8 ("Retire la mise à jour en ligne : plus personne ne la reçoit (ceux qui l'ont déjà la gardent)."));
            }
            startTimerHz (5);
            // outil de test : « win|dossier|3.30.0|notes » publie tout seul
            if (const auto t = telemetry::devEnv ("VARIANT_PUBLISH_TEST", {}); t.isNotEmpty())
            {
                juce::StringArray p; p.addTokens (t, "|", "");
                versionField.setText (p[2], false); notesField.setText (p[3], false);
                rows[p[0] == "mac" ? 1 : 0].source = juce::File (p[1]);
                juce::Timer::callAfterDelay (800, [s = juce::Component::SafePointer<PublishPane> (this), i = p[0] == "mac" ? 1 : 0] { if (s != nullptr) s->publish (i); });
            }
        }
        ~PublishPane() override { worker.reset(); }

        void visibilityChanged() override { if (isVisible()) loadOnline(); }

        void paint (juce::Graphics& g) override
        {
            g.setColour (juce::Colours::white.withAlpha (0.75f));
            g.setFont (juce::Font (juce::FontOptions (13.0f)));
            g.drawFittedText (juce::String::fromUTF8 ("Les gens qui ont Variant reçoivent une notification à l'ouverture, installent en un clic, "
                                                      "et ont la nouvelle version au prochain lancement de FL Studio."),
                              intro, juce::Justification::topLeft, 2);
            g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
            g.setColour (juce::Colours::white);
            g.drawText ("Version", versionLabel, juce::Justification::centredLeft);
            for (auto& row : rows)
            {
                auto r = row.area;
                g.setColour (dragOver == &row ? juce::Colour (0xff34304a) : juce::Colour (0xff26262e));
                dz::fillRR (g, r.toFloat(), 10.0f);
                auto t = r.reduced (14, 8).withTrimmedRight (370);   // à gauche des boutons
                g.setColour (juce::Colours::white);
                g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
                g.drawText (row.plat == "win" ? "Windows" : "Mac", t.removeFromTop (22), juce::Justification::centredLeft);
                g.setFont (juce::Font (juce::FontOptions (12.5f)));
                g.setColour (juce::Colours::white.withAlpha (0.65f));
                g.drawFittedText (row.source.exists() ? row.source.getFullPathName() + juce::String::fromUTF8 ("  ·  ") + juce::String (findBundles (row.source).size()) + " plugins"
                                                      : juce::String::fromUTF8 ("Choisis (ou glisse ici) le dossier des plugins compilés, ou un .zip"),
                                  t.removeFromTop (18), juce::Justification::centredLeft, 1, 0.8f);
                g.setColour (row.online.isNotEmpty() ? juce::Colour (0xff7ee0a8) : juce::Colours::white.withAlpha (0.45f));
                g.drawFittedText (row.online.isNotEmpty() ? row.online : juce::String::fromUTF8 ("Aucune mise à jour en ligne"), t.removeFromTop (18), juce::Justification::centredLeft, 1, 0.8f);
            }
            auto s = statusArea.toFloat();
            if (progress >= 0.0f)
            {
                auto bar = s.removeFromLeft (220.0f).withSizeKeepingCentre (220.0f, 8.0f);
                g.setColour (juce::Colour (0xff26262e)); dz::fillRR (g, bar, 4.0f);
                g.setColour (juce::Colour (0xff9d8df1)); dz::fillRR (g, bar.withWidth (juce::jmax (8.0f, bar.getWidth() * progress)), 4.0f);
                s.removeFromLeft (10.0f);
            }
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.setFont (juce::Font (juce::FontOptions (13.0f)));
            const juce::ScopedLock l (lock);
            g.drawFittedText (status, s.toNearestInt(), juce::Justification::centredLeft, 2);
        }

        void resized() override
        {
            auto r = getLocalBounds();
            intro = r.removeFromTop (38);
            r.removeFromTop (6);
            auto v = r.removeFromTop (30);
            versionLabel = v.removeFromLeft (70);
            versionField.setBounds (v.removeFromLeft (110));
            r.removeFromTop (8);
            notesField.setBounds (r.removeFromTop (56));
            r.removeFromTop (10);
            for (auto& row : rows)
            {
                row.area = r.removeFromTop (78);
                auto b = row.area.reduced (14, 0).withSizeKeepingCentre (row.area.getWidth() - 28, 32);
                row.withdraw.setBounds (b.removeFromRight (100)); b.removeFromRight (8);
                row.publish.setBounds (b.removeFromRight (120)); b.removeFromRight (8);
                row.choose.setBounds (b.removeFromRight (110));
                r.removeFromTop (8);
            }
            statusArea = r.removeFromTop (40);
        }

        bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
        void fileDragMove (const juce::StringArray&, int, int y) override { auto* o = dragOver; dragOver = rowAt (y); if (o != dragOver) repaint(); }
        void fileDragExit (const juce::StringArray&) override { dragOver = nullptr; repaint(); }
        void filesDropped (const juce::StringArray& files, int, int y) override
        {
            dragOver = nullptr;
            if (auto* row = rowAt (y)) setSource (*row, juce::File (files[0]));
            repaint();
        }

    private:
        struct Row
        {
            juce::String plat;
            juce::File source;
            juce::String online;
            juce::TextButton choose { juce::String::fromUTF8 ("Choisir…") }, publish { "Publier" }, withdraw { "Retirer" };
            juce::Rectangle<int> area;
        };
        std::array<Row, 2> rows;
        Row* dragOver = nullptr;
        juce::TextEditor versionField, notesField;
        juce::Rectangle<int> intro, versionLabel, statusArea;
        juce::CriticalSection lock;
        juce::String status;
        std::atomic<float> progress { -1.0f };
        std::unique_ptr<juce::FileChooser> chooser;
        std::unique_ptr<juce::Thread> worker;

        static juce::String bumped (const juce::String& v)
        {
            juce::StringArray p; p.addTokens (v, ".", "");
            while (p.size() < 3) p.add ("0");
            p.set (1, juce::String (p[1].getIntValue() + 1)); p.set (2, "0");
            return p.joinIntoString (".");
        }
        static juce::String ownerKey()
        {
            const auto t = telemetry::devEnv ("VARIANT_TEST_OWNER_KEY", {});
            return t.isNotEmpty() ? t : telemetry::dataFile ("stats.key").loadFileAsString().trim();
        }
        Row* rowAt (int y) { for (auto& r : rows) if (y >= r.area.getY() && y < r.area.getBottom()) return &r; return nullptr; }
        void setStatus (const juce::String& s, float p = -1.0f) { { const juce::ScopedLock l (lock); status = s; } progress = p; }

        void setSource (Row& row, const juce::File& f)
        {
            row.source = f;
            if (f.isDirectory() && findBundles (f).isEmpty()) setStatus (juce::String::fromUTF8 ("Aucun plugin (.vst3 / .component) dans ce dossier."));
            else setStatus ({});
            repaint();
        }

        void choose (int i)
        {
            juce::PopupMenu m;
            m.addItem (1, juce::String::fromUTF8 ("Un dossier (plugins compilés, ex. Release\\VST3)…"));
            m.addItem (2, juce::String::fromUTF8 ("Un fichier .zip…"));
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&rows[(size_t) i].choose), [this, i] (int r)
            {
                if (r == 0) return;
                const bool folder = r == 1;
                chooser = std::make_unique<juce::FileChooser> (folder ? "Dossier des plugins" : "Paquet .zip", juce::File(), folder ? "*" : "*.zip");
                chooser->launchAsync ((folder ? juce::FileBrowserComponent::canSelectDirectories : juce::FileBrowserComponent::canSelectFiles) | juce::FileBrowserComponent::openMode,
                                      [this, i] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) setSource (rows[(size_t) i], fc.getResult()); });
            });
        }

        // requête du créateur (clé) ; renvoie le JSON, ou un objet vide
        static juce::var call (const juce::String& path, const juce::String& body, const juce::String& contentType, int& status, int timeoutMs = 60000)
        {
            telemetry::Request req;
            juce::URL u (telemetry::serverUrl() + path);
            juce::String headers = "X-Owner-Key: " + ownerKey();
            if (body.isNotEmpty()) { u = u.withPOSTData (body); headers << "\r\nContent-Type: " << contentType; }
            return juce::JSON::parse (req.run (u, headers, status, timeoutMs));
        }

        void loadOnline()
        {
            struct T : juce::Thread
            {
                juce::Component::SafePointer<PublishPane> o;
                explicit T (PublishPane* p) : juce::Thread ("Variant upd info"), o (p) { startThread(); }
                ~T() override { stopThread (20000); }
                void run() override
                {
                    juce::StringArray res;
                    for (auto plat : { "win", "mac" })
                    {
                        int st = 0;
                        const auto v = call (juce::String ("/v1/update?plat=") + plat, {}, {}, st, 15000);
                        res.add (! v.isObject() ? juce::String::fromUTF8 ("Serveur injoignable (code ") + juce::String (st) + ")"
                                 : v["version"].isString() ? juce::String::fromUTF8 ("En ligne : v") + v["version"].toString() + juce::String::fromUTF8 ("  ·  ")
                                                              + humanSize ((juce::int64) v["size"]) + juce::String::fromUTF8 ("  ·  publiée le ") + juce::Time ((juce::int64) v["at"]).formatted ("%d/%m %H:%M")
                                 : juce::String());
                    }
                    juce::MessageManager::callAsync ([o = o, res]
                    {
                        if (o == nullptr) return;
                        o->rows[0].online = res[0]; o->rows[1].online = res[1];
                        o->repaint();
                    });
                }
            };
            if (worker != nullptr && worker->isThreadRunning()) return;
            worker = std::make_unique<T> (this);
        }

        void withdraw (int i)
        {
            if (worker != nullptr && worker->isThreadRunning()) return;
            juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Retirer la mise à jour ?",
                juce::String::fromUTF8 ("Plus personne ne recevra la mise à jour ") + (i == 0 ? "Windows" : "Mac") + juce::String::fromUTF8 (" en ligne."), "Retirer", "Annuler", this,
                juce::ModalCallbackFunction::create ([this, i] (int ok)
                {
                    if (! ok) return;
                    struct T : juce::Thread
                    {
                        juce::Component::SafePointer<PublishPane> o; juce::String plat;
                        T (PublishPane* p, juce::String pl) : juce::Thread ("Variant upd cancel"), o (p), plat (pl) { startThread(); }
                        ~T() override { stopThread (20000); }
                        void run() override
                        {
                            int st = 0;
                            const auto v = call ("/v1/upd-cancel", "{\"platform\":\"" + plat + "\"}", "application/json", st, 20000);
                            juce::MessageManager::callAsync ([o = o, ok = v.isObject() && (bool) v["ok"], st]
                            {
                                if (o == nullptr) return;
                                o->setStatus (ok ? juce::String::fromUTF8 ("Mise à jour retirée.") : st == 403 ? juce::String::fromUTF8 ("Clé refusée.") : juce::String::fromUTF8 ("Serveur injoignable : rien n'a changé."));
                                o->worker.reset(); o->loadOnline();
                            });
                        }
                    };
                    worker.reset();
                    worker = std::make_unique<T> (this, rows[(size_t) i].plat);
                }));
        }

        void publish (int i)
        {
            auto& row = rows[(size_t) i];
            const auto ver = versionField.getText().trim();
            if (worker != nullptr && worker->isThreadRunning()) { setStatus (juce::String::fromUTF8 ("Patiente : un envoi est déjà en cours.")); return; }
            if (! row.source.exists()) { setStatus (juce::String::fromUTF8 ("Choisis d'abord le dossier des plugins (ou un .zip).")); return; }
            if (ver.isEmpty() || ! ver.containsChar ('.')) { setStatus (juce::String::fromUTF8 ("Tape le numéro de version (ex. 3.30.0).")); return; }
            if (ownerKey().isEmpty()) { setStatus (juce::String::fromUTF8 ("Entre d'abord ta clé dans l'onglet Statistiques.")); return; }

            struct T : juce::Thread
            {
                juce::Component::SafePointer<PublishPane> o; juce::String plat, ver, notes; juce::File src; PublishPane* raw;
                T (PublishPane* p, juce::String pl, juce::String v, juce::String n, juce::File s)
                    : juce::Thread ("Variant upd publish"), o (p), plat (pl), ver (v), notes (n), src (s), raw (p) { startThread(); }
                ~T() override { signalThreadShouldExit(); stopThread (30000); }
                void say (const juce::String& s, float p = -1.0f) { raw->setStatus (s, p); }
                void finish (const juce::String& s) { juce::MessageManager::callAsync ([o = o, s] { if (o != nullptr) { o->setStatus (s); o->loadOnlineLater(); } }); }
                void run() override
                {
                    // 1. le paquet : un .zip tel quel, ou les plugins du dossier compressés
                    auto zip = src;
                    const auto tmp = updater::workDir().getChildFile ("publish-" + plat + ".zip");
                    if (src.isDirectory())
                    {
                        const auto bundles = findBundles (src);
                        if (bundles.isEmpty()) { finish (juce::String::fromUTF8 ("Aucun plugin dans ce dossier.")); return; }
                        say (juce::String::fromUTF8 ("Compression de ") + juce::String (bundles.size()) + " plugins…");
                        juce::ZipFile::Builder zb;
                        for (auto& b : bundles)
                            for (const auto& e : juce::RangedDirectoryIterator (b, true, "*", juce::File::findFiles))
                                zb.addFile (e.getFile(), 9, b.getFileName() + "/" + e.getFile().getRelativePathFrom (b).replaceCharacter ('\\', '/'));
                        tmp.getParentDirectory().createDirectory();
                        tmp.deleteFile();
                        juce::FileOutputStream os (tmp);
                        double pr = 0.0;
                        if (! os.openedOk() || ! zb.writeToStream (os, &pr)) { finish (juce::String::fromUTF8 ("Compression impossible.")); return; }
                        os.flush();
                        zip = tmp;
                    }
                    if (threadShouldExit()) return;
                    // 2. empreinte + découpage
                    const auto size = zip.getSize();
                    const auto sha = Sha256::ofFile (zip);
                    const int chunk = 1000000;
                    const int parts = (int) ((size + chunk - 1) / chunk);
                    if (size <= 0 || parts > 400) { finish (juce::String::fromUTF8 ("Paquet vide ou trop gros (400 Mo max).")); return; }
                    auto* b = new juce::DynamicObject();
                    b->setProperty ("platform", plat); b->setProperty ("version", ver); b->setProperty ("notes", notes);
                    b->setProperty ("size", size); b->setProperty ("sha256", sha); b->setProperty ("parts", parts);
                    int st = 0;
                    auto v = call ("/v1/upd-begin", juce::JSON::toString (juce::var (b), true), "application/json", st, 30000);
                    if (! v.isObject() || ! (bool) v["ok"]) { finish (st == 403 ? juce::String::fromUTF8 ("Clé refusée.") : juce::String::fromUTF8 ("Serveur injoignable (code ") + juce::String (st) + juce::String::fromUTF8 (") : rien n'est publié.")); return; }
                    // 3. les morceaux (base64)
                    juce::FileInputStream in (zip);
                    juce::HeapBlock<char> buf (chunk);
                    for (int n = 0; n < parts; ++n)
                    {
                        if (threadShouldExit()) return;
                        const int got = in.read (buf, chunk);
                        const auto text = juce::Base64::toBase64 (buf, (size_t) juce::jmax (0, got));
                        bool ok = false;
                        for (int attempt = 0; attempt < 4 && ! ok && ! threadShouldExit(); ++attempt)
                        {
                            v = call ("/v1/upd-part/" + plat + "/" + ver + "/" + juce::String (n), text, "text/plain", st, 90000);
                            ok = v.isObject() && (bool) v["ok"];
                            if (! ok) juce::Thread::sleep (2000 * (attempt + 1));
                        }
                        if (! ok) { finish (juce::String::fromUTF8 ("Envoi interrompu au morceau ") + juce::String (n + 1) + "/" + juce::String (parts) + juce::String::fromUTF8 (" (code ") + juce::String (st) + juce::String::fromUTF8 ("). Rien n'est publié : réessaie.")); return; }
                        say (juce::String::fromUTF8 ("Envoi ") + juce::String (n + 1) + "/" + juce::String (parts) + juce::String::fromUTF8 ("  ·  ") + humanSize (size), (float) (n + 1) / (float) parts);
                    }
                    // 4. publication
                    v = call ("/v1/upd-finish", "{\"platform\":\"" + plat + "\",\"version\":\"" + ver + "\"}", "application/json", st, 30000);
                    tmp.deleteFile();
                    finish (v.isObject() && (bool) v["ok"]
                            ? juce::String::fromUTF8 ("\xe2\x9c\x93 Variant ") + ver + (plat == "win" ? " Windows" : " Mac") + juce::String::fromUTF8 (" publié : les gens le reçoivent à leur prochaine ouverture de Variant.")
                            : juce::String::fromUTF8 ("Publication refusée (code ") + juce::String (st) + juce::String::fromUTF8 (") : réessaie."));
                }
            };
            setStatus (juce::String::fromUTF8 ("Préparation…"), 0.0f);
            worker.reset();
            worker = std::make_unique<T> (this, row.plat, ver, notesField.getText().trim(), row.source);
        }

        void loadOnlineLater() { juce::Timer::callAfterDelay (200, [s = juce::Component::SafePointer<PublishPane> (this)] { if (s != nullptr) { s->worker.reset(); s->loadOnline(); } }); }

        void timerCallback() override { if (worker != nullptr && worker->isThreadRunning()) repaint(); }
    };
   #endif
}
