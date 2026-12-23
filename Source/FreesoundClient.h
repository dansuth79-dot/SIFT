#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_cryptography/juce_cryptography.h>
#include <functional>

/** One Freesound search result. */
struct SoundInfo
{
    int id = 0;
    juce::String name, user, type, license, url, tonality, note, previewUrl;
    double duration = 0.0, bpm = 0.0;
    int bitdepth = 0, samplerate = 0;

    juce::File preview, original;
    bool downloading = false, previewFailed = false;
    juce::Array<float> peaks;   // 0..1, for the mini waveform

    juce::String licenceShort() const;
    juce::String licenceNote() const;
    juce::String formatText() const;
    bool hasOriginal() const          { return original.existsAsFile(); }
    juce::File playable() const       { return original.existsAsFile() ? original : preview; }
};

struct SearchFilters
{
    juce::String query;
    double maxLength = 10.0;            // seconds, 0 = any
    bool lossless = true, commercialSafe = false;
    int bpmMin = 0, bpmMax = 0;         // 0 = any
    juce::String tonality, note;        // "C minor", "C#"; empty = any
    juce::String kind = "any";          // any / loop / oneshot
    int count = 40;
    int page = 1;                       // Freesound result page (1-based)
};

/** Talks to the Freesound API. Every call blocks: run them on background threads. */
class FreesoundClient
{
public:
    struct Config
    {
        juce::String clientId, apiKey, redirect = "http://localhost:8765/callback";
        juce::String apiBase = "https://freesound.org/apiv2";
    };

    struct Result
    {
        bool ok = false;
        juce::String error;
        static Result good()                          { return { true, {} }; }
        static Result bad (const juce::String& e)     { return { false, e }; }
    };

    explicit FreesoundClient (const juce::File& dataFolder);

    Result search (const Config&, const SearchFilters&, juce::Array<SoundInfo>& out, int& total);
    bool downloadFile (const juce::String& url, const juce::File& dst, const juce::String& headers = {});

    /** Opens the browser login. With a localhost callback it waits for the
        redirect itself; otherwise sets needsCode so the user can paste it. */
    Result login (const Config&, std::function<bool()> shouldStop, bool& needsCode);
    Result finishLogin (const Config&, const juce::String& code);
    Result fetchUsername (const Config&, juce::String& username);
    Result downloadOriginal (const Config&, int soundId, const juce::File& folder, juce::File& outFile);

    bool isLoggedIn() const;
    void logout();
    juce::File getTokenFile() const   { return tokenFile; }

private:
    juce::String accessToken (const Config&, Result& r);
    Result exchange (const Config&, juce::StringPairArray params);

    juce::File tokenFile, pendingFile;
    juce::CriticalSection tokenLock;
};
