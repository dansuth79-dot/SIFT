#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace juce;

static File siftDataFolder()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Switchkicker").getChildFile ("SIFT");
}

#if SIFT_DEMO_AUDIO
// Test builds only: drives processBlock without a sound card so the UI animates.
struct DemoClock : public Thread
{
    DemoClock (SiftProcessor& p) : Thread ("demo"), proc (p) { startThread(); }
    ~DemoClock() override { stopThread (1000); }
    void run() override
    {
        proc.prepareToPlay (44100.0, 512);
        AudioBuffer<float> buf (2, 512);
        MidiBuffer midi;
        while (! threadShouldExit()) { proc.processBlock (buf, midi); wait (11); }
    }
    SiftProcessor& proc;
};
static std::unique_ptr<DemoClock> demoClock;
#endif

SiftProcessor::SiftProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      dataFolder (siftDataFolder()),
      previewFolder (siftDataFolder().getChildFile ("previews")),
      client (siftDataFolder())
{
    formatManager.registerBasicFormats();

    addParameter (volume = new AudioParameterFloat (ParameterID { "volume", 1 }, "Output",
                                                    NormalisableRange<float> (-36.0f, 6.0f, 0.1f), 0.0f));

    PropertiesFile::Options o;
    o.applicationName = "SIFT";
    o.folderName = "Switchkicker";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    settings = std::make_unique<PropertiesFile> (o);

    previewFolder.createDirectory();

    // Already logged in from an earlier session but no username yet: look it up.
    if (client.isLoggedIn() && getUsername().isEmpty())
    {
        auto cfg = config();
        pool.addJob ([this, cfg]
        {
            String user;
            if (client.fetchUsername (cfg, user).ok && user.isNotEmpty())
                post ([this, user] { setSetting ("fsUser", user); sendChangeMessage(); });
        });
    }
   #if SIFT_DEMO_AUDIO
    demoClock = std::make_unique<DemoClock> (*this);
    if (auto* sc = std::getenv ("SIFT_SCALE"))
        Desktop::getInstance().setGlobalScaleFactor ((float) atof (sc));
   #endif
}


SiftProcessor::~SiftProcessor()
{
   #if SIFT_DEMO_AUDIO
    demoClock.reset();
   #endif
    *alive = false;
    loginCancel = true;
    pool.removeAllJobs (true, 8000);
}

void SiftProcessor::post (std::function<void()> fn)
{
    MessageManager::callAsync ([flag = alive, fn = std::move (fn)] { if (*flag) fn(); });
}

FreesoundClient::Config SiftProcessor::config() const
{
    FreesoundClient::Config c;
    // SIFT's own Freesound app ID (public by design - each user logs in with their own account).
    c.clientId = getSetting ("fsClient", "llbBx8JUR1BDbh1jZ95M");
    c.apiKey = getSetting ("fsKey");
    c.redirect = getSetting ("fsRedirect", "http://localhost:8765/callback");
    c.apiBase = getSetting ("fsApiBase", "https://freesound.org/apiv2");   // override only for testing
    return c;
}

String SiftProcessor::getSetting (const String& key, const String& fallback) const { return settings->getValue (key, fallback); }

void SiftProcessor::setSetting (const String& key, const var& v)
{
    settings->setValue (key, v);
    settings->saveIfNeeded();
}

File SiftProcessor::getDefaultFolder() const
{
    return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Switchkicker").getChildFile ("SIFT");
}

File SiftProcessor::getChosenFolder() const
{
    const auto path = getSetting ("dlFolder");
    return path.isNotEmpty() && File::isAbsolutePath (path) ? File (path) : getDefaultFolder();
}

void SiftProcessor::setChosenFolder (const File& f)
{
    setSetting ("dlFolder", f == File() || f == getDefaultFolder() ? String() : f.getFullPathName());
    sendChangeMessage();
}

File SiftProcessor::getDownloadRoot (bool& fellBack) const
{
    fellBack = false;
    auto chosen = getChosenFolder();
    if (chosen.isDirectory() || chosen.createDirectory().wasOk())
        if (chosen.hasWriteAccess())
            return chosen;

    fellBack = isCustomFolder();
    auto def = getDefaultFolder();
    def.createDirectory();
    return def;
}

