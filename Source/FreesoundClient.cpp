#include "FreesoundClient.h"

//==============================================================================
juce::String SoundInfo::licenceShort() const
{
    auto l = license.toLowerCase();
    if (l.contains ("zero") || l.contains ("creative commons 0") || l.contains ("cc0")) return "CC0";
    if (l.contains ("by-nc") || l.contains ("noncommercial"))                           return "BY-NC";
    if (l.contains ("sampling"))                                                        return "SAMPLING+";
    if (l.contains ("/by/") || l.contains ("attribution"))                              return "CC-BY";
    return "OTHER";
}

juce::String SoundInfo::licenceNote() const
{
    auto s = licenceShort();
    if (s == "CC0")    return "Public domain. Use it anywhere, no credit needed.";
    if (s == "CC-BY")  return "Free to use in released music. Credit " + user + " in your notes.";
    if (s == "BY-NC")  return "Non-commercial only. Fine for sketches, not for a paid release.";
    return "Check the licence on Freesound before releasing anything with it.";
}

juce::String SoundInfo::formatText() const
{
    juce::String s = type.toUpperCase();
    if (bitdepth > 0)   s << " " << bitdepth << "-bit";
    if (samplerate > 0) s << " / " << juce::String (samplerate / 1000.0, samplerate % 1000 == 0 ? 0 : 1) << "k";
    return s;
}

//==============================================================================
namespace
{
    juce::MemoryBlock http (const juce::URL& url, bool post, const juce::String& headers,
                            int& status, juce::String& err, int timeoutMs = 20000)
    {
        status = 0;
        auto opts = juce::URL::InputStreamOptions (post ? juce::URL::ParameterHandling::inPostData
                                                        : juce::URL::ParameterHandling::inAddress)
                        .withExtraHeaders (headers + "User-Agent: SIFT/0.1 (Switchkicker)\r\n")
                        .withConnectionTimeoutMs (timeoutMs)
                        .withStatusCode (&status)
                        .withNumRedirectsToFollow (5);

        juce::MemoryBlock mb;
        std::unique_ptr<juce::InputStream> in (url.createInputStream (opts));
        if (in == nullptr)
        {
            err = status >= 400 ? juce::String() : "Couldn't reach Freesound - check your internet connection.";
            return mb;
        }
        in->readIntoMemoryBlock (mb);
        return mb;
    }

    juce::String statusError (int status, const juce::MemoryBlock& body)
    {
        if (status == 401) return "Freesound said not authorised - check your API key or reconnect.";
        if (status == 403) return "Freesound refused this connection (403). Try again later or use a VPN.";
        if (status == 404) return "Freesound couldn't find that sound any more.";
        if (status == 429) return "Freesound rate limit hit - wait a bit and try again.";
        return "Freesound error " + juce::String (status) + ": " + body.toString().substring (0, 160);
    }

    juce::String randomString (int len)
    {
        static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
        auto& r = juce::Random::getSystemRandom();
        juce::String s;
        for (int i = 0; i < len; ++i)
            s << chars[r.nextInt (66)];
        return s;
    }

    juce::String base64Url (const void* data, size_t size)
    {
        return juce::Base64::toBase64 (data, size).replaceCharacter ('+', '-').replaceCharacter ('/', '_')
                   .trimCharactersAtEnd ("=");
    }

    juce::String slug (const juce::String& s, int maxLen)
    {
        juce::String out;
        bool lastUnderscore = false;
        for (auto c : s)
        {
            if (juce::CharacterFunctions::isLetterOrDigit (c) && c < 128) { out << juce::String::charToString (c); lastUnderscore = false; }
            else if (! lastUnderscore)                                    { out << "_"; lastUnderscore = true; }
        }
        out = out.trimCharactersAtStart ("_").trimCharactersAtEnd ("_").substring (0, maxLen);
        return out.isEmpty() ? "sound" : out;
    }

    juce::String quoteIfNeeded (const juce::String& s)
    {
        return "\"" + s.removeCharacters ("\"") + "\"";
    }
}

