#pragma once

#include "MediaConvert.h"

// Télécharger un son depuis un lien (YouTube, SoundCloud, Spotify…) en WAV ou MP3, sans passer par des sites douteux.
//  - yt-dlp (outil libre) récupère le meilleur son disponible ; ffmpeg le convertit (WAV 24 bits ou MP3 320 kbps).
//    Les deux s'installent une seule fois dans AppData\Variant\tools (Mac : ~/Library/Application Support/Variant/tools).
//  - Pas de limite de durée ni de taille : un mix d'1 h, une playlist ou un album entier passent (un fichier par titre).
//  - Spotify ne laisse rien télécharger : on lit les titres (titre seul, album ou playlist) sur sa page « embed »,
//    puis on prend le même titre sur YouTube (en vérifiant la durée quand elle est connue).
//  - YouTube change souvent : en cas d'échec, l'outil se met à jour (et installe son moteur JavaScript) puis réessaie.
namespace grab
{
    inline juce::File toolsDir() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Variant").getChildFile ("tools"); }
    inline juce::File tool()
    {
       #if JUCE_WINDOWS
        return toolsDir().getChildFile ("yt-dlp.exe");
       #else
        return toolsDir().getChildFile ("yt-dlp_macos");
       #endif
    }
    inline juce::File ffmpegDir() { return toolsDir().getChildFile ("ffmpeg"); }
    inline juce::File ffmpegExe()
    {
       #if JUCE_WINDOWS
        return ffmpegDir().getChildFile ("ffmpeg.exe");
       #else
        return ffmpegDir().getChildFile ("ffmpeg");
       #endif
    }
    inline juce::File denoExe()
    {
       #if JUCE_WINDOWS
        return toolsDir().getChildFile ("deno").getChildFile ("deno.exe");
       #else
        return toolsDir().getChildFile ("deno").getChildFile ("deno");
       #endif
    }
    inline juce::File outDir() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::String::fromUTF8 ("Variant Téléchargements")); }

    inline bool isSpotify (const juce::String& u) { return u.containsIgnoreCase ("spotify.com") || u.containsIgnoreCase ("spotify.link") || u.containsIgnoreCase ("spoti.fi") || u.startsWithIgnoreCase ("spotify:"); }
    inline bool isYouTube (const juce::String& u) { return u.containsIgnoreCase ("youtube.com") || u.containsIgnoreCase ("youtu.be"); }

    inline juce::String fileSafe (juce::String s)
    {
        s = s.removeCharacters ("\\/:*?\"<>|").replaceCharacter ((juce::juce_wchar) 0xa0, ' ').trim();
        while (s.endsWithChar ('.')) s = s.dropLastCharacters (1).trim();
        return s.isEmpty() ? juce::String ("son") : s.substring (0, 120);
    }

    inline juce::String httpGet (const juce::String& url, int timeoutMs = 20000)
    {
        auto opts = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                        .withConnectionTimeoutMs (timeoutMs).withNumRedirectsToFollow (8)
                        .withExtraHeaders ("User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36\r\nAccept-Language: en");
        auto in = juce::URL (url).createInputStream (opts);
        return in != nullptr ? in->readEntireStreamAsString() : juce::String();
    }

    // un titre à chercher sur YouTube (Spotify)
    struct Track
    {
        juce::String artist, title;
        int seconds = 0;
        juce::String name() const { return (artist.isNotEmpty() ? artist + " - " : juce::String()) + title; }
    };

    // trouve « open.spotify.com/<type>/<id> » dans un texte (lien collé, ou page d'un lien court)
    inline bool findSpotifyLink (const juce::String& text, juce::String& type, juce::String& id)
    {
        for (auto* t : { "track", "album", "playlist", "episode" })
        {
            const juce::String key = juce::String ("open.spotify.com/") + t + "/";
            int at = text.indexOf (key);
            int start = at >= 0 ? at + key.length() : -1;
            if (start < 0)
            {
                // open.spotify.com/intl-fr/track/ID
                const int intl = text.indexOf ("open.spotify.com/intl-");
                const juce::String k2 = juce::String ("/") + t + "/";
                if (intl < 0) continue;
                at = text.indexOf (intl, k2);
                if (at < 0 || at - intl > 40) continue;
                start = at + k2.length();
            }
            juce::String v;
            for (int k = start; k < text.length() && juce::CharacterFunctions::isLetterOrDigit (text[k]); ++k) v << text[k];
            if (v.length() >= 10) { type = t; id = v; return true; }
        }
        return false;
    }

    // lien Spotify -> liste des titres (1 pour un titre, tous ceux d'un album / d'une playlist) + nom de la liste
    inline std::vector<Track> spotifyTracks (juce::String link, juce::String& listName, juce::String& err)
    {
        std::vector<Track> out;
        // spotify:track:ID  ->  https://open.spotify.com/track/ID
        if (link.startsWithIgnoreCase ("spotify:"))
        {
            juce::StringArray p; p.addTokens (link, ":", "");
            if (p.size() >= 3) link = "https://open.spotify.com/" + p[1] + "/" + p[2];
        }
        juce::String type, id;
        if (! findSpotifyLink (link, type, id))
        {
            // lien court (spotify.link / spoti.fi) : la page contient l'adresse complète
            const auto page = httpGet (link);
            if (page.isEmpty()) { err = fr ("Spotify ne répond pas (connexion ?)"); return out; }
            if (! findSpotifyLink (page, type, id)) { err = fr ("Lien Spotify non reconnu : colle le lien d'un titre, d'un album ou d'une playlist"); return out; }
        }
        if (type == "episode") { err = fr ("Les podcasts Spotify ne sont pas pris en charge"); return out; }
        const auto html = httpGet ("https://open.spotify.com/embed/" + type + "/" + id);
        const auto js = html.fromFirstOccurrenceOf ("<script id=\"__NEXT_DATA__\" type=\"application/json\">", false, false).upToFirstOccurrenceOf ("</script>", false, false);
        const auto v = juce::JSON::parse (js);
        const auto e = v["props"]["pageProps"]["state"]["data"]["entity"];
        if (! e.isObject()) { err = fr ("Spotify ne répond pas (connexion ?)"); return out; }
        listName = e["name"].toString().isNotEmpty() ? e["name"].toString() : e["title"].toString();
        if (type == "track")
        {
            juce::StringArray a;
            if (auto* ar = e["artists"].getArray()) for (auto& x : *ar) if (x["name"].toString().isNotEmpty()) a.add (x["name"].toString());
            Track t;
            t.title = listName;
            t.artist = a.joinIntoString (", ");
            t.seconds = (int) ((juce::int64) e["duration"] / 1000);
            if (t.title.isNotEmpty()) out.push_back (t);
            listName = {};
        }
        else if (auto* list = e["trackList"].getArray())
            for (auto& x : *list)
            {
                Track t;
                t.title = x["title"].toString();
                t.artist = x["subtitle"].toString().replace (juce::String::fromUTF8 (",\xc2\xa0"), ", ").replaceCharacter ((juce::juce_wchar) 0xa0, ' ');
                t.seconds = (int) ((juce::int64) x["duration"] / 1000);
                if (t.title.isNotEmpty()) out.push_back (t);
            }
        if (out.empty()) err = fr ("Aucun titre trouvé dans ce lien Spotify");
        return out;
    }

    // message lisible pour les erreurs les plus courantes de l'outil
    inline juce::String friendlyError (const juce::String& line)
    {
        const auto l = line.toLowerCase();
        if (l.contains ("private")) return fr ("contenu privé");
        if (l.contains ("confirm your age") || l.contains ("age-restricted") || l.contains ("inappropriate")) return fr ("réservé aux adultes : le site demande un compte");
        if (l.contains ("members-only") || l.contains ("join this channel")) return fr ("réservé aux membres de la chaîne");
        if (l.contains ("geo") || l.contains ("country")) return fr ("pas disponible dans ton pays");
        if (l.contains ("drm")) return fr ("protégé (DRM)");
        if (l.contains ("unsupported url")) return fr ("ce site n'est pas pris en charge");
        if (l.contains ("unavailable") || l.contains ("not available") || l.contains ("removed") || l.contains ("404")) return fr ("indisponible ou supprimé");
        if (l.contains ("unable to download") || l.contains ("getaddrinfo") || l.contains ("timed out") || l.contains ("connection")) return fr ("pas de connexion internet ?");
        return line.substring (0, 140);
    }

   #if VARIANT_PUBLIC
    inline int grabMax() { return 0; }
   #else
    inline int grabMax() { return juce::SystemStats::getEnvironmentVariable ("VARIANT_GRAB_MAX", "0").getIntValue(); }   // outil de dev
   #endif

    class Job : public juce::Thread
    {
    public:
        enum State { Idle = 0, Installing, Resolving, Downloading, Converting, Done, Failed };
        Job() : juce::Thread ("Variant link download") {}
        ~Job() override { cancel(); }

        void start (const juce::String& link, bool asMp3)
        {
            cancel();
            url = link.trim(); mp3 = asMp3;
            itemIndex = 0; itemCount = 1; itemName.clear(); searchMode = false;
            setStatus (Resolving, -1.0f, fr ("Préparation…"));
            { const juce::ScopedLock l (lock); results.clear(); folder = juce::File(); }
            startThread();
        }
        void cancel()
        {
            signalThreadShouldExit();
            { const juce::ScopedLock l (lock); if (proc) proc->kill(); }
            stopThread (6000);
        }

        int state() const { return st.load(); }
        float progress() const { return prog.load(); }
        juce::String message() const { const juce::ScopedLock l (lock); return msg; }
        juce::File file() const { const juce::ScopedLock l (lock); return results.isEmpty() ? juce::File() : juce::File (results[0]); }
        int fileCount() const { const juce::ScopedLock l (lock); return results.size(); }
        juce::File resultFolder() const { const juce::ScopedLock l (lock); return folder; }
        void reset() { if (! isThreadRunning()) setStatus (Idle, -1.0f, {}); }

    private:
        juce::String url;
        bool mp3 = false;
        std::atomic<int> st { Idle };
        std::atomic<float> prog { -1.0f };
        juce::CriticalSection lock;
        juce::String msg;
        juce::StringArray results;
        juce::File folder;
        std::unique_ptr<juce::ChildProcess> proc;
        int itemIndex = 0, itemCount = 1;   // playlist en cours : titre n / total
        juce::String itemName;
        bool searchMode = false;   // Spotify : la position vient de notre liste, pas de la recherche YouTube

        void setStatus (int s, float p, const juce::String& m) { prog.store (p); { const juce::ScopedLock l (lock); msg = m; } st.store (s); }
        void fail (const juce::String& m) { setStatus (Failed, -1.0f, m); }

        // téléchargement d'un fichier avec suivi (outils)
        bool fetchTo (const juce::String& src, const juce::File& dest, const juce::String& what, juce::int64 minSize)
        {
            setStatus (Installing, 0.0f, what);
            dest.getParentDirectory().createDirectory();
            const auto tmp = dest.getSiblingFile (dest.getFileName() + ".part");
            tmp.deleteFile();
            {
                auto in = juce::URL (src).createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                                                .withConnectionTimeoutMs (30000).withNumRedirectsToFollow (10));
                if (in == nullptr) return false;
                juce::FileOutputStream os (tmp);
                if (! os.openedOk()) return false;
                const auto total = in->getTotalLength();
                juce::HeapBlock<char> buf (1 << 16);
                juce::int64 done = 0;
                while (! in->isExhausted())
                {
                    if (threadShouldExit()) { os.flush(); tmp.deleteFile(); return false; }
                    const int n = in->read (buf, 1 << 16);
                    if (n <= 0) break;
                    os.write (buf, (size_t) n);
                    done += n;
                    if (total > 0) prog.store ((float) done / (float) total);
                }
                os.flush();
            }
            if (tmp.getSize() < minSize) { tmp.deleteFile(); return false; }
            dest.deleteFile();
            return tmp.moveFileTo (dest);
        }

        // extrait d'un .zip les fichiers dont le chemin contient « inside » (ou tout), à plat dans dir
        static bool unzipFlat (const juce::File& zipFile, const juce::File& dir, const juce::String& inside, const juce::StringArray& skip = {})
        {
            juce::ZipFile zip (zipFile);
            if (zip.getNumEntries() == 0) return false;
            dir.createDirectory();
            int written = 0;
            for (int i = 0; i < zip.getNumEntries(); ++i)
            {
                const auto* e = zip.getEntry (i);
                if (e == nullptr || e->filename.endsWithChar ('/')) continue;
                if (inside.isNotEmpty() && ! e->filename.contains (inside)) continue;
                const auto name = e->filename.fromLastOccurrenceOf ("/", false, false);
                if (name.isEmpty() || skip.contains (name, true)) continue;
                std::unique_ptr<juce::InputStream> in (zip.createStreamForEntry (i));
                if (in == nullptr) return false;
                const auto out = dir.getChildFile (name);
                out.deleteFile();
                {
                    juce::FileOutputStream os (out);
                    if (! os.openedOk()) return false;
                    os.writeFromInputStream (*in, -1);
                    os.flush();
                }
               #if ! JUCE_WINDOWS
                out.setExecutePermission (true);
               #endif
                ++written;
            }
            return written > 0;
        }

        bool installTool()
        {
           #if JUCE_WINDOWS
            const char* src = "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe";
           #else
            const char* src = "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp_macos";
           #endif
            if (! fetchTo (src, tool(), fr ("Installation de l'outil de téléchargement (une seule fois)…"), 1000000))
            {
                if (! threadShouldExit()) fail (fr ("Pas de connexion : impossible d'installer l'outil de téléchargement"));
                return false;
            }
           #if ! JUCE_WINDOWS
            tool().setExecutePermission (true);
           #endif
            return true;
        }

        // ffmpeg : convertit tout (SoundCloud, Opus, vidéos…) en WAV 24 bits ou MP3 320 kbps. Sans lui : décodage du système (moins de formats).
        bool installFfmpeg()
        {
            const auto what = fr ("Installation du convertisseur audio (une seule fois, ~90 Mo)…");
            const auto zip = toolsDir().getChildFile ("ffmpeg.zip");
           #if JUCE_WINDOWS
            const bool ok = fetchTo ("https://github.com/yt-dlp/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl-shared.zip", zip, what, 5000000)
                            && unzipFlat (zip, ffmpegDir(), "/bin/", { "ffplay.exe" });
           #else
           #if defined (__aarch64__) || defined (__arm64__)
            const juce::String base = "https://ffmpeg.martin-riedl.de/redirect/latest/macos/arm64/snapshot/";
           #else
            const juce::String base = "https://ffmpeg.martin-riedl.de/redirect/latest/macos/amd64/release/";
           #endif
            const bool ok = fetchTo (base + "ffmpeg.zip", zip, what, 1000000) && unzipFlat (zip, ffmpegDir(), {});
            if (ok && fetchTo (base + "ffprobe.zip", zip, what, 1000000)) unzipFlat (zip, ffmpegDir(), {});
           #endif
            zip.deleteFile();
            return ok && ffmpegExe().existsAsFile();
        }

        // moteur JavaScript demandé par YouTube (installé seulement si YouTube refuse sans lui)
        bool installDeno()
        {
           #if JUCE_WINDOWS
            const char* src = "https://github.com/denoland/deno/releases/latest/download/deno-x86_64-pc-windows-msvc.zip";
           #elif defined (__aarch64__) || defined (__arm64__)
            const char* src = "https://github.com/denoland/deno/releases/latest/download/deno-aarch64-apple-darwin.zip";
           #else
            const char* src = "https://github.com/denoland/deno/releases/latest/download/deno-x86_64-apple-darwin.zip";
           #endif
            const auto zip = toolsDir().getChildFile ("deno.zip");
            const bool ok = fetchTo (src, zip, fr ("Mise à jour pour YouTube (une seule fois)…"), 1000000) && unzipFlat (zip, denoExe().getParentDirectory(), {});
            zip.deleteFile();
            return ok && denoExe().existsAsFile();
        }

        // lance l'outil, suit l'avancement (titre n / total, pourcentage) ; renvoie le code de sortie (-1 = annulé)
        int runTool (const juce::StringArray& args, juce::String& tail)
        {
            auto cp = std::make_unique<juce::ChildProcess>();
            if (! cp->start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr)) return -2;
            { const juce::ScopedLock l (lock); proc = std::move (cp); }
            char buf[512];
            juce::String pending;
            for (;;)
            {
                if (threadShouldExit()) { const juce::ScopedLock l (lock); proc->kill(); proc.reset(); return -1; }
                const int n = proc->readProcessOutput (buf, sizeof (buf));
                if (n <= 0) { if (! proc->isRunning()) break; juce::Thread::sleep (30); continue; }
                const auto chunk = juce::String::fromUTF8 (buf, n);
                pending += chunk;
                tail = (tail + chunk).getLastCharacters (6000);
                while (pending.containsAnyOf ("\r\n"))
                {
                    const int e = pending.indexOfAnyOf ("\r\n");
                    const auto line = pending.substring (0, e).trim();
                    pending = pending.substring (e + 1);
                    if (line.isNotEmpty()) onLine (line);
                }
            }
            const int code = (int) proc->getExitCode();
            const juce::ScopedLock l (lock);
            proc.reset();
            return code;
        }

        void onLine (const juce::String& line)
        {
            // « [download] Downloading item 3 of 12 »
            if (line.startsWith ("[download] Downloading item "))
            {
                if (searchMode) return;
                itemIndex = line.fromFirstOccurrenceOf ("item ", false, false).getIntValue() - 1;
                itemCount = juce::jmax (1, line.fromLastOccurrenceOf (" of ", false, false).getIntValue());
                return;
            }
            if (line.startsWith ("[download] Destination:"))
            {
                if (searchMode) return;
                itemName = juce::File (line.fromFirstOccurrenceOf ("Destination:", false, false).trim()).getFileNameWithoutExtension();
                return;
            }
            if (line.startsWith ("[ExtractAudio]")) { setStatus (Converting, prog.load(), status (mp3 ? fr ("Conversion en MP3…") : fr ("Conversion en WAV…"))); return; }
            // « [download]  42.7% of 3.51MiB … »
            const int pc = line.indexOfChar ('%');
            if (line.startsWith ("[download]") && pc > 0)
            {
                int s = pc;
                while (s > 0 && (juce::CharacterFunctions::isDigit (line[s - 1]) || line[s - 1] == '.')) --s;
                const float v = line.substring (s, pc).getFloatValue();
                if (v >= 0.0f && v <= 100.0f)
                {
                    const float overall = ((float) itemIndex + v / 100.0f) / (float) juce::jmax (1, itemCount);
                    setStatus (Downloading, juce::jlimit (0.0f, 1.0f, overall), status (fr ("Téléchargement…")));
                }
            }
        }

        juce::String status (const juce::String& what) const
        {
            juce::String s = what;
            if (itemCount > 1) s = fr ("Titre ") + juce::String (itemIndex + 1) + "/" + juce::String (itemCount) + "  ·  " + s;
            if (itemName.isNotEmpty()) s << "  " << itemName.substring (0, 60);
            return s;
        }

        static juce::String lastErrorLine (const juce::String& tail)
        {
            juce::StringArray lines; lines.addLines (tail);
            for (int i = lines.size(); --i >= 0;)
                if (lines[i].contains ("ERROR")) return lines[i].fromFirstOccurrenceOf ("ERROR:", false, false).trim();
            return {};
        }

        // arguments communs ; outTemplate = modèle de nom (dans le dossier Variant Téléchargements)
        juce::StringArray baseArgs (const juce::File& pathFile, const juce::String& outTemplate, bool withFfmpeg) const
        {
            juce::StringArray a { tool().getFullPathName(), "--no-playlist", "--newline", "--no-mtime", "--encoding", "utf-8", "--no-colors",
                                  "--ignore-errors", "-P", outDir().getFullPathName(), "-o", outTemplate,
                                  "--print-to-file", "after_move:filepath", pathFile.getFullPathName() };
            if (withFfmpeg)
            {
                // meilleure qualité disponible, convertie : WAV 24 bits (rien n'est perdu) ou MP3 320 kbps
                a.addArray ({ "-f", "bestaudio/best", "--ffmpeg-location", ffmpegDir().getFullPathName(), "-x" });
                if (mp3) a.addArray ({ "--audio-format", "mp3", "--audio-quality", "320K", "--embed-metadata" });
                else     a.addArray ({ "--audio-format", "wav", "--postprocessor-args", "ExtractAudio:-c:a pcm_s24le" });
            }
            else a.addArray ({ "-f", "bestaudio[ext=m4a]/bestaudio[acodec^=mp4a]/bestaudio[ext=mp3]/bestaudio", "--no-part" });
            if (denoExe().existsAsFile()) a.addArray ({ "--js-runtimes", "deno:" + denoExe().getFullPathName() });
            return a;
        }

        // sans ffmpeg (installation impossible) : conversion par le système, comme avant
        bool convertLegacy (const juce::File& got, const juce::File& dest, juce::String& err)
        {
            if (mp3 && got.hasFileExtension ("mp3")) return got.copyFileTo (dest);
            juce::AudioBuffer<float> audio;
            double rate = 44100.0;
            if (! mediaconv::decode (got, audio, rate, err)) return false;
            if (mp3) return mediaconv::writeMp3 (dest, audio, rate, 320, err);
            dest.deleteFile();
            std::unique_ptr<juce::OutputStream> os (dest.createOutputStream().release());
            juce::WavAudioFormat wav;
            if (os == nullptr) return false;
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rate, (unsigned int) audio.getNumChannels(), 24, {}, 0));
            if (w == nullptr) return false;
            os.release();
            return w->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
        }

        // une passe de l'outil ; renvoie les fichiers obtenus
        juce::StringArray runOnce (const juce::StringArray& targets, const juce::String& outTemplate, bool withFfmpeg, juce::String& tail, int& code,
                                   const juce::StringArray& extra)
        {
            const auto tmp = toolsDir().getChildFile ("tmp").getChildFile (juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
            tmp.createDirectory();
            const auto pathFile = tmp.getChildFile ("path.txt");
            auto args = baseArgs (pathFile, outTemplate, withFfmpeg);
            args.addArray (extra);
            args.addArray (targets);
            tail.clear();
            code = runTool (args, tail);
            juce::StringArray got, lines;
            lines.addLines (pathFile.loadFileAsString());
            for (auto& l : lines) if (l.trim().isNotEmpty() && juce::File (l.trim()).existsAsFile()) got.addIfNotAlreadyThere (l.trim());
            tmp.deleteRecursively();
            return got;
        }

        // ---- Spotify : trouver la bonne source audio (Spotify chiffre ses fichiers : le même morceau est pris sur YouTube)
        // YouTube ne renvoie RIEN quand la recherche contient un gros mot (« Fuck Mon Ordinateur ») :
        // on essaie plusieurs recherches (complète, sans gros mots, artiste seul…) et on garde le résultat le plus proche.
        static juce::String plain (const juce::String& s)
        {
            juce::String o;
            for (auto c : juce::String (s).toLowerCase()) o << (juce::CharacterFunctions::isLetterOrDigit (c) ? c : (juce::juce_wchar) ' ');
            return o.trim();
        }
        static juce::String noSwear (const juce::String& s)
        {
            static const char* bad[] = { "fuck", "fucking", "fucked", "shit", "bitch", "bitches", "nigga", "niggas", "pussy", "dick", "cock", "cunt", "ass", "motherfucker", "putain", "merde", "salope", "pute", "bite", "connard", "enculé", "nique", "niquer" };
            juce::StringArray w; w.addTokens (s, " ", "");
            juce::StringArray keep;
            for (auto& x : w)
            {
                const auto l = plain (x);
                bool isBad = x.containsChar ('*');
                for (auto* b : bad) if (l == juce::String::fromUTF8 (b)) isBad = true;
                if (! isBad) keep.add (x);
            }
            return keep.joinIntoString (" ");
        }
        struct Cand { juce::String id, title, channel; int seconds = 0; };
        std::vector<Cand> searchYouTube (const juce::String& query)
        {
            std::vector<Cand> out;
            juce::StringArray a { tool().getFullPathName(), "--flat-playlist", "--no-warnings", "--encoding", "utf-8", "--no-colors",
                                  "--print", "VRES %(id)s :|: %(duration)s :|: %(channel)s :|: %(title)s" };
            if (denoExe().existsAsFile()) a.addArray ({ "--js-runtimes", "deno:" + denoExe().getFullPathName() });
            a.add ("ytsearch8:" + query);
            juce::String tail;
            runTool (a, tail);
            juce::StringArray lines; lines.addLines (tail);
            for (auto& l : lines)
            {
                if (! l.startsWith ("VRES ")) continue;
                juce::StringArray f;   // « VRES id :|: durée :|: chaîne :|: titre » (une tabulation serait coupée en route sous Windows)
                auto rest = l.substring (5);
                while (rest.contains (" :|: ")) { f.add (rest.upToFirstOccurrenceOf (" :|: ", false, false).trim()); rest = rest.fromFirstOccurrenceOf (" :|: ", false, false); }
                f.add (rest.trim());
                if (f.size() < 4 || f[0].length() != 11) continue;
                Cand c; c.id = f[0]; c.seconds = (int) f[1].getDoubleValue(); c.channel = f[2]; c.title = f.joinIntoString (" ", 3);
                out.push_back (c);
            }
            return out;
        }
        static int score (const Track& t, const Cand& c)
        {
            const auto ct = plain (c.title + " " + c.channel);
            int sc = 0;
            if (t.seconds > 0 && c.seconds > 0)
            {
                const int d = std::abs (t.seconds - c.seconds);
                sc += d <= 3 ? 40 : d <= 8 ? 30 : d <= 15 ? 15 : d <= 40 ? -10 : -60;
            }
            juce::StringArray tw; tw.addTokens (plain (noSwear (t.title)), " ", ""); tw.removeEmptyStrings();
            int hit = 0;
            for (auto& w : tw) if (ct.contains (w)) ++hit;
            sc += tw.isEmpty() ? 0 : 30 * hit / tw.size();
            juce::StringArray aw; aw.addTokens (plain (t.artist.upToFirstOccurrenceOf (",", false, false)), " ", ""); aw.removeEmptyStrings();
            int ah = 0;
            for (auto& w : aw) if (ct.contains (w)) ++ah;
            sc += aw.isEmpty() ? 0 : 20 * ah / aw.size();
            if (c.channel.endsWith (" - Topic")) sc += 12;   // audio officiel (YouTube Music)
            const auto tt = plain (t.title);
            for (auto* bad : { "live", "remix", "cover", "karaoke", "instrumental", "slowed", "sped", "nightcore", "reverb", "8d", "lyrics", "1 hour", "full album", "reaction" })
                if (ct.contains (bad) && ! tt.contains (bad)) sc -= 25;
            return sc;
        }
        // les meilleurs résultats YouTube, du plus sûr au moins sûr (vide = rien de ressemblant)
        bool searchUpdated = false;
        juce::StringArray findSources (const Track& t)
        {
            const auto first = t.artist.upToFirstOccurrenceOf (",", false, false).trim();
            juce::StringArray queries;
            queries.add (first + " " + t.title);
            queries.add (noSwear (first + " " + t.title));
            queries.add (t.artist.replace (",", "") + " " + noSwear (t.title));
            queries.add (first + " " + noSwear (t.title) + " audio");
            if (noSwear (t.title) != t.title) queries.add (t.artist.replace (",", ""));   // titre avec gros mots : artistes seuls
            queries.removeDuplicates (true);
            std::map<juce::String, int> best;   // id -> score
            int found = 0, top = -1000;
            for (int qi = 0; qi < queries.size(); ++qi)
            {
                const auto& q = queries[qi];
                if (threadShouldExit() || q.trim().isEmpty()) continue;
                auto cands = searchYouTube (q);
                if (cands.empty() && found == 0 && qi == 0 && ! searchUpdated)
                {
                    // rien du tout : l'outil est peut-être dépassé -> mise à jour puis nouvel essai
                    searchUpdated = true;
                    juce::String t2;
                    runTool ({ tool().getFullPathName(), "-U" }, t2);
                    if (! denoExe().existsAsFile()) installDeno();
                    cands = searchYouTube (q);
                }
                found += (int) cands.size();
                for (auto& c : cands)
                {
                    const int sc = score (t, c);
                    best[c.id] = juce::jmax (sc, best.count (c.id) ? best[c.id] : -1000);
                    top = juce::jmax (top, sc);
                }
                if (top >= 70 && qi >= 1) break;   // assez sûr (et au moins une recherche sans gros mots faite : si la 1re version est bloquée, il y a d'autres choix)
            }
            std::vector<std::pair<int, juce::String>> v;
            for (auto& [id, sc] : best) if (sc >= 25) v.push_back ({ sc, id });
            std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.first > b.first; });
            juce::StringArray out;
            for (size_t k = 0; k < v.size() && k < 4; ++k) out.add (v[k].second);
            return out;
        }

        void run() override
        {
            if (url.isEmpty()) { fail (fr ("Colle d'abord un lien")); return; }
            if (! (url.startsWithIgnoreCase ("http://") || url.startsWithIgnoreCase ("https://") || url.startsWithIgnoreCase ("spotify:")))
                url = "https://" + url;
            if (! tool().existsAsFile() && ! installTool()) return;
            if (threadShouldExit()) return;
            const bool withFfmpeg = ffmpegExe().existsAsFile() || installFfmpeg();
            if (threadShouldExit()) return;
            outDir().createDirectory();

            // ---- ce qu'il faut télécharger
            std::vector<Track> tracks;
            juce::String listName;
            if (isSpotify (url))
            {
                setStatus (Resolving, -1.0f, fr ("Lecture du lien Spotify…"));
                juce::String err;
                tracks = spotifyTracks (url, listName, err);
                if (tracks.empty()) { fail (err); return; }
                if (const int cap = grabMax(); cap > 0)
                    tracks.resize ((size_t) juce::jmin ((int) tracks.size(), cap));   // outil de dev : limiter un test
            }
            if (threadShouldExit()) return;

            const auto sub = listName.isNotEmpty() ? fileSafe (listName) + "/" : juce::String();
            { const juce::ScopedLock l (lock); folder = sub.isNotEmpty() ? outDir().getChildFile (fileSafe (listName)) : outDir(); }
            juce::StringArray files, notFound;
            juce::String lastErr;
            bool updated = false;

            // une passe ; si elle ne donne rien : mise à jour de l'outil (+ moteur JavaScript pour YouTube) et nouvel essai
            auto attempt = [&] (const juce::StringArray& targets, const juce::String& tpl, const juce::StringArray& extra) -> juce::StringArray
            {
                juce::String tail;
                int code = 0;
                auto got = runOnce (targets, tpl, withFfmpeg, tail, code, extra);
                if (code == -1 || threadShouldExit()) return {};
                // (pas pour une erreur connue : âge, privé, pays… une mise à jour n'y change rien)
                const auto errLine = lastErrorLine (tail);
                if (got.isEmpty() && ! updated && errLine.isNotEmpty() && friendlyError (errLine) == errLine.substring (0, 140))
                {
                    updated = true;
                    setStatus (Downloading, -1.0f, fr ("Mise à jour de l'outil et nouvel essai…"));
                    juce::String t2;
                    runTool ({ tool().getFullPathName(), "-U" }, t2);
                    if (! denoExe().existsAsFile() && (isYouTube (url) || isSpotify (url))) installDeno();
                    if (threadShouldExit()) return {};
                    got = runOnce (targets, tpl, withFfmpeg, tail, code, extra);
                }
                if (got.isEmpty() && lastErrorLine (tail).isNotEmpty()) lastErr = lastErrorLine (tail);
                return got;
            };

            if (! tracks.empty())
            {
                itemCount = (int) tracks.size();
                searchMode = true;
                for (int k = 0; k < (int) tracks.size() && ! threadShouldExit(); ++k)
                {
                    const auto& t = tracks[(size_t) k];
                    itemIndex = k;
                    itemName = t.title;
                    setStatus (Downloading, (float) k / (float) itemCount, status (fr ("Spotify : recherche du morceau…")));
                    const auto tpl = sub + fileSafe (t.name()) + ".%(ext)s";
                    juce::StringArray got;
                    const auto sources = findSources (t);
                    if (sources.isEmpty()) notFound.add (t.name());
                    // la meilleure ; si elle est bloquée (âge, pays, supprimée…), la suivante
                    for (int si = 0; si < sources.size() && got.isEmpty() && ! threadShouldExit(); ++si)
                    {
                        if (si > 0) setStatus (Downloading, (float) k / (float) itemCount, status (fr ("Spotify : recherche du morceau…")));
                        got = attempt ({ "https://www.youtube.com/watch?v=" + sources[si] }, tpl, {});
                    }
                    if (got.size() > 0 && sources.size() > 1) lastErr.clear();
                    files.addArray (got);
                }
            }
            else
            {
                // lien direct (titre, vidéo, playlist, album SoundCloud…) : une liste va dans son propre dossier
                setStatus (Downloading, 0.0f, fr ("Téléchargement…"));
                files = attempt ({ url }, "%(playlist_title&{}/|)s%(title).150B.%(ext)s", {});
                if (files.size() > 1) { const juce::ScopedLock l (lock); folder = juce::File (files[0]).getParentDirectory(); }
            }
            if (threadShouldExit()) return;
            if (files.isEmpty() && notFound.size() > 0 && lastErr.isEmpty())
            {
                fail (fr ("Morceau introuvable sur YouTube : ") + notFound[0].substring (0, 80));
                return;
            }
            if (files.isEmpty())
            {
                fail (fr ("Téléchargement impossible") + (lastErr.isNotEmpty() ? " : " + friendlyError (lastErr) : juce::String (fr (" (lien privé, supprimé ou non pris en charge ?)"))));
                return;
            }

            // sans ffmpeg : conversion des fichiers reçus (WAV 24 bits / MP3 320 kbps)
            if (! withFfmpeg)
            {
                juce::StringArray conv;
                for (auto& f : files)
                {
                    if (threadShouldExit()) return;
                    const juce::File got (f);
                    setStatus (Converting, -1.0f, mp3 ? fr ("Conversion en MP3…") : fr ("Conversion en WAV…"));
                    const auto dest = got.withFileExtension (mp3 ? "mp3" : "wav").getNonexistentSibling (true);
                    juce::String err;
                    if (convertLegacy (got, dest, err)) { got.deleteFile(); conv.add (dest.getFullPathName()); }
                    else lastErr = err;
                }
                files = conv;
                if (files.isEmpty()) { fail (fr ("Conversion impossible") + (lastErr.isNotEmpty() ? " : " + lastErr : juce::String())); return; }
            }
            { const juce::ScopedLock l (lock); results = files; }
            setStatus (Done, 1.0f, files.size() > 1 ? juce::String (files.size()) + fr (" sons dans ") + resultFolder().getFileName()
                                                    : juce::File (files[0]).getFileName());
        }
    };
}

