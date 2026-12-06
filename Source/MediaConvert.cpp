#include "MediaConvert.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <mfapi.h>
 #include <mfidl.h>
 #include <mfreadwrite.h>
 #include <mferror.h>
 #pragma comment (lib, "mfplat.lib")
 #pragma comment (lib, "mfreadwrite.lib")
 #pragma comment (lib, "mfuuid.lib")
 #pragma comment (lib, "ole32.lib")

namespace
{
    template <typename T> struct Com
    {
        T* p = nullptr;
        ~Com() { if (p) p->Release(); }
        T** operator&() { return &p; }
        T* operator->() const { return p; }
        operator T*() const { return p; }
    };

    // COM + Media Foundation pour la durée d'un appel (fil de travail)
    struct MfScope
    {
        bool com = false, mf = false;
        MfScope()
        {
            const HRESULT h = CoInitializeEx (nullptr, COINIT_MULTITHREADED);
            com = SUCCEEDED (h);
            mf = SUCCEEDED (MFStartup (MF_VERSION, MFSTARTUP_LITE));
        }
        ~MfScope() { if (mf) MFShutdown(); if (com) CoUninitialize(); }
    };

    juce::String hr (const char* what, HRESULT h) { return juce::String (what) + " (0x" + juce::String::toHexString ((int) h) + ")"; }
}

namespace mediaconv
{
    bool decode (const juce::File& in, juce::AudioBuffer<float>& out, double& rate, juce::String& err)
    {
        MfScope scope;
        if (! scope.mf) { err = "Media Foundation indisponible"; return false; }

        Com<IMFSourceReader> reader;
        HRESULT h = MFCreateSourceReaderFromURL (in.getFullPathName().toWideCharPointer(), nullptr, &reader);
        if (FAILED (h)) { err = hr ("lecture impossible", h); return false; }

        const DWORD stream = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM;
        reader->SetStreamSelection ((DWORD) MF_SOURCE_READER_ALL_STREAMS, FALSE);
        reader->SetStreamSelection (stream, TRUE);

        Com<IMFMediaType> want;
        MFCreateMediaType (&want);
        want->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        want->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_Float);
        h = reader->SetCurrentMediaType (stream, nullptr, want);
        if (FAILED (h)) { err = hr ("format non pris en charge", h); return false; }

