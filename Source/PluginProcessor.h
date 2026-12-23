#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include "FreesoundClient.h"

class SiftProcessor : public juce::AudioProcessor,
                      public juce::ChangeBroadcaster
{
public:
    SiftProcessor();
    ~SiftProcessor() override;

    //== AudioProcessor ==========================================================
    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SIFT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //== Message-thread API ======================================================
    void search (const SearchFilters&);
    bool isSearching() const                         { return searching; }
    const juce::Array<SoundInfo>& getSounds() const  { return sounds; }
    int getSelected() const                          { return selected; }
    int getTotalResults() const                      { return totalResults; }
    bool canLoadMore() const      { return ! searching && ! loadingMore && sounds.size() > 0 && sounds.size() < totalResults; }
    bool isLoadingMore() const    { return loadingMore; }
    void loadMore();                                 // fetch the next page and add it to the list
    juce::String getLastQuery() const                { return lastQuery; }

    void selectSound (int index);
    bool getOriginal (int index);         // returns true if it's already on disk
    void previewSelected()                { pendingTrigger = 1; }
    void stopPreview()                    { pendingTrigger = 2; }
    bool isPreviewing() const             { return playFraction.load() >= 0.0f; }
    float getPlayFraction() const         { return playFraction.load(); }

    juce::String getStatus() const        { return status; }
    void setStatus (const juce::String&);

    // Freesound account
    FreesoundClient::Config config() const;
    juce::String getSetting (const juce::String& key, const juce::String& fallback = {}) const;
    void setSetting (const juce::String& key, const juce::var& v);
    bool isConnected() const              { return client.isLoggedIn(); }
    bool canSearch() const                { return client.isLoggedIn() || getSetting ("fsKey").isNotEmpty(); }
    juce::String getUsername() const      { return getSetting ("fsUser"); }
    void connect();
    void finishLogin (const juce::String& code);
    void cancelLogin()                    { loginCancel = true; }
    void logout();
    bool isLoggingIn() const              { return loggingIn; }
    bool consumeNeedCode()                { auto n = needCode; needCode = false; return n; }
    int downloadsToday() const;

    // Where originals are saved
    juce::File getDefaultFolder() const;
    juce::File getChosenFolder() const;          // what the user picked (may be on an unplugged drive)
    bool isCustomFolder() const                  { return getSetting ("dlFolder").isNotEmpty(); }
    void setChosenFolder (const juce::File&);    // empty File = back to default
    bool usesSubfolders() const                  { return getSetting ("dlSubfolders", "0") == "1"; }
    void setUsesSubfolders (bool b)              { setSetting ("dlSubfolders", b ? 1 : 0); }
    juce::File getDownloadRoot (bool& fellBack) const;   // chosen folder, or default if it can't be used
    juce::File getOutputFolder (bool& fellBack) const;   // root + per-search subfolder

    juce::AudioFormatManager formatManager;
    juce::AudioParameterFloat* volume = nullptr;

private:
    void post (std::function<void()> fn);
    void loadPreviewAndPeaks (int searchId, int soundId, juce::String url);
    void loadSample (const juce::File&);
    void countDownload();

    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    std::unique_ptr<juce::PropertiesFile> settings;
    juce::File dataFolder, previewFolder;
    FreesoundClient client;
    juce::ThreadPool pool { 6 };

    juce::Array<SoundInfo> sounds;
    int selected = -1, totalResults = 0, searchGen = 0;
    bool searching = false, loggingIn = false, needCode = false, loadingMore = false;
    SearchFilters lastFilters;
    int page = 1;
    void prepareSounds (int fromIndex, int gen);     // find existing originals + start preview loads
    std::atomic<bool> loginCancel { false };
    juce::String lastQuery, status = "Search Freesound for any sound.";

    //== Audio ===================================================================
    struct Sample { juce::AudioBuffer<float> buffer; double rate = 44100.0; };
    void render (juce::AudioBuffer<float>&, int start, int end);

    std::unique_ptr<Sample> sample;
    juce::File loadedFile;
    juce::SpinLock sampleLock;
    double hostRate = 44100.0, pos = 0.0, inc = 1.0;
    float noteGain = 1.0f;
    bool playing = false;
    std::atomic<int> pendingTrigger { 0 };
    std::atomic<float> playFraction { -1.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SiftProcessor)
};