// Barre « Télécharger depuis un lien » (en haut du Sampler)
class LinkGrabBar : public juce::Component, private juce::Timer
{
public:
    explicit LinkGrabBar (VariantProcessor& p) : proc (p)
    {
        addAndMakeVisible (urlBox);
        urlBox.setTextToShowWhenEmpty (fr ("Colle un lien YouTube, SoundCloud ou Spotify (titre, album ou playlist)…"), Palette::dim);
        urlBox.setFont (uiFont (15.0f));
        urlBox.setIndents (10, 0);
        urlBox.setJustification (juce::Justification::centredLeft);
        urlBox.setColour (juce::TextEditor::backgroundColourId, Palette::bg.withAlpha (0.6f));
        urlBox.setColour (juce::TextEditor::outlineColourId, Palette::line);
        urlBox.setColour (juce::TextEditor::focusedOutlineColourId, Palette::peach);
        urlBox.setColour (juce::TextEditor::textColourId, Palette::text);
        urlBox.onReturnKey = [this] { startDownload(); };

        addAndMakeVisible (paste);
        paste.setTooltip (fr ("Colle le lien copié"));
        paste.onClick = [this] { urlBox.setText (juce::SystemClipboard::getTextFromClipboard().trim(), false); };

        for (auto* b : { &wav, &mp3 })
        {
            addAndMakeVisible (b);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (7731);
            b->setColour (juce::TextButton::buttonOnColourId, Palette::peach);
            b->setColour (juce::TextButton::textColourOnId, Palette::bg);
        }
        wav.setTooltip (fr ("WAV 24 bits : qualité maximale, le mieux pour sampler"));
        mp3.setTooltip (fr ("MP3 320 kbps : fichier plus léger, même qualité à l'oreille"));
        (library::settings().getBoolValue ("grabMp3", false) ? mp3 : wav).setToggleState (true, juce::dontSendNotification);
        mp3.onClick = wav.onClick = [this] { library::settings().setValue ("grabMp3", mp3.getToggleState()); };

        addAndMakeVisible (go);
        go.setColour (juce::TextButton::buttonColourId, Palette::peach);
        go.setColour (juce::TextButton::textColourOffId, Palette::bg);
        go.getProperties().set ("primary", true);   // refonte : l'action principale de la barre
        go.onClick = [this] { if (job.isThreadRunning()) job.cancel(), job.reset(), refresh(); else startDownload(); };

        addChildComponent (chip);
        addChildComponent (bpmToFl);
        addChildComponent (folder);
        bpmToFl.setColour (juce::TextButton::buttonColourId, Palette::peach.withAlpha (0.25f));
        bpmToFl.setTooltip (fr ("Un plugin ne peut pas changer le tempo de FL lui-même : le BPM est copié, colle-le dans le tempo de FL (clic droit sur le tempo > saisir la valeur, puis Ctrl+V). Ou active « Stretch » plus bas pour caler le sample sur le tempo de FL."));
        bpmToFl.onClick = [this]
        {
            const double b = proc.sliceBpm.load();
            if (b <= 0.0) return;
            juce::SystemClipboard::copyTextToClipboard (juce::String (b, b == std::round (b) ? 0 : 2));
            note = fr ("BPM copié : dans FL, clic droit sur le tempo > saisir la valeur, puis Ctrl+V");
            noteTime = juce::Time::getMillisecondCounter();
            repaint();
        };
        folder.setTooltip (fr ("Ouvre le dossier Variant Téléchargements"));
        folder.onClick = [this]
        {
            const auto f = job.file();
            if (job.fileCount() == 1 && f.existsAsFile()) f.revealToUser();
            else if (const auto d = job.resultFolder(); d.isDirectory()) d.startAsProcess();
            else { grab::outDir().createDirectory(); grab::outDir().startAsProcess(); }
        };
        refresh();
        startTimerHz (10);
    }
    ~LinkGrabBar() override { job.cancel(); }