static String folderNameFor (const String& query)
{
    auto name = File::createLegalFileName (query.trim()).replaceCharacter ('.', '_').trim();
    name = name.substring (0, 60).trim();
    return name.isNotEmpty() ? name : String ("Misc");
}

File SiftProcessor::getOutputFolder (bool& fellBack) const
{
    auto root = getDownloadRoot (fellBack);
    return usesSubfolders() && lastQuery.isNotEmpty() ? root.getChildFile (folderNameFor (lastQuery)) : root;
}

void SiftProcessor::setStatus (const String& s)
{
    status = s;
    sendChangeMessage();
}

int SiftProcessor::downloadsToday() const
{
    const auto today = Time::getCurrentTime().formatted ("%Y-%m-%d");
    return getSetting ("dlDate") == today ? getSetting ("dlCount", "0").getIntValue() : 0;
}

void SiftProcessor::countDownload()
{
    const auto today = Time::getCurrentTime().formatted ("%Y-%m-%d");
    const int n = downloadsToday() + 1;
    setSetting ("dlDate", today);
    setSetting ("dlCount", n);
}

//==============================================================================
void SiftProcessor::search (const SearchFilters& f)
{
    if (f.query.trim().isEmpty())
        return;

    auto cfg = config();
    if (! canSearch())
    {
        setStatus ("Log in to Freesound to start searching.");
        return;
    }

    const int gen = ++searchGen;
    searching = true;
    lastQuery = f.query.trim();
    lastFilters = f;
    page = 1;
    loadingMore = false;
    sounds.clear();
    selected = -1;
    totalResults = 0;
    loadSample ({});
    setStatus ("Searching Freesound for \"" + lastQuery + "\"...");

    pool.addJob ([this, cfg, f, gen]
    {
        Array<SoundInfo> found;
        int total = 0;
        auto r = client.search (cfg, f, found, total);

        post ([this, r, found, total, gen]
        {
            if (gen != searchGen)
                return;

            searching = false;
            if (! r.ok)
            {
                setStatus (r.error);
                return;
            }

            sounds = found;
            totalResults = total;

            prepareSounds (0, gen);

            if (sounds.isEmpty())
                setStatus ("Nothing found. Try other words or loosen the filters.");
            else
                setStatus (String (total) + " sounds for \"" + lastQuery + "\". Arrow up/down to audition, ENTER to get one."
                           + (total > sounds.size() ? " Scroll down for more." : ""));
        });
    });
}

void SiftProcessor::prepareSounds (int fromIndex, int gen)
{
    // reuse originals already downloaded (download folder, this search's subfolder, and the default folder)
    bool fb = false;
    Array<File> places { getDownloadRoot (fb), getOutputFolder (fb), getDefaultFolder() };
    for (int i = fromIndex; i < sounds.size(); ++i)
    {
        auto& s = sounds.getReference (i);
        for (auto& folder : places)
            if (folder.isDirectory() && s.original == File())
                for (auto& file : folder.findChildFiles (File::findFiles, false, "*__" + String (s.id) + ".*"))
                    if (! file.getFileName().endsWith (".part"))
                        s.original = file;

        if (s.previewUrl.isNotEmpty())
        {
            const int id = s.id;
            const auto url = s.previewUrl;
            pool.addJob ([this, gen, id, url] { loadPreviewAndPeaks (gen, id, url); });
        }
    }
}

void SiftProcessor::loadMore()
{
    if (! canLoadMore())
        return;

    auto cfg = config();
    auto f = lastFilters;
    f.page = page + 1;
    const int gen = searchGen;
    loadingMore = true;
    sendChangeMessage();

    pool.addJob ([this, cfg, f, gen]
    {
        Array<SoundInfo> found;
        int total = 0;
        auto r = client.search (cfg, f, found, total);

        post ([this, r, found, total, gen, f]
        {
            if (gen != searchGen)
                return;
            loadingMore = false;

            if (! r.ok)
            {
                totalResults = sounds.size();   // stop asking; the error explains why
                setStatus (r.error);
                return;
            }

            page = f.page;
            const int from = sounds.size();
            for (auto& s : found)
            {
                bool dup = false;
                for (auto& e : sounds) dup = dup || e.id == s.id;
                if (! dup) sounds.add (s);
            }
            if (found.isEmpty() || sounds.size() == from)
                totalResults = sounds.size();   // nothing new came back: treat as the end
            else
                totalResults = jmax (total, sounds.size());

            prepareSounds (from, gen);
            setStatus ("Showing " + String (sounds.size()) + " of " + String (totalResults) + " sounds for \"" + lastQuery + "\".");
        });
    });
}

