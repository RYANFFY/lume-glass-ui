#include "platform/windows/ui_integrity.h"
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <fstream>
#include <string_view>
#include <thread>

namespace lume::platform::windows {
namespace {
#include "ui_integrity_manifest.h"
namespace fs=std::filesystem;
std::wstring Native(const fs::path& path){
    auto text=path.wstring();std::replace(text.begin(),text.end(),L'/',L'\\');
    if(text.rfind(L"\\\\?\\",0)==0)return text;
    if(text.rfind(L"\\\\",0)==0)return L"\\\\?\\UNC\\"+text.substr(2);
    return L"\\\\?\\"+text;
}
struct Handle {
    HANDLE value=INVALID_HANDLE_VALUE;
    explicit Handle(HANDLE file):value(file){}
    ~Handle(){if(value!=INVALID_HANDLE_VALUE)CloseHandle(value);}
};
struct Hash {
    BCRYPT_ALG_HANDLE algorithm=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    Hash(){
        if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0)
            BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0);
    }
    ~Hash(){if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);}
    bool Add(const void* data,ULONG length){return hash&&BCryptHashData(hash,static_cast<PUCHAR>(const_cast<void*>(data)),length,0)>=0;}
    std::string Finish(){
        std::array<UCHAR,32> digest{};
        if(!hash||BCryptFinishHash(hash,digest.data(),static_cast<ULONG>(digest.size()),0)<0)return {};
        std::string text;constexpr char hex[]="0123456789abcdef";
        for(const auto byte:digest){text+=hex[byte>>4];text+=hex[byte&15];}return text;
    }
};
bool Relative(const UiIntegrityEntry& entry){
    if(entry.relative.empty()||entry.relative.size()>240||entry.relative.find_first_of(L"\\:")!=entry.relative.npos||
       entry.sha256.size()!=64||entry.sha256.find_first_not_of("0123456789abcdef")!=entry.sha256.npos||entry.bytes>64ULL*1024*1024)return false;
    const fs::path path(entry.relative);
    if(path.is_absolute()||path.has_root_path())return false;
    for(const auto& part:path)if(part.empty()||part==L"."||part==L".."||part.native().back()==L'.'||part.native().back()==L' ')return false;
    return true;
}
bool Directory(const fs::path& root,bool create){
    if(!root.is_absolute())return false;
    auto current=root.root_path();
    for(const auto& part:root.relative_path()){
        if(part==L"."||part==L"..")return false;
        current/=part;
        auto attributes=GetFileAttributesW(Native(current).c_str());
        if(attributes==INVALID_FILE_ATTRIBUTES&&create){
            if(!CreateDirectoryW(Native(current).c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
            attributes=GetFileAttributesW(Native(current).c_str());
        }
        if(attributes==INVALID_FILE_ATTRIBUTES||!(attributes&FILE_ATTRIBUTE_DIRECTORY)||(attributes&FILE_ATTRIBUTE_REPARSE_POINT))return false;
    }
    return true;
}
bool Matches(const fs::path& root,const UiIntegrityEntry& entry){
    const auto path=root/fs::path(entry.relative);
    if(!Directory(path.parent_path(),false))return false;
    Handle file(CreateFileW(Native(path).c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
    BY_HANDLE_FILE_INFORMATION info{};
    if(file.value==INVALID_HANDLE_VALUE||!GetFileInformationByHandle(file.value,&info)||
        (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||
        ((static_cast<std::uint64_t>(info.nFileSizeHigh)<<32)|info.nFileSizeLow)!=entry.bytes)return false;
    Hash hash;std::array<unsigned char,65536> buffer{};DWORD read=0;
    for(;;){
        if(!ReadFile(file.value,buffer.data(),static_cast<DWORD>(buffer.size()),&read,nullptr))return false;
        if(!read)break;
        if(!hash.Add(buffer.data(),read))return false;
    }
    return hash.Finish()==entry.sha256;
}
struct FastStamp {
    std::uint64_t volume=0,index=0,size=0,created=0,written=0;
    std::uint32_t attributes=0;
};
bool Stamp(const fs::path& root,const UiIntegrityEntry& entry,FastStamp& output){
    const auto path=root/fs::path(entry.relative);
    Handle file(CreateFileW(Native(path).c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,nullptr));
    BY_HANDLE_FILE_INFORMATION info{};
    if(file.value==INVALID_HANDLE_VALUE||!GetFileInformationByHandle(file.value,&info)||
       (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
    const auto size=(static_cast<std::uint64_t>(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
    if(size!=entry.bytes)return false;
    output.volume=info.dwVolumeSerialNumber;
    output.index=(static_cast<std::uint64_t>(info.nFileIndexHigh)<<32)|info.nFileIndexLow;
    output.size=size; output.attributes=info.dwFileAttributes;
    output.created=(static_cast<std::uint64_t>(info.ftCreationTime.dwHighDateTime)<<32)|info.ftCreationTime.dwLowDateTime;
    output.written=(static_cast<std::uint64_t>(info.ftLastWriteTime.dwHighDateTime)<<32)|info.ftLastWriteTime.dwLowDateTime;
    return true;
}
void Append(std::vector<unsigned char>& out,const void* data,std::size_t size){
    const auto* bytes=static_cast<const unsigned char*>(data);
    out.insert(out.end(),bytes,bytes+size);
}
template<class T> void AppendValue(std::vector<unsigned char>& out,const T& value){Append(out,&value,sizeof(value));}
std::string DigestBytes(const std::vector<unsigned char>& bytes){
    Hash hash; return hash.Add(bytes.data(),static_cast<ULONG>(std::min<std::size_t>(bytes.size(),0xffffffffu)))
        ? hash.Finish() : std::string{};
}
bool ReadSmall(const fs::path& path,std::vector<unsigned char>& output){
    Handle file(CreateFileW(Native(path).c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
    LARGE_INTEGER size{};
    if(file.value==INVALID_HANDLE_VALUE||!GetFileSizeEx(file.value,&size)||size.QuadPart<=0||size.QuadPart>4*1024*1024)
        return false;
    output.resize(static_cast<std::size_t>(size.QuadPart));
    DWORD read=0;
    return ReadFile(file.value,output.data(),static_cast<DWORD>(output.size()),&read,nullptr)&&read==output.size();
}
fs::path TrustedIndexPath(const fs::path& cache){
    if(cache.empty()||!cache.has_parent_path())return {};
    std::wstring identity;
    const std::string_view value=BuiltUiIdentity();
    for(const char c:value)identity.push_back(static_cast<wchar_t>(static_cast<unsigned char>(c)));
    return cache.parent_path()/(L"ui-trust-"+identity+L".bin");
}
bool SaveTrustedIndex(const fs::path& cache,const fs::path& ui,const std::vector<UiIntegrityEntry>& entries){
    const auto path=TrustedIndexPath(cache);
    if(path.empty()||!Directory(path.parent_path(),true))return false;
    const std::string identity=BuiltUiIdentity();
    const std::string root=ui.u8string();
    std::vector<unsigned char> bytes;
    const char magic[8]={'L','U','I','T','R','U','S','T'};
    Append(bytes,magic,8);
    const std::uint32_t version=1,count=static_cast<std::uint32_t>(entries.size());
    const std::uint32_t identitySize=static_cast<std::uint32_t>(identity.size());
    const std::uint32_t rootSize=static_cast<std::uint32_t>(root.size());
    AppendValue(bytes,version);AppendValue(bytes,count);AppendValue(bytes,identitySize);AppendValue(bytes,rootSize);
    Append(bytes,identity.data(),identity.size());Append(bytes,root.data(),root.size());
    for(const auto& entry:entries){
        FastStamp stamp;
        if(!Stamp(ui,entry,stamp))return false;
        const std::string relative=fs::path(entry.relative).u8string();
        const std::uint32_t length=static_cast<std::uint32_t>(relative.size());
        AppendValue(bytes,length);Append(bytes,relative.data(),relative.size());
        AppendValue(bytes,stamp.volume);AppendValue(bytes,stamp.index);AppendValue(bytes,stamp.size);
        AppendValue(bytes,stamp.created);AppendValue(bytes,stamp.written);AppendValue(bytes,stamp.attributes);
    }
    const auto digest=DigestBytes(bytes);
    if(digest.size()!=64)return false;
    Append(bytes,digest.data(),digest.size());
    const auto temporary=path.wstring()+L".tmp";
    {
        Handle output(CreateFileW(Native(temporary).c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,
            FILE_ATTRIBUTE_HIDDEN|FILE_FLAG_WRITE_THROUGH,nullptr));
        DWORD written=0;
        if(output.value==INVALID_HANDLE_VALUE||!WriteFile(output.value,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)||
           written!=bytes.size()||!FlushFileBuffers(output.value)){DeleteFileW(Native(temporary).c_str());return false;}
    }
    if(!MoveFileExW(Native(temporary).c_str(),Native(path).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(Native(temporary).c_str());return false;
    }
    return true;
}
bool TrustedIndexMatches(const fs::path& cache,const fs::path& ui,const std::vector<UiIntegrityEntry>& entries){
    std::vector<unsigned char> bytes;
    const auto indexPath=TrustedIndexPath(cache);
    if(indexPath.empty()||!ReadSmall(indexPath,bytes)||bytes.size()<8+16+64||
       std::memcmp(bytes.data(),"LUITRUST",8)!=0)return false;
    const std::size_t body=bytes.size()-64;
    std::vector<unsigned char> prefix(bytes.begin(),bytes.begin()+static_cast<std::ptrdiff_t>(body));
    if(DigestBytes(prefix)!=std::string(reinterpret_cast<const char*>(bytes.data()+body),64))return false;
    std::size_t at=8;
    const auto take=[&](void* target,std::size_t size){if(at+size>body)return false;std::memcpy(target,bytes.data()+at,size);at+=size;return true;};
    std::uint32_t version=0,count=0,identitySize=0,rootSize=0;
    if(!take(&version,4)||!take(&count,4)||!take(&identitySize,4)||!take(&rootSize,4)||version!=1||count!=entries.size()||
       identitySize!=std::strlen(BuiltUiIdentity())||rootSize>32768||at+identitySize+rootSize>body)return false;
    if(std::memcmp(bytes.data()+at,BuiltUiIdentity(),identitySize)!=0)return false; at+=identitySize;
    const auto root=ui.u8string();
    if(root.size()!=rootSize||std::memcmp(bytes.data()+at,root.data(),rootSize)!=0)return false; at+=rootSize;
    for(const auto& entry:entries){
        std::uint32_t length=0;
        if(!take(&length,4)||length>1024||at+length>body)return false;
        const auto relative=fs::path(entry.relative).u8string();
        if(relative.size()!=length||std::memcmp(bytes.data()+at,relative.data(),length)!=0)return false; at+=length;
        FastStamp saved,current;
        if(!take(&saved.volume,8)||!take(&saved.index,8)||!take(&saved.size,8)||!take(&saved.created,8)||
           !take(&saved.written,8)||!take(&saved.attributes,4)||!Stamp(ui,entry,current))return false;
        if(saved.volume!=current.volume||saved.index!=current.index||saved.size!=current.size||
           saved.created!=current.created||saved.written!=current.written||saved.attributes!=current.attributes)return false;
    }
    return at==body;
}
bool CopyVerified(const fs::path& source,const fs::path& cache,const UiIntegrityEntry& entry){
    const auto from=source/fs::path(entry.relative),to=cache/fs::path(entry.relative);
    if(!Directory(from.parent_path(),false)||!Directory(to.parent_path(),true))return false;
    // Bound the snapshot before writing. It remains pinned against concurrent
    // write/delete and is checked again before the atomic destination rename.
    Handle input(CreateFileW(Native(from).c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
    BY_HANDLE_FILE_INFORMATION info{};
    if(input.value==INVALID_HANDLE_VALUE||!GetFileInformationByHandle(input.value,&info)||
        (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||
        ((static_cast<std::uint64_t>(info.nFileSizeHigh)<<32)|info.nFileSizeLow)!=entry.bytes)return false;
    std::vector<unsigned char> bytes(static_cast<std::size_t>(entry.bytes));DWORD count=0;
    if(!bytes.empty()&&(!ReadFile(input.value,bytes.data(),static_cast<DWORD>(bytes.size()),&count,nullptr)||count!=bytes.size()))return false;
    Hash hash;
    if(!hash.Add(bytes.data(),static_cast<ULONG>(bytes.size()))||hash.Finish()!=entry.sha256)return false;
    const auto temporary=to.wstring()+L".repair-"+std::to_wstring(GetCurrentProcessId())+L".tmp";
    bool written=false;
    {
        Handle output(CreateFileW(Native(temporary).c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,
            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,nullptr));
        if(output.value==INVALID_HANDLE_VALUE)return false;
        written=WriteFile(output.value,bytes.data(),static_cast<DWORD>(bytes.size()),&count,nullptr)&&
            count==bytes.size()&&FlushFileBuffers(output.value);
    }
    if(!written){DeleteFileW(Native(temporary).c_str());return false;}
    const auto attributes=GetFileAttributesW(Native(to).c_str());
    if(attributes!=INVALID_FILE_ATTRIBUTES&&(attributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))){DeleteFileW(Native(temporary).c_str());return false;}
    if(!MoveFileExW(Native(temporary).c_str(),Native(to).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(Native(temporary).c_str());return false;
    }
    return Matches(cache,entry);
}
}
const std::vector<UiIntegrityEntry>& BuiltUiManifest(){return UiIntegrityEntries;}
const char* BuiltUiIdentity(){return UiIntegrityId;}
UiIntegrityResult PrepareUiDirectory(const fs::path& ui,const fs::path& backup,const fs::path& cache,
    const std::vector<UiIntegrityEntry>& entries){
    UiIntegrityResult result;
    if(entries.empty()){result.failedFile=L"UI manifest";return result;}
    for(const auto& entry:entries)
        if(!Relative(entry)){result.failedFile=L"UI manifest";return result;}
    // A trusted local index still checks every file's identity, size and
    // timestamps. Missing/corrupt indexes or any metadata change fall through
    // to the full SHA-256 verification below.
    if(TrustedIndexMatches(cache,ui,entries)){result.directory=ui;return result;}
    std::vector<unsigned char> failed(entries.size(),0);
    std::atomic<std::size_t> next{0};
    const unsigned workers=std::min<unsigned>(4,std::max<unsigned>(1,std::thread::hardware_concurrency()));
    std::vector<std::thread> verification;
    verification.reserve(workers);
    for(unsigned worker=0;worker<workers;++worker)
        verification.emplace_back([&]{
            for(;;){
                const auto index=next.fetch_add(1);
                if(index>=entries.size())return;
                failed[index]=Matches(ui,entries[index])?0:1;
            }
        });
    for(auto& worker:verification)worker.join();
    for(std::size_t index=0;index<entries.size();++index){
        if(!failed[index])continue;
        if(result.failedFile.empty())result.failedFile=entries[index].relative;
        ++result.damaged;
    }
    if(!result.damaged){
        SaveTrustedIndex(cache,ui,entries);
        result.directory=ui;return result;
    }
    // The installer already flushed and verified this independent copy. Prefer
    // it directly when intact: recovery must not copy the entire asset tree at boot.
    if(std::all_of(entries.begin(),entries.end(),[&](const auto& entry){return Matches(backup,entry);})){result.directory=backup;result.recovered=true;result.failedFile.clear();return result;}
    if(cache.empty())return result;
    const bool cached=std::all_of(entries.begin(),entries.end(),[&](const auto& entry){return Matches(cache,entry);});
    if(!cached){
        if(!Directory(cache,true))return result;
        for(const auto& entry:entries){
            if(Matches(cache,entry))continue;
            const auto source=Matches(ui,entry)?ui:backup;
            if(!Matches(source,entry)||!CopyVerified(source,cache,entry)){result.failedFile=entry.relative;return result;}
        }
    }
    result.directory=cache;result.recovered=true;result.failedFile.clear();return result;
}
}