    static constexpr int preferredHeight = 84;

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (Palette::panel2.withAlpha (0.7f));
        dz::fillRR (g, r, 10.0f);
        g.setColour (Palette::peach.withAlpha (0.35f));
        dz::drawRR (g, r, 10.0f, 1.0f);

        // pastilles des sites pris en charge
        auto ic = iconArea.toFloat();
        const juce::Colour cols[] = { juce::Colour (0xffff3b3b), juce::Colour (0xffff7a1a), juce::Colour (0xff1ed760) };
        const float d = juce::jmin (ic.getHeight() - 8.0f, 22.0f);
        for (int i = 0; i < 3; ++i)
        {
            auto c = juce::Rectangle<float> (d, d).withCentre ({ ic.getX() + d * 0.5f + 2.0f + (float) i * (d + 4.0f), ic.getCentreY() });
            g.setColour (cols[i]); g.fillEllipse (c);
            g.setColour (juce::Colours::white);
            if (i == 0) { juce::Path t; t.addTriangle (c.getCentreX() - d * 0.16f, c.getCentreY() - d * 0.22f, c.getCentreX() - d * 0.16f, c.getCentreY() + d * 0.22f, c.getCentreX() + d * 0.24f, c.getCentreY()); g.fillPath (t); }
            else if (i == 1) for (int k = 0; k < 4; ++k) g.fillRect (c.getX() + d * (0.24f + 0.14f * k), c.getCentreY() - d * (0.06f + 0.05f * k), d * 0.08f, d * (0.18f + 0.1f * k));
            else for (int k = 0; k < 3; ++k) g.fillRect (c.getX() + d * 0.26f, c.getY() + d * (0.32f + 0.15f * k), d * (0.48f - 0.08f * k), d * 0.07f);
        }

