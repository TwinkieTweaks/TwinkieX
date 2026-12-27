#include "pch.h"
#include "HttpReq.h"
#include <angelscript/sdk/add_on/scriptdictionary/scriptdictionary.h>
#include <charconv>
#include <thread>

static std::wstring FromStr(const std::u8string& that)
{
    return std::filesystem::path(that).wstring();
}

static std::u8string ToStr(const std::wstring& that)
{
    return std::filesystem::path(that).u8string();
}

static std::u8string ToStr(const std::string& that)
{
    return std::u8string((const char8_t*)that.data(), that.size());
}

static std::u8string ErrorText(DWORD Code, const std::u8string& Host, uint16_t Port)
{
    if (Code == ERROR_WINHTTP_OPERATION_CANCELLED) return u8"Request was cancelled";
    if (Code == ERROR_WINHTTP_NAME_NOT_RESOLVED) return u8"Could not resolve host: " + Host;
    if (Code == ERROR_WINHTTP_CANNOT_CONNECT) return u8"Failed to connect to " + Host + u8" port " + ToStr(std::to_string(Port));
    if (Code == ERROR_WINHTTP_TIMEOUT) return u8"Request timed out";

    wchar_t Text[512]{ 0 };
    DWORD Flags = FORMAT_MESSAGE_FROM_HMODULE | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    HMODULE Module = GetModuleHandleW(L"winhttp.dll");
    DWORD Length = FormatMessageW(Flags, Module, Code, MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), Text, (DWORD)std::size(Text), nullptr);
    if (!Length) Length = FormatMessageW(Flags, Module, Code, 0, Text, (DWORD)std::size(Text), nullptr);
    while (Length and (Text[Length - 1] == L'\r' or Text[Length - 1] == L'\n' or Text[Length - 1] == L' ')) Length--;
    if (!Length) return u8"Request failed with error " + ToStr(std::to_string(Code));
    return ToStr(std::wstring(Text, Length));
}

class HttpConnection
{
    HttpTransfer& Transfer;
    HINTERNET Session = nullptr;
    HINTERNET Connection = nullptr;
    HINTERNET Request = nullptr;
    HANDLE Signal = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE Closed = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    bool HasCallback = false;
    std::u8string Host;
    uint16_t Port = 0;
    std::vector<uint8_t> Buffer;
    DWORD Result = 0;
    DWORD Failure = 0;

    static void CALLBACK OnStatus(HINTERNET, DWORD_PTR Context, DWORD Status, LPVOID Info, DWORD InfoSize)
    {
        HttpConnection* Self = (HttpConnection*)Context;
        if (!Self) return;

        switch (Status)
        {
        case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
        case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
            Self->Result = 0;
            break;
        case WINHTTP_CALLBACK_STATUS_WRITE_COMPLETE:
        case WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE:
            Self->Result = *(const DWORD*)Info;
            break;
        case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
            Self->Result = InfoSize;
            break;
        case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
            Self->Failure = ((const WINHTTP_ASYNC_RESULT*)Info)->dwError;
            break;
        case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:
            SetEvent(Self->Closed);
            return;
        default:
            return;
        }
        SetEvent(Self->Signal);
    }

    bool Fail(DWORD Code)
    {
        Transfer.Error = ErrorText(Code, Host, Port);
        return false;
    }

    bool Wait(BOOL Started)
    {
        if (!Started) return Fail(GetLastError());
        while (WaitForSingleObject(Signal, 50) == WAIT_TIMEOUT)
        {
            if (Transfer.Cancelled) return Fail(ERROR_WINHTTP_OPERATION_CANCELLED);
        }
        if (Transfer.Cancelled) return Fail(ERROR_WINHTTP_OPERATION_CANCELLED);
        return Failure ? Fail(Failure) : true;
    }