void SiftProcessor::loadPreviewAndPeaks (int gen, int soundId, String url)
{
    if (gen != searchGen)
        return;

    const auto ext = url.fromLastOccurrenceOf (".", false, false).toLowerCase();
    auto file = previewFolder.getChildFile (String (soundId) + "." + (ext == "mp3" ? "mp3" : "ogg"));

    bool ok = file.existsAsFile() && file.getSize() > 0;
    if (! ok)
        ok = client.downloadFile (url, file);

    Array<float> peaks;
    if (ok)
    {
        if (std::unique_ptr<AudioFormatReader> reader { formatManager.createReaderFor (file) })
        {
            const int64 len = jmin (reader->lengthInSamples, (int64) (reader->sampleRate * 60.0));
            AudioBuffer<float> buf ((int) jmax (1u, reader->numChannels), (int) jmax ((int64) 1, len));
            reader->read (&buf, 0, (int) len, 0, true, reader->numChannels > 1);
            const int buckets = 40;
            float maxPeak = 0.0001f;
            for (int b = 0; b < buckets; ++b)
            {
                const int s0 = (int) (len * b / buckets), s1 = (int) (len * (b + 1) / buckets);
                float pk = 0.0f;
                for (int ch = 0; ch < buf.getNumChannels(); ++ch)
                    pk = jmax (pk, buf.getMagnitude (ch, s0, jmax (1, s1 - s0)));
                peaks.add (pk);
                maxPeak = jmax (maxPeak, pk);
            }
            for (auto& p : peaks)
                p /= maxPeak;
        }
    }

    post ([this, gen, soundId, file, ok, peaks]
    {
        if (gen != searchGen)
            return;
        for (int i = 0; i < sounds.size(); ++i)
        {
            auto& s = sounds.getReference (i);
            if (s.id != soundId)
                continue;
            s.preview = ok ? file : File();
            s.previewFailed = ! ok;
            s.peaks = peaks;
            if (i == selected && ! s.hasOriginal())
                loadSample (s.preview);
        }
        sendChangeMessage();
    });
}

void SiftProcessor::selectSound (int index)
{
    if (! isPositiveAndBelow (index, sounds.size()))
    {
        selected = -1;
        loadSample ({});
        sendChangeMessage();
        return;
    }
    selected = index;
    loadSample (sounds[index].playable());
    sendChangeMessage();
}

bool SiftProcessor::getOriginal (int index)
{
    if (! isPositiveAndBelow (index, sounds.size()))
        return false;

    auto& s = sounds.getReference (index);
    if (s.hasOriginal())
        return true;
    if (s.downloading)
        return false;

    if (! client.isLoggedIn())
    {
        setStatus ("Log in to Freesound first to get full-quality originals.");
        return false;
    }

    s.downloading = true;
    const int id = s.id;
    auto cfg = config();
    bool fellBack = false;
    const auto folder = getOutputFolder (fellBack);
    folder.createDirectory();
    setStatus ("Getting the full-quality original of \"" + s.name + "\"...");

    pool.addJob ([this, cfg, id, folder, fellBack]
    {
        File out;
        auto r = client.downloadOriginal (cfg, id, folder, out);
        post ([this, r, id, out, fellBack]
        {
            for (int i = 0; i < sounds.size(); ++i)
            {
                auto& snd = sounds.getReference (i);
                if (snd.id != id)
                    continue;
                snd.downloading = false;
                if (r.ok)
                {
                    snd.original = out;
                    if (i == selected && ! isPreviewing())
                        loadSample (out);
                }
            }
            if (r.ok)
            {
                countDownload();
                if (fellBack)
                    setStatus ("Your download folder isn't available (drive unplugged?), so " + out.getFileName()
                               + " went to Documents\\Switchkicker\\SIFT instead.");
                else
                    setStatus ("Original ready: " + out.getFileName() + " - drag it onto a track.");
            }
            else
            {
                setStatus ("Download failed: " + r.error);
            }
        });
    });
    sendChangeMessage();
    return false;
}