//==============================================================================
FreesoundClient::FreesoundClient (const juce::File& dataFolder)
    : tokenFile (dataFolder.getChildFile ("freesound_token.json")),
      pendingFile (dataFolder.getChildFile ("freesound_login.json"))
{
    dataFolder.createDirectory();
}

bool FreesoundClient::isLoggedIn() const
{
    return tokenFile.existsAsFile();
}

void FreesoundClient::logout()
{
    const juce::ScopedLock sl (tokenLock);
    tokenFile.deleteFile();
}

//==============================================================================
FreesoundClient::Result FreesoundClient::search (const Config& cfg, const SearchFilters& f,
                                                 juce::Array<SoundInfo>& out, int& total)
{
    juce::StringArray filters;
    if (f.maxLength > 0)
        filters.add ("duration:[0 TO " + juce::String (f.maxLength, 1) + "]");
    if (f.lossless)
        filters.add ("type:(wav OR aiff OR flac)");
    if (f.commercialSafe)
        filters.add ("license:(\"Creative Commons 0\" OR \"Attribution\")");
    if (f.bpmMin > 0 || f.bpmMax > 0)
        filters.add ("bpm:[" + (f.bpmMin > 0 ? juce::String (f.bpmMin) : juce::String ("*")) + " TO "
                     + (f.bpmMax > 0 ? juce::String (f.bpmMax) : juce::String ("*")) + "]");
    if (f.tonality.isNotEmpty())
        filters.add ("tonality:" + quoteIfNeeded (f.tonality));
    if (f.note.isNotEmpty())
    {
        juce::StringArray opts;
        for (int o = 0; o <= 8; ++o)
            opts.add (quoteIfNeeded (f.note + juce::String (o)));
        filters.add ("note_name:(" + opts.joinIntoString (" OR ") + ")");
    }
    if (f.kind == "loop")    filters.add ("loopable:true");
    if (f.kind == "oneshot") filters.add ("single_event:true");

    const juce::String baseFields = "id,name,username,duration,type,samplerate,bitdepth,license,previews";

    // Public builds search with the user's own login; a developer API key still works if set.
    juce::String auth;
    if (cfg.apiKey.isEmpty())
    {
        Result r;
        const auto token = accessToken (cfg, r);
        if (! r.ok)
            return r;
        auth = "Authorization: Bearer " + token + "\r\n";
    }

    auto makeUrl = [&] (const juce::String& fields)
    {
        auto u = juce::URL (cfg.apiBase + "/search/")
                     .withParameter ("query", f.query)
                     .withParameter ("fields", fields)
                     .withParameter ("page_size", juce::String (juce::jlimit (1, 150, f.count)));
        if (f.page > 1)
            u = u.withParameter ("page", juce::String (f.page));
        if (cfg.apiKey.isNotEmpty())
            u = u.withParameter ("token", cfg.apiKey);
        if (! filters.isEmpty())
            u = u.withParameter ("filter", filters.joinIntoString (" "));
        return u;
    };

    int status = 0;
    juce::String err;
    // Ask for the analysis values too; if Freesound won't return them as fields, retry without.
    auto body = http (makeUrl (baseFields + ",bpm,tonality,note_name"), false, auth, status, err);
    if (status == 400)
        body = http (makeUrl (baseFields), false, auth, status, err);

    if (err.isNotEmpty())  return Result::bad (err);
    if (status >= 400)     return Result::bad (statusError (status, body));

    auto json = juce::JSON::parse (body.toString());
    if (! json.isObject())
        return Result::bad ("Freesound sent back something unexpected.");

    total = (int) json["count"];
    if (auto* arr = json["results"].getArray())
    {
        for (auto& r : *arr)
        {
            SoundInfo s;
            s.id = (int) r["id"];
            s.name = r["name"].toString();
            for (auto ext : { ".wav", ".wave", ".aif", ".aiff", ".flac", ".mp3", ".ogg" })
                if (s.name.endsWithIgnoreCase (ext))
                    s.name = s.name.dropLastCharacters ((int) strlen (ext)).trimEnd();
            s.user = r["username"].toString();
            s.duration = (double) r["duration"];
            s.type = r["type"].toString();
            s.samplerate = (int) (double) r["samplerate"];
            s.bitdepth = (int) r["bitdepth"];
            s.license = r["license"].toString();
            s.bpm = r["bpm"].isVoid() ? 0.0 : (double) r["bpm"];
            s.tonality = r["tonality"].isVoid() ? juce::String() : r["tonality"].toString();
            s.note = r["note_name"].isVoid() ? juce::String() : r["note_name"].toString();
            s.url = "https://freesound.org/s/" + juce::String (s.id) + "/";

            auto prev = r["previews"];
            auto ogg = prev["preview-hq-ogg"].toString();
            auto mp3 = prev["preview-hq-mp3"].toString();
            s.previewUrl = ogg.isNotEmpty() ? ogg : mp3;
            s.previewFailed = s.previewUrl.isEmpty();
            out.add (s);
        }
    }
    return Result::good();
}

