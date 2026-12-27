#include "focus/focus.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <chrono>
#include <cmath>

#define REQUIRE(x) do { if(!(x)) throw std::runtime_error("failed at line " + std::to_string(__LINE__) + ": " #x); } while(false)
namespace fs=std::filesystem;
using namespace focus;
// Optional UI validation touches only this test thread's temporary modal dialog.
bool dialogDone=false;
void CALLBACK confirm(HWND,UINT,UINT_PTR timer,DWORD){
    HWND dlg=GetActiveWindow();
    if(!dlg||GetWindowThreadProcessId(dlg,nullptr)!=GetCurrentThreadId()||!GetDlgItem(dlg,105))return;
    KillTimer(nullptr,timer);
    SetDlgItemInt(dlg,100,3,FALSE);
    SetDlgItemInt(dlg,101,0,FALSE);
    SetDlgItemInt(dlg,102,2,FALSE);
    SetDlgItemInt(dlg,103,19,FALSE);
    SetDlgItemInt(dlg,104,3,FALSE);
    SetDlgItemInt(dlg,105,6,FALSE);
    dialogDone=true;
    SendMessageW(dlg,WM_COMMAND,IDOK,0);
}
int main(int argc,char** argv)try{
    const auto dir=fs::temp_directory_path()/("SlowDesk-Clock-"+std::to_string(GetCurrentProcessId())+"-"
        +std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    REQUIRE(fs::create_directory(dir));
    struct Temp{
        fs::path root;
        ~Temp(){ std::error_code ec;fs::remove_all(root,ec); }
    } temp{dir};
    auto a=dir/"focus.dat",b=dir/"focus.bak";
    {
        Companion c(dir);
        const auto& s=c.state();
        auto choose=[&](int id){ REQUIRE(c.command(id,nullptr)); };
        REQUIRE(!s.active&&!s.chime&&!s.paused);
        REQUIRE(!c.command(1999,nullptr)&&!c.command(3000,nullptr));
        REQUIRE(c.setPlan(17,3,2,8,3,6));
        REQUIRE(!c.setPlan(0,5,1,8,4,6));
        REQUIRE(!c.setPlan(10,5,1,8,0,6));
        choose(2007);
        REQUIRE(s.mode==Mode::Study&&s.round==1&&s.rounds==2&&s.remaining==1020);
        REQUIRE(c.advance(1019,true)==Event::None&&s.remaining==1);
        REQUIRE(c.advance(1,true)==Event::Break&&s.resting&&s.mode==Mode::Rest&&s.remaining==180);
        REQUIRE(c.advance(181,true)==Event::Resume&&s.round==2&&s.remaining==1019);
        REQUIRE(c.advance(1019,true)==Event::Break&&s.resting);
        REQUIRE(c.advance(180,true)==Event::Done&&!s.active&&s.total==2040);
        REQUIRE(c.advance(1234,true)==Event::None&&s.total==2040);
        choose(2000); REQUIRE(s.remaining==25*60&&s.rounds==2);
        choose(2022); REQUIRE(s.resting&&s.remaining==300);
        choose(2022); REQUIRE(!s.resting&&s.round==2);
        choose(2021); REQUIRE(!s.active&&s.total==2040);
        choose(2001); REQUIRE(s.remaining==50*60);
        choose(2002); REQUIRE(s.remaining==90*60);
        choose(2003); REQUIRE(s.remaining==-1&&s.mode==Mode::Free);
        c.advance(10,true);
        c.advance(900,false);REQUIRE(s.paused&&s.elapsed==10);
        c.advance(10,true);REQUIRE(!s.paused&&s.elapsed==20);
        choose(2020);c.advance(999,true);REQUIRE(s.paused&&s.elapsed==20);
        choose(2020);c.advance(40,true);REQUIRE(!s.paused&&s.elapsed==60&&s.total==2100);
        choose(2021);
        for(int start=2010;start<=2015;++start){
            constexpr int times[]={60,180,300,600,900,480};
            choose(start); REQUIRE(s.remaining==times[start-2010]);
            REQUIRE(c.advance(s.remaining,true)==Event::Done);
        }
        choose(2011);
        REQUIRE(s.guide&&s.showTimer&&!s.label.empty());
        c.advance(3,true); REQUIRE(std::abs(s.pulse-1)<.01);
        choose(2020);c.advance(10,true);REQUIRE(std::abs(s.pulse-1)<.01);
        choose(2020);c.advance(6,true);REQUIRE(std::abs(s.pulse)<.01);
        choose(2023);choose(2024);choose(2025);
        REQUIRE(!s.guide&&s.label.empty()&&s.chime&&s.total==2100);
        choose(2016);c.advance(3600,true);REQUIRE(s.remaining==-1&&s.elapsed==3600);
        choose(2004);c.advance(121,true);REQUIRE(s.mode==Mode::Read&&s.total==2221);
        auto h=CreatePopupMenu();REQUIRE(h);
        c.menu(h);REQUIRE(GetMenuItemCount(h)==1&&GetMenuItemCount(GetSubMenu(h,0))>=8);DestroyMenu(h);
        c.flush();
    }
    REQUIRE(fs::exists(a)&&fs::exists(b));
    std::ofstream(a)<<"damaged";
    {
        Companion c(dir);
        const auto& s=c.state();
        REQUIRE(s.active&&s.paused&&s.mode==Mode::Read&&s.rounds==1);
        REQUIRE(!s.showTimer&&s.chime&&s.total==2221);
        c.advance(600,true);REQUIRE(s.total==2221);
        c.command(2020,nullptr);c.advance(10,true);REQUIRE(s.total==2231);
        c.command(2021,nullptr);c.flush();
    }
    {
        Companion c(dir); REQUIRE(c.state().total==2231&&!c.state().active);
        c.command(2007,nullptr); REQUIRE(c.state().rounds==2&&c.state().remaining==17*60);
        c.command(2021,nullptr);
        c.command(2006,nullptr); Sleep(1120); c.update(true);
        REQUIRE(c.state().elapsed>=1&&c.state().elapsed<=3);
        c.update(false);int frozen=c.state().elapsed;
        Sleep(1120); c.update(true);REQUIRE(c.state().elapsed==frozen);
    }
    if(argc==2&&std::string(argv[1])=="dialog"){
        Companion c(dir);
        REQUIRE(SetTimer(nullptr,0,150,confirm));
        c.command(2026,nullptr);
        REQUIRE(dialogDone);
        c.command(2007,nullptr); REQUIRE(c.state().rounds==2&&c.state().remaining==180);
        REQUIRE(c.advance(180,true)==Event::Resume&&c.state().round==2);
        REQUIRE(c.advance(180,true)==Event::Done);
        c.command(2015,nullptr); REQUIRE(c.state().remaining==19*60);
        std::cout<<"PASS native modal dialog and no-break plan\n";
    }
    std::ofstream(a)<<"SlowDeskFocus 9\nfuture";
    {
        Companion c(dir); REQUIRE(c.state().readOnly);
        c.command(2006,nullptr); c.advance(10,true); c.flush();
        std::string line; std::getline(std::ifstream(a),line);REQUIRE(line=="SlowDeskFocus 9");
    }
    std::ofstream(a)<<"corrupt";std::ofstream(b)<<"bad";
    {
        Companion c(dir);
        REQUIRE(c.state().readOnly&&!c.state().active);
    }
    std::cout<<"PASS custom focus, presets, multi-round, break, pause, skip, stats, breath, ambient, crash recovery, lock, real timing and protected storage\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