//==============================================================================
void SiftProcessor::connect()
{
    if (loggingIn)
        return;

    auto cfg = config();
    if (cfg.clientId.isEmpty())
    {
        setStatus ("Add your Freesound Client ID first.");
        return;
    }

    loggingIn = true;
    loginCancel = false;
    setStatus ("Log in to Freesound in your browser and click Authorize...");

    pool.addJob ([this, cfg]
    {
        bool wantsCode = false;
        auto r = client.login (cfg, [this] { return loginCancel.load(); }, wantsCode);
        String user;
        if (r.ok && ! wantsCode)
            client.fetchUsername (cfg, user);

        post ([this, r, wantsCode, user]
        {
            loggingIn = false;
            if (! r.ok)               { setStatus (r.error); return; }
            if (wantsCode)            { needCode = true; setStatus ("Log in on the Freesound page, then paste the code it shows."); return; }
            if (user.isNotEmpty())    setSetting ("fsUser", user);
            setStatus ("Freesound connected. Audition anything, hit GET for the original.");
        });
    });
    sendChangeMessage();
}

void SiftProcessor::finishLogin (const String& code)
{
    auto cfg = config();
    loggingIn = true;
    setStatus ("Finishing Freesound login...");
    pool.addJob ([this, cfg, code]
    {
        auto r = client.finishLogin (cfg, code);
        String user;
        if (r.ok)
            client.fetchUsername (cfg, user);
        post ([this, r, user]
        {
            loggingIn = false;
            if (! r.ok) { setStatus (r.error); return; }
            if (user.isNotEmpty()) setSetting ("fsUser", user);
            setStatus ("Freesound connected.");
        });
    });
}

void SiftProcessor::logout()
{
    client.logout();
    setSetting ("fsUser", "");
    setStatus ("Logged out of Freesound.");
}

//==============================================================================
bool SiftProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

void SiftProcessor::prepareToPlay (double sr, int)
{
    hostRate = sr > 0 ? sr : 44100.0;
}

void SiftProcessor::render (AudioBuffer<float>& out, int start, int end)
{
    if (! playing || sample == nullptr || start >= end)
        return;

    auto& src = sample->buffer;
    const int len = src.getNumSamples(), srcChans = src.getNumChannels();
    const float gain = noteGain * Decibels::decibelsToGain (volume->get(), -36.0f);

    for (int i = start; i < end; ++i)
    {
        const int idx = (int) pos;
        if (idx + 1 >= len) { playing = false; break; }
        const float frac = (float) (pos - idx);
        for (int ch = 0; ch < out.getNumChannels(); ++ch)
        {
            const float* s = src.getReadPointer (jmin (ch, srcChans - 1));
            out.addSample (ch, i, (s[idx] + frac * (s[idx + 1] - s[idx])) * gain);
        }
        pos += inc;
    }
}

void SiftProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    buffer.clear();

    const SpinLock::ScopedTryLockType lock (sampleLock);
    if (! lock.isLocked() || sample == nullptr)
    {
        playFraction = -1.0f;
        return;
    }

    const int trigger = pendingTrigger.exchange (0);
    const double baseInc = sample->rate / hostRate;
    if (trigger == 1)      { pos = 0.0; inc = baseInc; noteGain = 1.0f; playing = true; }
    else if (trigger == 2) { playing = false; }

    int cursor = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int at = jlimit (0, buffer.getNumSamples(), meta.samplePosition);
        if (msg.isNoteOn())
        {
            render (buffer, cursor, at);
            cursor = at;
            pos = 0.0;
            inc = baseInc * std::pow (2.0, (msg.getNoteNumber() - 60) / 12.0);
            noteGain = msg.getFloatVelocity();
            playing = true;
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            render (buffer, cursor, at);
            cursor = at;
            playing = false;
        }
    }
    render (buffer, cursor, buffer.getNumSamples());

    const int len = sample->buffer.getNumSamples();
    playFraction = (playing && len > 0) ? (float) (pos / len) : -1.0f;
}