        // ligne d'état : barre de progression + texte
        auto s = statusArea.toFloat();
        const int state = job.state();
        juce::String text = job.message();
        juce::Colour col = Palette::dim;
        if (state == grab::Job::Idle) text = design::on() ? juce::String() : fr ("Le son arrive dans le Sampler (tempo et tonalité détectés) et dans Documents\\Variant Téléchargements.");
        if (state == grab::Job::Failed) col = juce::Colour (0xffff6b6b);
        if (state == grab::Job::Done)
        {
            col = Palette::text;
            const double b = proc.sliceBpm.load();
            text = juce::String::fromUTF8 ("✓ ") + text + (b > 0.0 ? juce::String::fromUTF8 ("  ·  ") + juce::String (b, b == std::round (b) ? 0 : 1) + " BPM" : juce::String());
        }
        if (note.isNotEmpty() && juce::Time::getMillisecondCounter() - noteTime < 7000) { text = note; col = Palette::peach; }
        if (job.isThreadRunning())
        {
            auto bar = s.removeFromLeft (juce::jmin (220.0f, s.getWidth() * 0.35f)).withSizeKeepingCentre (juce::jmin (220.0f, s.getWidth() * 0.35f), 8.0f);
            g.setColour (Palette::bg); dz::fillRR (g, bar, 4.0f);
            g.setColour (Palette::peach);
            const float pr = job.progress();
            if (pr >= 0.0f) dz::fillRR (g, bar.withWidth (juce::jmax (8.0f, bar.getWidth() * pr)), 4.0f);
            else
            {
                const float t = (float) std::fmod (juce::Time::getMillisecondCounterHiRes() / 900.0, 1.0);
                dz::fillRR (g, bar.withWidth (bar.getWidth() * 0.3f).withX (bar.getX() + bar.getWidth() * 0.7f * t), 4.0f);
            }
            s.removeFromLeft (10.0f);
            if (pr >= 0.0f) text << "  " << juce::String (juce::roundToInt (pr * 100.0f)) << " %";
            col = Palette::text;
        }
        g.setColour (col);
        g.setFont (uiFont (13.5f, state == grab::Job::Done ? juce::Font::bold : juce::Font::plain));
        g.drawFittedText (text, s.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (10, 8);
        auto top = r.removeFromTop (34);
        iconArea = top.removeFromLeft (84);
        go.setBounds (top.removeFromRight (132)); top.removeFromRight (8);
        mp3.setBounds (top.removeFromRight (54)); top.removeFromRight (2);
        wav.setBounds (top.removeFromRight (54)); top.removeFromRight (8);
        paste.setBounds (top.removeFromRight (70)); top.removeFromRight (6);
        urlBox.setBounds (top);
        r.removeFromTop (6);
        auto bottom = r;
        if (chip.isVisible())
        {
            folder.setBounds (bottom.removeFromRight (82)); bottom.removeFromRight (6);
            bpmToFl.setBounds (bottom.removeFromRight (150)); bottom.removeFromRight (6);
            chip.setBounds (bottom.removeFromRight (160)); bottom.removeFromRight (10);
        }
        statusArea = bottom;
    }

private:
    VariantProcessor& proc;
    grab::Job job;
    juce::TextEditor urlBox;
    juce::TextButton paste { fr ("Coller") }, wav { "WAV" }, mp3 { "MP3" }, go { fr ("Télécharger") },
                     bpmToFl { fr ("BPM vers FL") }, folder { fr ("Dossier") };
    DragChip chip { "Glisser dans FL", Palette::peach, [this] { return job.file(); } };
    juce::Rectangle<int> iconArea, statusArea;
    int lastState = -1;
    juce::String note;
    juce::uint32 noteTime = 0;