bool FreesoundClient::downloadFile (const juce::String& url, const juce::File& dst, const juce::String& headers)
{
    int status = 0;
    juce::String err;
    auto body = http (juce::URL (url), false, headers, status, err, 30000);
    if (err.isNotEmpty() || status >= 400 || body.getSize() == 0)
        return false;

    auto tmp = dst.getSiblingFile (dst.getFileName() + ".part");
    dst.getParentDirectory().createDirectory();
    if (! tmp.replaceWithData (body.getData(), body.getSize()))
        return false;
    return tmp.moveFileTo (dst);
}

//==============================================================================
FreesoundClient::Result FreesoundClient::exchange (const Config& cfg, juce::StringPairArray params)
{
    auto u = juce::URL (cfg.apiBase + "/oauth2/access_token/");
    for (auto& k : params.getAllKeys())
        u = u.withParameter (k, params[k]);

    int status = 0;
    juce::String err;
    auto body = http (u, true, {}, status, err);
    if (err.isNotEmpty()) return Result::bad (err);
    if (status >= 400)    return Result::bad (statusError (status, body));

    auto tok = juce::JSON::parse (body.toString());
    if (! tok.isObject() || tok["access_token"].toString().isEmpty())
        return Result::bad ("Freesound login didn't return a token.");

    auto* obj = tok.getDynamicObject();
    const double expiresIn = tok["expires_in"].isVoid() ? 86399.0 : (double) tok["expires_in"];
    obj->setProperty ("expires_at", juce::Time::currentTimeMillis() / 1000.0 + expiresIn - 120.0);
    obj->setProperty ("client_id", params["client_id"]);

    const juce::ScopedLock sl (tokenLock);
    tokenFile.replaceWithText (juce::JSON::toString (tok));
    return Result::good();
}

juce::String FreesoundClient::accessToken (const Config& cfg, Result& r)
{
    const juce::ScopedLock sl (tokenLock);

    auto tok = juce::JSON::parse (tokenFile);
    if (! tok.isObject())
    {
        r = Result::bad ("Not logged in to Freesound - click LOG IN WITH FREESOUND.");
        return {};
    }

    if (juce::Time::currentTimeMillis() / 1000.0 < (double) tok["expires_at"])
    {
        r = Result::good();
        return tok["access_token"].toString();
    }

    juce::StringPairArray p;
    p.set ("client_id", tok["client_id"].toString().isNotEmpty() ? tok["client_id"].toString() : cfg.clientId);
    p.set ("grant_type", "refresh_token");
    p.set ("refresh_token", tok["refresh_token"].toString());

    const juce::ScopedUnlock su (tokenLock);
    r = exchange (cfg, p);
    if (! r.ok)
    {
        r = Result::bad ("Your Freesound login expired - please log in again. (" + r.error + ")");
        return {};
    }
    auto fresh = juce::JSON::parse (tokenFile);
    return fresh["access_token"].toString();
}