void SiftProcessor::loadSample (const File& f)
{
    std::unique_ptr<Sample> s;
    if (f.existsAsFile())
    {
        if (std::unique_ptr<AudioFormatReader> reader { formatManager.createReaderFor (f) })
        {
            const int len = (int) jmin (reader->lengthInSamples, (int64) (reader->sampleRate * 120.0));
            const int chans = (int) jlimit (1u, 2u, reader->numChannels);
            if (len >= 64)
            {
                s = std::make_unique<Sample>();
                s->buffer.setSize (chans, len);
                reader->read (&s->buffer, 0, len, 0, true, chans > 1);
                s->rate = reader->sampleRate;
            }
        }
    }

    pendingTrigger = 0;
    {
        const SpinLock::ScopedLockType l (sampleLock);
        std::swap (sample, s);
        playing = false;
    }
    loadedFile = f;
}

//==============================================================================
AudioProcessorEditor* SiftProcessor::createEditor()
{
    return new SiftEditor (*this);
}

void SiftProcessor::getStateInformation (MemoryBlock& dest)
{
    XmlElement xml ("SIFT");
    xml.setAttribute ("volume", (double) volume->get());
    xml.setAttribute ("selected", selected);
    xml.setAttribute ("query", lastQuery);
    xml.setAttribute ("total", totalResults);
    for (auto& s : sounds)
    {
        auto* e = xml.createNewChildElement ("Sound");
        e->setAttribute ("id", s.id);
        e->setAttribute ("name", s.name);
        e->setAttribute ("user", s.user);
        e->setAttribute ("type", s.type);
        e->setAttribute ("license", s.license);
        e->setAttribute ("duration", s.duration);
        e->setAttribute ("bpm", s.bpm);
        e->setAttribute ("bits", s.bitdepth);
        e->setAttribute ("rate", s.samplerate);
        e->setAttribute ("tonality", s.tonality);
        e->setAttribute ("note", s.note);
        e->setAttribute ("preview", s.preview.getFullPathName());
        e->setAttribute ("original", s.original.getFullPathName());
        juce::StringArray pk;
        for (auto p : s.peaks) pk.add (String (p, 2));
        e->setAttribute ("peaks", pk.joinIntoString (","));
    }
    copyXmlToBinary (xml, dest);
}

void SiftProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("SIFT"))
        return;

    *volume = (float) xml->getDoubleAttribute ("volume", 0.0);
    Array<SoundInfo> restored;
    for (auto* e : xml->getChildWithTagNameIterator ("Sound"))
    {
        SoundInfo s;
        s.id = e->getIntAttribute ("id");
        s.name = e->getStringAttribute ("name");
        s.user = e->getStringAttribute ("user");
        s.type = e->getStringAttribute ("type");
        s.license = e->getStringAttribute ("license");
        s.duration = e->getDoubleAttribute ("duration");
        s.bpm = e->getDoubleAttribute ("bpm");
        s.bitdepth = e->getIntAttribute ("bits");
        s.samplerate = e->getIntAttribute ("rate");
        s.tonality = e->getStringAttribute ("tonality");
        s.note = e->getStringAttribute ("note");
        s.preview = File (e->getStringAttribute ("preview"));
        s.original = File (e->getStringAttribute ("original"));
        s.url = "https://freesound.org/s/" + String (s.id) + "/";
        for (auto& t : StringArray::fromTokens (e->getStringAttribute ("peaks"), ",", {}))
            s.peaks.add (t.getFloatValue());
        if (s.playable().existsAsFile())
            restored.add (s);
    }

    const int sel = xml->getIntAttribute ("selected", -1);
    const auto q = xml->getStringAttribute ("query");
    const int total = xml->getIntAttribute ("total");
    post ([this, restored, sel, q, total]
    {
        sounds = restored;
        lastQuery = q;
        totalResults = total;
        selectSound (jmin (sel, sounds.size() - 1));
    });
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SiftProcessor();
}