    void startDownload()
    {
        const auto u = urlBox.getText().trim();
        if (u.isEmpty()) { note = fr ("Colle d'abord un lien (Ctrl+V dans le champ, ou bouton Coller)"); noteTime = juce::Time::getMillisecondCounter(); repaint(); return; }
        note.clear();
        job.start (u, mp3.getToggleState());
        refresh();
    }

    void refresh()
    {
        const bool running = job.isThreadRunning();
        go.setButtonText (running ? fr ("Annuler") : fr ("Télécharger"));
        go.getProperties().set ("primary", ! running);
        go.setColour (juce::TextButton::buttonColourId, running ? Palette::panel2 : Palette::peach.withAlpha (0.45f));
        go.setColour (juce::TextButton::textColourOffId, Palette::text);
        const bool done = job.state() == grab::Job::Done && job.file().existsAsFile();
        const double b = proc.sliceBpm.load();
        bpmToFl.setButtonText (b > 0.0 ? fr ("FL à ") + juce::String (b, b == std::round (b) ? 0 : 1) + " BPM" : fr ("BPM vers FL"));
        bpmToFl.setEnabled (b > 0.0);
        if (chip.isVisible() != done) { chip.setVisible (done); bpmToFl.setVisible (done); folder.setVisible (done); resized(); }
        repaint();
    }

    void timerCallback() override
    {
        const int s = job.state();
        if (s != lastState)
        {
            if (s == grab::Job::Done)   // arrivé : direct dans le Sampler (tempo + tonalité analysés)
                if (const auto f = job.file(); f.existsAsFile()) proc.loadSliceFile (f);
            lastState = s;
        }
        refresh();
    }
};