FreesoundClient::Result FreesoundClient::login (const Config& cfg, std::function<bool()> shouldStop, bool& needsCode)
{
    needsCode = false;
    if (cfg.clientId.isEmpty())
        return Result::bad ("Add your Freesound Client ID first.");

    const auto verifier = randomString (96);
    juce::SHA256 sha (verifier.toUTF8(), verifier.getNumBytesAsUTF8());
    const auto digest = sha.getRawData();
    const auto challenge = base64Url (digest.getData(), digest.getSize());
    const auto state = randomString (24);

    juce::DynamicObject::Ptr pend = new juce::DynamicObject();
    pend->setProperty ("verifier", verifier);
    pend->setProperty ("state", state);
    pend->setProperty ("redirect", cfg.redirect);
    pend->setProperty ("client_id", cfg.clientId);
    pendingFile.replaceWithText (juce::JSON::toString (juce::var (pend.get())));

    const auto authUrl = juce::URL (cfg.apiBase + "/oauth2/authorize/")
                             .withParameter ("client_id", cfg.clientId)
                             .withParameter ("response_type", "code")
                             .withParameter ("redirect_uri", cfg.redirect)
                             .withParameter ("code_challenge", challenge)
                             .withParameter ("code_challenge_method", "S256")
                             .withParameter ("state", state);

    const juce::URL redirect (cfg.redirect);
    const auto host = redirect.getDomain();
    const bool local = host == "localhost" || host == "127.0.0.1";

    std::unique_ptr<juce::StreamingSocket> listener;
    if (local)
    {
        listener = std::make_unique<juce::StreamingSocket>();
        if (! listener->createListener (redirect.getPort() > 0 ? redirect.getPort() : 80, "127.0.0.1"))
            return Result::bad ("Couldn't listen on " + cfg.redirect + " - is another SIFT window logging in?");
    }

    juce::MessageManager::callAsync ([authUrl] { authUrl.launchInDefaultBrowser(); });

    if (! local)
    {
        needsCode = true;
        return Result::good();
    }

    juce::String code, gotState, error;
    const auto deadline = juce::Time::getMillisecondCounter() + 300000u;

    while (code.isEmpty() && error.isEmpty() && juce::Time::getMillisecondCounter() < deadline)
    {
        if (shouldStop && shouldStop())
            return Result::bad ("Login cancelled.");

        if (listener->waitUntilReady (true, 500) != 1)
            continue;

        std::unique_ptr<juce::StreamingSocket> client (listener->waitForNextConnection());
        if (client == nullptr || client->waitUntilReady (true, 3000) != 1)
            continue;

        char buf[8192] = {};
        const int n = client->read (buf, (int) sizeof (buf) - 1, false);
        if (n <= 0)
            continue;

        const auto firstLine = juce::String::fromUTF8 (buf, n).upToFirstOccurrenceOf ("\r\n", false, false);
        const auto path = firstLine.fromFirstOccurrenceOf (" ", false, false).upToLastOccurrenceOf (" ", false, false);
        const juce::URL req ("http://127.0.0.1" + path);
        const auto names = req.getParameterNames();
        const auto values = req.getParameterValues();
        for (int i = 0; i < names.size(); ++i)
        {
            if (names[i] == "code")  code = values[i];
            if (names[i] == "state") gotState = values[i];
            if (names[i] == "error") error = values[i];
        }

        const bool ok = code.isNotEmpty();
        const juce::String html = "<html><body style=\"background:#ebe8e1;color:#1c1d1f;font-family:sans-serif;"
                                  "text-align:center;padding-top:90px\"><h2 style=\"letter-spacing:.2em\">SIFT</h2><p>"
                                  + juce::String (ok ? "Freesound connected. You can close this tab."
                                                     : "Freesound login didn't go through. Try again from SIFT.")
                                  + "</p></body></html>";
        const juce::String resp = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: "
                                  + juce::String ((int) html.getNumBytesAsUTF8()) + "\r\nConnection: close\r\n\r\n" + html;
        client->write (resp.toRawUTF8(), (int) resp.getNumBytesAsUTF8());
        client->close();

        if (! ok && error.isEmpty())
            continue;   // a stray request (favicon etc.) - keep waiting
    }

    if (error.isNotEmpty())  return Result::bad ("Freesound login was declined (" + error + ").");
    if (code.isEmpty())      return Result::bad ("Freesound login timed out.");
    if (gotState != state)   return Result::bad ("Freesound login failed a security check - try again.");

    return finishLogin (cfg, code);
}