    bool Open()
    {
        std::wstring Url = FromStr(Transfer.Url);
        URL_COMPONENTS Parts{};
        Parts.dwStructSize = sizeof(Parts);
        Parts.dwHostNameLength = Parts.dwUrlPathLength = Parts.dwExtraInfoLength = (DWORD)-1;
        if (Url.empty() or !WinHttpCrackUrl(Url.c_str(), (DWORD)Url.size(), 0, &Parts) or !Parts.dwHostNameLength)
        {
            Transfer.Error = u8"Invalid URL";
            return false;
        }

        std::wstring HostName(Parts.lpszHostName, Parts.dwHostNameLength);
        std::wstring Target(Parts.lpszUrlPath, Parts.dwUrlPathLength);
        if (Target.empty()) Target = L"/";
        Target += std::wstring(Parts.lpszExtraInfo, Parts.dwExtraInfoLength);
        Target = Target.substr(0, Target.find(L'#'));
        Host = ToStr(HostName);
        Port = Parts.nPort;

        Session = WinHttpOpen(FromStr(Transfer.AgentInfo).c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC);
        if (!Session) return Fail(GetLastError());
        Connection = WinHttpConnect(Session, HostName.c_str(), Port, 0);
        if (!Connection) return Fail(GetLastError());
        Request = WinHttpOpenRequest(Connection, FromStr(Transfer.Verb).c_str(), Target.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, Parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
        if (!Request) return Fail(GetLastError());

        DWORD_PTR Context = (DWORD_PTR)this;
        if (!WinHttpSetOption(Request, WINHTTP_OPTION_CONTEXT_VALUE, &Context, sizeof(Context))) return Fail(GetLastError());
        if (WinHttpSetStatusCallback(Request, OnStatus, WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_FLAG_HANDLES, 0) == WINHTTP_INVALID_STATUS_CALLBACK) return Fail(GetLastError());
        HasCallback = true;

        for (const auto& [Key, Value] : Transfer.RequestHeaders)
        {
            std::wstring Line = FromStr(Key) + L": " + FromStr(Value);
            WinHttpAddRequestHeaders(Request, Line.c_str(), (DWORD)Line.size(), WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
        }

        DWORD Disabled = WINHTTP_DISABLE_REDIRECTS;
        if (!Transfer.Redirect) WinHttpSetOption(Request, WINHTTP_OPTION_DISABLE_FEATURE, &Disabled, sizeof(Disabled));
        return true;
    }

    bool Send()
    {
        const std::vector<uint8_t>& Data = Transfer.DataIn;
        if (!Wait(WinHttpSendRequest(Request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, (DWORD)Data.size(), (DWORD_PTR)this))) return false;
        for (size_t Sent = 0; Sent < Data.size(); Sent += Result)
        {
            if (!Wait(WinHttpWriteData(Request, Data.data() + Sent, (DWORD)(std::min)(Data.size() - Sent, Buffer.size()), nullptr))) return false;
            Transfer.UploadedBytes += Result;
        }
        return Wait(WinHttpReceiveResponse(Request, nullptr));
    }

    void ReadHeaders()
    {
        DWORD Status = 0;
        DWORD Size = sizeof(Status);
        if (WinHttpQueryHeaders(Request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &Status, &Size, WINHTTP_NO_HEADER_INDEX)) Transfer.StatusCode = (int)Status;

        Size = 0;
        WinHttpQueryHeaders(Request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, WINHTTP_NO_OUTPUT_BUFFER, &Size, WINHTTP_NO_HEADER_INDEX);
        std::wstring Raw(Size / sizeof(wchar_t), L'\0');
        if (!Size or !WinHttpQueryHeaders(Request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, Raw.data(), &Size, WINHTTP_NO_HEADER_INDEX)) return;
        Raw.resize(Size / sizeof(wchar_t));

        std::wistringstream Lines(Raw);
        std::wstring Line;
        std::getline(Lines, Line);
        while (std::getline(Lines, Line))
        {
            size_t Colon = Line.find(L':');
            if (Colon == std::wstring::npos) continue;
            std::wstring Value = Line.substr(Colon + 1);
            Value.erase(0, Value.find_first_not_of(L" \t"));
            Value.erase(Value.find_last_not_of(L" \t\r") + 1);

            std::u8string Key = ToStr(Line.substr(0, Colon));
            for (char8_t& Char : Key) if (Char >= u8'A' and Char <= u8'Z') Char = (char8_t)(Char | 32);
            Transfer.ResponseHeaders[Key] = ToStr(Value);
        }

        auto Length = Transfer.ResponseHeaders.find(u8"content-length");
        if (Length == Transfer.ResponseHeaders.end()) return;
        size_t Total = 0;
        const char* Text = (const char*)Length->second.data();
        std::from_chars(Text, Text + Length->second.size(), Total);
        Transfer.BytesToBeDownloaded = Total;
    }

    bool Store(size_t Size)
    {
        Transfer.DownloadedBytes += Size;
        if (!Transfer.File.is_open())
        {
            Transfer.DataOut.insert(Transfer.DataOut.end(), Buffer.begin(), Buffer.begin() + (ptrdiff_t)Size);
            return true;
        }
        if (Transfer.File.write((const char*)Buffer.data(), (std::streamsize)Size)) return true;
        Transfer.Error = u8"Could not write to file";
        return false;
    }

    bool Receive()
    {
        while (true)
        {
            if (!Wait(WinHttpQueryDataAvailable(Request, nullptr))) return false;
            if (!Result) return true;
            if (!Wait(WinHttpReadData(Request, Buffer.data(), (DWORD)(std::min<size_t>)(Result, Buffer.size()), nullptr))) return false;
            if (!Result) return true;
            if (!Store(Result)) return false;
        }
    }

public:
    HttpConnection(HttpTransfer& Transfer) : Transfer(Transfer), Buffer(65536) {}
    HttpConnection(const HttpConnection&) = delete;
    HttpConnection& operator=(const HttpConnection&) = delete;

    ~HttpConnection()
    {
        if (Request)
        {
            WinHttpCloseHandle(Request);
            if (HasCallback) WaitForSingleObject(Closed, INFINITE);
        }
        if (Connection) WinHttpCloseHandle(Connection);
        if (Session) WinHttpCloseHandle(Session);
        if (Signal) CloseHandle(Signal);
        if (Closed) CloseHandle(Closed);
    }

    void Run()
    {
        if (!Signal or !Closed)
        {
            Fail(GetLastError());
            return;
        }
        if (!Open() or !Send()) return;
        ReadHeaders();
        if (!Receive()) return;

        bool HasBody = Transfer.Verb != u8"HEAD" and Transfer.StatusCode != 204 and Transfer.StatusCode != 304;
        size_t Missing = Transfer.BytesToBeDownloaded > Transfer.DownloadedBytes ? Transfer.BytesToBeDownloaded - Transfer.DownloadedBytes : 0;
        if (HasBody and Missing) Transfer.Error = u8"End of response with " + ToStr(std::to_string(Missing)) + u8" bytes missing";
    }
};

static void RunHttpTransfer(HttpTransfer& Transfer)
{
    try
    {
        HttpConnection(Transfer).Run();
    }
    catch (const std::exception& Exception)
    {
        Transfer.Error = ToStr(std::string(Exception.what()));
    }

    if (Transfer.File.is_open())
    {
        Transfer.File.close();
        if (Transfer.File.fail() and Transfer.Error.empty()) Transfer.Error = u8"Could not write to file";
    }
    Transfer.Done = true;
}

void StartHttpTransfer(const std::shared_ptr<HttpTransfer>& Transfer)
{
    Transfer->BytesToBeUploaded = Transfer->DataIn.size();
    try
    {
        std::thread([Transfer] { RunHttpTransfer(*Transfer); }).detach();
    }
    catch (const std::system_error&)
    {
        Transfer->Error = u8"Could not start the request's thread";
        Transfer->Done = true;
    }
}

void HttpRequest::StartWith(std::ofstream File)
{
    Transfer = std::make_shared<HttpTransfer>();
    Transfer->Url = Url;
    Transfer->AgentInfo = AgentInfo;
    Transfer->Verb = Verb;
    Transfer->DataIn = DataIn;
    Transfer->RequestHeaders = RequestHeaders;
    Transfer->Redirect = Redirect;
    Transfer->File = std::move(File);
    if (!DataIn.empty()) Transfer->RequestHeaders.try_emplace(u8"content-type", u8"application/x-www-form-urlencoded");
    StartHttpTransfer(Transfer);
}

void HttpRequest::Start()
{
    if (!HasStarted()) StartWith({});
}

bool HttpRequest::StartToFile(const std::u8string& Path)
{
    if (HasStarted()) return false;
    std::ofstream File(std::filesystem::path(Path), std::ios::binary | std::ios::out);
    if (!File.is_open())
    {
        StartError = u8"Could not open the file for writing: " + Path;
        return false;
    }
    StartWith(std::move(File));
    return true;
}

bool HttpRequest::HasStarted() const
{
    return Transfer != nullptr;
}

bool HttpRequest::Finished() const
{
    return !Transfer or Transfer->Done;
}

void HttpRequest::Cancel()
{
    if (Transfer) Transfer->Cancelled = true;
}

const HttpTransfer& HttpRequest::Output() const
{
    static const HttpTransfer s_Empty;
    return Transfer and Transfer->Done ? *Transfer : s_Empty;
}

std::u8string HttpRequest::Error() const
{
    return Transfer ? Output().Error : StartError;
}

size_t HttpRequest::ProgressDownload() const
{
    return Transfer ? Transfer->DownloadedBytes.load() : 0;
}

size_t HttpRequest::ProgressDownloadTotal() const
{
    return Transfer ? Transfer->BytesToBeDownloaded.load() : 0;
}

size_t HttpRequest::ProgressUpload() const
{
    return Transfer ? Transfer->UploadedBytes.load() : 0;
}

size_t HttpRequest::ProgressUploadTotal() const
{
    return Transfer ? Transfer->BytesToBeUploaded.load() : 0;
}

void HttpRequest::AddRef()
{
    this->RefCount++;
}

void HttpRequest::RemoveRef()
{
    if (!--this->RefCount)
        delete this;
}

HttpRequest::~HttpRequest()
{
    if (this->Headers) this->Headers->Release();
}