        Com<IMFMediaType> got;
        reader->GetCurrentMediaType (stream, &got);
        UINT32 ch = 2, sr = 44100;
        got->GetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, &ch);
        got->GetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, &sr);
        if (ch == 0 || sr == 0) { err = "format audio inconnu"; return false; }

        std::vector<float> inter;
        inter.reserve ((size_t) sr * ch * 240);
        for (;;)
        {
            DWORD flags = 0;
            Com<IMFSample> sample;
            h = reader->ReadSample (stream, 0, nullptr, &flags, nullptr, &sample);
            if (FAILED (h)) { err = hr ("erreur de lecture", h); return false; }
            if (flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
            if (sample == nullptr) continue;
            Com<IMFMediaBuffer> buf;
            if (FAILED (sample->ConvertToContiguousBuffer (&buf))) continue;
            BYTE* data = nullptr; DWORD len = 0;
            if (SUCCEEDED (buf->Lock (&data, nullptr, &len)))
            {
                const auto* f = reinterpret_cast<const float*> (data);
                inter.insert (inter.end(), f, f + len / sizeof (float));
                buf->Unlock();
            }
            if (inter.size() > (size_t) sr * ch * 60 * 20) break;   // 20 min max
        }

        const int chans = (int) juce::jlimit (1u, 2u, ch);
        const int frames = (int) (inter.size() / ch);
        if (frames <= 0) { err = "fichier vide"; return false; }
        out.setSize (chans, frames);
        for (int c = 0; c < chans; ++c)
        {
            float* d = out.getWritePointer (c);
            for (int i = 0; i < frames; ++i) d[i] = inter[(size_t) i * ch + (size_t) c];
        }
        rate = (double) sr;
        return true;
    }

    bool writeMp3 (const juce::File& outFile, const juce::AudioBuffer<float>& src, double rate, int kbps, juce::String& err)
    {
        MfScope scope;
        if (! scope.mf) { err = "Media Foundation indisponible"; return false; }

        // l'encodeur MP3 de Windows accepte 32 / 44,1 / 48 kHz en 16 bits
        juce::AudioBuffer<float> b;
        int sr = (int) rate;
        if (sr != 44100 && sr != 48000 && sr != 32000)
        {
            const double ratio = rate / 44100.0;
            const int n = (int) (src.getNumSamples() / ratio);
            b.setSize (src.getNumChannels(), n);
            for (int c = 0; c < src.getNumChannels(); ++c)
            {
                juce::LagrangeInterpolator li;
                li.process (ratio, src.getReadPointer (c), b.getWritePointer (c), n);
            }
            sr = 44100;
        }
        else b.makeCopyOf (src);

        const UINT32 ch = (UINT32) juce::jlimit (1, 2, b.getNumChannels());
        outFile.deleteFile();

        Com<IMFSinkWriter> writer;
        HRESULT h = MFCreateSinkWriterFromURL (outFile.getFullPathName().toWideCharPointer(), nullptr, nullptr, &writer);
        if (FAILED (h)) { err = hr ("création du MP3 impossible", h); return false; }

        Com<IMFMediaType> outType;
        MFCreateMediaType (&outType);
        outType->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        outType->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_MP3);
        outType->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, ch);
        outType->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, (UINT32) sr);
        outType->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, (UINT32) (juce::jlimit (64, 320, kbps) * 1000 / 8));
        DWORD idx = 0;
        h = writer->AddStream (outType, &idx);
        if (FAILED (h)) { err = hr ("encodeur MP3 absent", h); return false; }

        Com<IMFMediaType> inType;
        MFCreateMediaType (&inType);
        inType->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        inType->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_PCM);
        inType->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, ch);
        inType->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, (UINT32) sr);
        inType->SetUINT32 (MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
        inType->SetUINT32 (MF_MT_AUDIO_BLOCK_ALIGNMENT, ch * 2);
        inType->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, (UINT32) sr * ch * 2);
        h = writer->SetInputMediaType (idx, inType, nullptr);
        if (FAILED (h)) { err = hr ("format refusé par l'encodeur", h); return false; }
        h = writer->BeginWriting();
        if (FAILED (h)) { err = hr ("écriture impossible", h); return false; }

        const int total = b.getNumSamples();
        const int chunk = sr / 10;
        for (int pos = 0; pos < total; pos += chunk)
        {
            const int n = juce::jmin (chunk, total - pos);
            Com<IMFMediaBuffer> buf;
            if (FAILED (MFCreateMemoryBuffer ((DWORD) (n * (int) ch * 2), &buf))) { err = "mémoire"; return false; }
            BYTE* data = nullptr;
            buf->Lock (&data, nullptr, nullptr);
            auto* s16 = reinterpret_cast<juce::int16*> (data);
            for (int i = 0; i < n; ++i)
                for (UINT32 c = 0; c < ch; ++c)
                {
                    const float v = juce::jlimit (-1.0f, 1.0f, b.getSample ((int) juce::jmin<UINT32> (c, (UINT32) b.getNumChannels() - 1), pos + i));
                    s16[(size_t) i * ch + c] = (juce::int16) std::lround (v * 32767.0f);
                }
            buf->Unlock();
            buf->SetCurrentLength ((DWORD) (n * (int) ch * 2));
            Com<IMFSample> smp;
            MFCreateSample (&smp);
            smp->AddBuffer (buf);
            smp->SetSampleTime ((LONGLONG) pos * 10000000LL / sr);
            smp->SetSampleDuration ((LONGLONG) n * 10000000LL / sr);
            h = writer->WriteSample (idx, smp);
            if (FAILED (h)) { err = hr ("erreur d'encodage", h); return false; }
        }
        h = writer->Finalize();
        if (FAILED (h)) { err = hr ("fin d'encodage impossible", h); return false; }
        return outFile.existsAsFile();
    }
}

#else   // Mac : lecture par JUCE (CoreAudio sait lire m4a / mp3), pas d'encodeur MP3

 #include <juce_audio_formats/juce_audio_formats.h>
namespace mediaconv
{
    bool decode (const juce::File& in, juce::AudioBuffer<float>& out, double& rate, juce::String& err)
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (in));
        if (r == nullptr) { err = "lecture impossible"; return false; }
        const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 1200.0));
        out.setSize ((int) juce::jlimit (1u, 2u, r->numChannels), n);
        r->read (&out, 0, n, 0, true, out.getNumChannels() > 1);
        rate = r->sampleRate;
        return n > 0;
    }
    bool writeMp3 (const juce::File&, const juce::AudioBuffer<float>&, double, int, juce::String& err) { err = "MP3 indisponible sur Mac"; return false; }
}
#endif
