#pragma once
#include <windows.h>
#include <filesystem>
#include <optional>
#include <string>
namespace localfile {
namespace fs=std::filesystem;
struct File {
    HANDLE h;
    ~File(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
};
inline bool regular(DWORD flags){
    return flags!=INVALID_FILE_ATTRIBUTES && !(flags&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
}
inline bool absentOrFile(const fs::path& p){
    DWORD flags=GetFileAttributesW(p.c_str());
    return regular(flags)||(flags==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND);
}
using Bytes=std::optional<std::string>;
inline Bytes read(const fs::path& p){
    if(!absentOrFile(p))throw E_ACCESSDENIED;
    File f{CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
    if(f.h==INVALID_HANDLE_VALUE){
        if(GetLastError()==ERROR_FILE_NOT_FOUND)return {};
        throw E_ACCESSDENIED;
    }
    LARGE_INTEGER n{};
    if(!GetFileSizeEx(f.h,&n)||n.QuadPart>4096)throw E_FAIL;
    std::string data(size_t(n.QuadPart),'\0');
    DWORD got{};
    if(!ReadFile(f.h,data.data(),DWORD(data.size()),&got,nullptr)||got!=data.size())throw E_FAIL;
    return data;
}
inline bool replace(const fs::path& p,const std::string& bytes){
    if(!absentOrFile(p))return false;
    auto tmp=p;
    tmp+=L".tmp."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64());
    bool ready=false;
    {
        File f{CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr)};
        if(f.h==INVALID_HANDLE_VALUE)return false;
        DWORD n{};
        ready=WriteFile(f.h,bytes.data(),DWORD(bytes.size()),&n,nullptr)!=FALSE;
        ready=ready&&n==bytes.size()&&FlushFileBuffers(f.h);
    }
    if(ready && MoveFileExW(tmp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(tmp.c_str());return false;
}
}
