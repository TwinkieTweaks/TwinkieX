
#pragma once
#include <Gecko/LiveCount.h>
#include "pch.h"
#include "Version.h"
#include <atomic>
#include <fstream>
#include <memory>

namespace Gecko::Exports
{
    struct GeckoAutoExport;
    namespace Net
    {
        void Registrar(asIScriptEngine*);
    }
}

enum class HttpMethod : uint32_t
{
    Get, 
    Post, 
    Head, 
    Put,
    Delete,
    Patch
};

using HttpHeaders = std::unordered_map<std::u8string, std::u8string>;

struct HttpTransfer
{
    HttpTransfer() = default;
    HttpTransfer(const HttpTransfer&) = delete;
    HttpTransfer& operator=(const HttpTransfer&) = delete;

    std::u8string Url;
    std::u8string AgentInfo = u8"TwinkieX/" TWINKIEX_VERSION_HTTP;
    std::u8string Verb = u8"GET";
    std::vector<uint8_t> DataIn;
    HttpHeaders RequestHeaders;
    std::ofstream File;
    bool Redirect = true;

    std::vector<uint8_t> DataOut;
    HttpHeaders ResponseHeaders;
    std::u8string Error;
    int StatusCode = 0;

    std::atomic<size_t> DownloadedBytes = 0;
    std::atomic<size_t> BytesToBeDownloaded = 0;
    std::atomic<size_t> UploadedBytes = 0;
    std::atomic<size_t> BytesToBeUploaded = 0;
    std::atomic<bool> Cancelled = false;
    std::atomic<bool> Done = false;
};

void StartHttpTransfer(const std::shared_ptr<HttpTransfer>& Transfer);

class HttpRequestAwaitable;
class CScriptDictionary;

class HttpRequest : public Gecko::LiveCount<HttpRequest>
{
    std::shared_ptr<HttpTransfer> Transfer;
    std::u8string StartError;
    size_t RefCount = 0;

    void AddRef();
    void RemoveRef();
    void StartWith(std::ofstream File);

    friend struct Gecko::Exports::GeckoAutoExport;
    friend void Gecko::Exports::Net::Registrar(asIScriptEngine*);
    friend class HttpRequestAwaitable;
public:
    std::u8string Url;
    // Don't change unless you know what you're doing!
    std::u8string AgentInfo = u8"TwinkieX/" TWINKIEX_VERSION_HTTP " / jailmanguy1[at]gmail.com";
    std::u8string Verb = u8"GET";
    std::vector<uint8_t> DataIn;
    HttpHeaders RequestHeaders;
    bool Redirect = true;
    CScriptDictionary* Headers = nullptr;

    HttpRequest(std::u8string Url) : Url(Url) {}
    HttpRequest() {}

    ~HttpRequest();

    void Start();
    bool StartToFile(const std::u8string& Path);
    bool Finished() const;
    bool HasStarted() const;
    void Cancel();

    const HttpTransfer& Output() const;
    std::u8string Error() const;

    size_t ProgressDownload() const;
    size_t ProgressDownloadTotal() const;
    size_t ProgressUpload() const;
    size_t ProgressUploadTotal() const;
};