FreesoundClient::Result FreesoundClient::finishLogin (const Config& cfg, const juce::String& code)
{
    auto pend = juce::JSON::parse (pendingFile);
    if (! pend.isObject())
        return Result::bad ("No login in progress - click CONNECT again.");

    juce::StringPairArray p;
    p.set ("client_id", pend["client_id"].toString().isNotEmpty() ? pend["client_id"].toString() : cfg.clientId);
    p.set ("grant_type", "authorization_code");
    p.set ("code", code.trim());
    p.set ("redirect_uri", pend["redirect"].toString());
    p.set ("code_verifier", pend["verifier"].toString());

    auto r = exchange (cfg, p);
    if (r.ok)
        pendingFile.deleteFile();
    return r;
}

FreesoundClient::Result FreesoundClient::fetchUsername (const Config& cfg, juce::String& username)
{
    Result r;
    const auto token = accessToken (cfg, r);
    if (! r.ok)
        return r;

    int status = 0;
    juce::String err;
    auto body = http (juce::URL (cfg.apiBase + "/me/"), false, "Authorization: Bearer " + token + "\r\n", status, err);
    if (err.isNotEmpty()) return Result::bad (err);
    if (status >= 400)    return Result::bad (statusError (status, body));

    username = juce::JSON::parse (body.toString())["username"].toString();
    return Result::good();
}

FreesoundClient::Result FreesoundClient::downloadOriginal (const Config& cfg, int soundId,
                                                           const juce::File& folder, juce::File& outFile)
{
    Result r;
    const auto token = accessToken (cfg, r);
    if (! r.ok)
        return r;

    const juce::String auth = "Authorization: Bearer " + token + "\r\n";
    int status = 0;
    juce::String err;

    auto metaBody = http (juce::URL (cfg.apiBase + "/sounds/" + juce::String (soundId) + "/")
                              .withParameter ("fields", "name,type"),
                          false, auth, status, err);
    if (err.isNotEmpty()) return Result::bad (err);
    if (status >= 400)    return Result::bad (statusError (status, metaBody));

    auto meta = juce::JSON::parse (metaBody.toString());
    auto ext = meta["type"].toString().toLowerCase();
    if (ext.isEmpty()) ext = "wav";
    const auto base = slug (juce::File::createFileWithoutCheckingPath (meta["name"].toString()).getFileNameWithoutExtension()
                                .replace ("/", "_"), 50);
    outFile = folder.getChildFile (base + "__" + juce::String (soundId) + "." + ext);

    if (outFile.existsAsFile() && outFile.getSize() > 0)
        return Result::good();

    auto body = http (juce::URL (cfg.apiBase + "/sounds/" + juce::String (soundId) + "/download/"),
                      false, auth, status, err, 60000);
    if (err.isNotEmpty())    return Result::bad (err);
    if (status >= 400)       return Result::bad (statusError (status, body));
    if (body.getSize() == 0) return Result::bad ("Freesound sent an empty file.");

    folder.createDirectory();
    auto tmp = outFile.getSiblingFile (outFile.getFileName() + ".part");
    if (! tmp.replaceWithData (body.getData(), body.getSize()) || ! tmp.moveFileTo (outFile))
        return Result::bad ("Couldn't save the file to " + folder.getFullPathName());

    return Result::good();
}
