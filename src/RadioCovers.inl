// Optional, one-shot worker. No wheel or script thread waits for HTTP.
// Only artist and title are sent. The search result contributes a UUID,
// never a file path or URL. MSXML 6 defaults to prohibited DTDs.
namespace covers {
struct Http {
    HINTERNET h;
    ~Http(){if(h) WinHttpCloseHandle(h);}
};
std::vector<char> get(const wchar_t* host,const std::wstring& path,size_t limit) {
    Http session{WinHttpOpen(L"WheelBridge/0.9.1 (https://github.com/maruyamajin/wheel-bridge)",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h) return {};
    WinHttpSetTimeouts(session.h,3000,4000,4000,6000);
    Http connection{WinHttpConnect(session.h,host,INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!connection.h) return {};
    Http req{WinHttpOpenRequest(connection.h,L"GET",path.c_str(),nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_ESCAPE_DISABLE)};
    if(!req.h) return {};
    DWORD disable=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof disable);
    if(!WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))return {};
    DWORD status=0,len=sizeof status;
    if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&len,nullptr)||status!=200)return {};
    std::vector<char> data;
    for(;;){
        char buf[8192]; DWORD got=0;
        if(!WinHttpReadData(req.h,buf,sizeof buf,&got)||data.size()+got>limit)return {};
        if(!got) break;
        data.insert(data.end(),buf,buf+got);
    }
    return data;
}
std::wstring escaped(const std::string& s) {
    std::wstring out;
    const wchar_t* hex=L"0123456789ABCDEF";
    for(unsigned char c:s) {
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9'))out+=c;
        else {if(c=='"'||c=='\\')out+=L"%5C";out+=L'%';out+=hex[c>>4];out+=hex[c&15];}
    }
    return out;
}
std::wstring wide(const std::string& s) {
    if(s.empty()) return {};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
    std::wstring out(n,L' ');
    if(n) MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),out.data(),n);
    return out;
}
bool uuid(const std::wstring& id) {
    if(id.size()!=36)return false;
    for(size_t i=0;i<36;i++) {
        if(i==8||i==13||i==18||i==23){if(id[i]!='-')return false;}
        else if(!iswxdigit(id[i]) || id[i]>127)return false;
    }
    return true;
}
struct Bstr {
    BSTR b;
    explicit Bstr(const wchar_t* s):b(SysAllocString(s)){}
    ~Bstr(){SysFreeString(b);}
};
std::wstring value(IXMLDOMNode* node,const wchar_t* path) {
    Bstr query(path);
    IXMLDOMNode* result=nullptr;
    if(node->selectSingleNode(query.b,&result)!=S_OK||!result)return {};
    BSTR v=nullptr;
    result->get_text(&v);result->Release();
    std::wstring s=v?v:L"";
    SysFreeString(v);
    return s;
}
std::wstring match(const std::string& xml,const std::string& title,const std::string& artist) {
    if(xml.empty()||title.empty()||artist.empty())return {};
    IXMLDOMDocument2* doc=nullptr;
    const CLSID cls={0x88d96a05,0xf192,0x11d4,{0xa6,0x5f,0x00,0x40,0x96,0x32,0x51,0xe5}};
    if(FAILED(CoCreateInstance(cls,nullptr,CLSCTX_INPROC_SERVER,__uuidof(IXMLDOMDocument2),(void**)&doc)))return {};
    doc->put_async(VARIANT_FALSE);
    doc->put_resolveExternals(VARIANT_FALSE);
    doc->put_validateOnParse(VARIANT_FALSE);
    Bstr input(wide(xml).c_str());
    VARIANT_BOOL ok=VARIANT_FALSE;
    std::wstring id;
    if(SUCCEEDED(doc->loadXML(input.b,&ok))&&ok){
        Bstr q(L"//*[local-name()='recording-list']/*[local-name()='recording']");
        IXMLDOMNodeList* rows=nullptr;
        if(doc->selectNodes(q.b,&rows)==S_OK && rows) {
            IXMLDOMNode* row=nullptr;
            while(rows->nextNode(&row)==S_OK && row){
                const auto t=value(row,L"*[local-name()='title']");
                const auto a=value(row,L"*[local-name()='artist-credit']/*[local-name()='name-credit']/*[local-name()='artist']/*[local-name()='name']");
                if(!t.empty()&&!a.empty()&&!_wcsicmp(t.c_str(),wide(title).c_str())&&!_wcsicmp(a.c_str(),wide(artist).c_str()))
                    id=value(row,L"*[local-name()='release-list']/*[local-name()='release']/*[local-name()='release-group']/@id");
                row->Release();
                if(uuid(id))break;
            }
            rows->Release();
        }
    }
    doc->Release();
    return uuid(id)?id:L"";
}
struct Job{std::string title,artist;std::wstring path;HMODULE module;};
std::atomic<bool> busy{false};
void download(const Job& job){
    auto xml=get(L"musicbrainz.org",L"/ws/2/recording/?fmt=xml&limit=5&query=recording%3A%22"+
        escaped(job.title)+L"%22%20AND%20artist%3A%22"+escaped(job.artist)+L"%22",512*1024);
    auto id=match(std::string(xml.begin(),xml.end()),job.title,job.artist);
    if(id.empty()||supersededByReload())return;
    auto img=get(L"coverartarchive.org",L"/release-group/"+id+L"/front-250",1024*1024);
    if(img.size()<100||supersededByReload())return;
    const bool jpeg=!std::memcmp(img.data(),"\xff\xd8\xff",3);
    if(!jpeg && std::memcmp(img.data(),"\x89PNG\r\n\x1a\n",8))return;
    auto file=job.path+(jpeg?L".jpg":L".png");
    auto tmp=file+L".part";
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return;
    DWORD wrote=0;
    BOOL ok=WriteFile(h,img.data(),DWORD(img.size()),&wrote,nullptr);
    CloseHandle(h);
    if(!ok || wrote!=img.size() || !MoveFileW(tmp.c_str(),file.c_str())) DeleteFileW(tmp.c_str());
}
DWORD WINAPI run(void* p){
    auto job=static_cast<Job*>(p);
    HMODULE module=job->module;
    if(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){
        try {download(*job);} catch(...) {}
        CoUninitialize();
    }
    delete job;
    busy=false;
    FreeLibraryAndExitThread(module,0);
}
bool queue(const std::string& title,const std::string& artist,const std::wstring& path) {
    static uint64_t next=0;
    if(title.empty()||artist.empty()||title.size()>160||artist.size()>160||GetTickCount64()<next||busy.exchange(true))return false;
    auto j=new Job{title,artist,path,nullptr};
    if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&run),&j->module)){
        if(HANDLE thread=CreateThread(nullptr,0,run,j,0,nullptr)){
            CloseHandle(thread); next=GetTickCount64()+6000;return true;
        }
        FreeLibrary(j->module);
    }
    delete j;busy=false;return false;
}
}
