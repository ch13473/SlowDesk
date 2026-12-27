#include "store.hpp"
#include <windows.h>
#include <cstdio>
namespace fs=std::filesystem;
#include "atomic.hpp"
using namespace localfile;
Settings Store::load(){
    Settings s;
    try{
        fs::create_directories(root);
        if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw E_ACCESSDENIED;
        writable=true;
        original=read(root/"settings.dat");
        Settings other;
        auto status=original?parse(*original,s):Status::invalid;
        backup=read(root/"settings.bak");
        auto old=backup?parse(*backup,other):Status::invalid;
        loaded=true;
        if(status==Status::newer||old==Status::newer)readOnly=true;
        else if(status!=Status::ok){
            recovered=original.has_value()||old==Status::ok;
            if(old==Status::ok){s=other;save(s);}
        }
    }catch(...){readOnly=true;}
    return s;
}
bool Store::save(const Settings& s) noexcept{
    if(!loaded||readOnly||!valid(s))return false;
    try{
        auto file=root/"settings.dat",bak=root/"settings.bak";
        if(read(file)!=original||read(bak)!=backup)throw E_ACCESSDENIED;
        auto data=serialize(s);
        if(original==data)return true;
        Settings tmp;
        if(original&&parse(*original,tmp)==Status::ok&&backup!=original){
            if(!replace(bak,*original))throw E_FAIL;
            backup=original;
        }
        if(!replace(file,data))throw E_FAIL;
        original=std::move(data);
        return true;
    }catch(...){readOnly=true;return false;}
}
void Store::begin() noexcept{
    if(!writable)return;
    try{
        auto flag=root/"running.flag";
        interrupted=regular(GetFileAttributesW(flag.c_str()));
        if(!replace(flag,"SlowDesk 1\n"))readOnly=true;
        log(interrupted?"restart after interruption; built-in resources":"start");
        if(recovered)log("settings recovery");
        if(readOnly)log("settings read-only");
    }catch(...){readOnly=true;}
}
void Store::finish() noexcept{
    if(!writable)return;
    log("stop");
    try{
        auto flag=root/"running.flag";
        if(regular(GetFileAttributesW(flag.c_str())))DeleteFileW(flag.c_str());
    }catch(...){}
}
void Store::log(const char* event) const noexcept{
    if(!writable)return;
    try{
        auto p=root/"events.log",old=root/"events.old";
        if(!absentOrFile(p))return;
        std::error_code ec;
        auto size=fs::file_size(p,ec);
        if(!ec&&size>=65536){
            if(!absentOrFile(old)||!MoveFileExW(p.c_str(),old.c_str(),MOVEFILE_REPLACE_EXISTING))return;
        }
        File f{CreateFileW(p.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
        if(f.h==INVALID_HANDLE_VALUE)return;
        SYSTEMTIME t{};GetLocalTime(&t);
        char text[256];
        int n=snprintf(text,sizeof(text),"%04d-%02d-%02d %02d:%02d:%02d %.180s\r\n",
            t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,event);
        DWORD wrote{};
        if(n>0)WriteFile(f.h,text,DWORD(n),&wrote,nullptr);
    }catch(...){}
}
