#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <cctype>
#include <sstream>
#include <vector>
#include <Geode/Geode.hpp>
#include <asp/fs/std.hpp>
namespace pulse {
struct Replay {
    enum Mode { Idle, Record, Play };
    struct Event { double t; int button; bool down,first; };
    Mode armed=Idle,active=Idle;
    bool dispatching=false,block=true,autosave=false;
    double time=0;
    size_t cursor=0;
    std::vector<Event> events;
    std::string name="practice";
    static Replay& get() { static Replay r; return r; }
    static std::filesystem::path folder() { return (geode::Mod::get()->getSaveDir()/"replays").toStdPath(); }
    std::filesystem::path path() const {return folder()/(name+".pulse");}
    bool setName(std::string s) {
        if(s.empty() || s.size()>48 || !std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isalnum(c)||c=='-'||c=='_';})) return false;
        name=std::move(s);return true;
    }
    bool save() const {
        if(events.empty()) return false;
        std::error_code ec; std::filesystem::create_directories(folder(),ec);
        auto tmp=path(); tmp+=".tmp";
        std::ofstream out(tmp,std::ios::trunc); out<<"PULSE1\n"<<std::setprecision(17);
        for(auto& e:events) out<<e.t<<' '<<e.button<<' '<<e.down<<' '<<e.first<<'\n';
        out.close(); if(!out) return false;
        std::filesystem::rename(tmp,path(),ec);return !ec;
    }
    bool load() {
        if(active!=Idle) return false;
        std::ifstream in(path());std::string header; std::getline(in,header);
        if(header!="PULSE1") return false;
        std::vector<Event> parsed;
        for(std::string line;std::getline(in,line);) {
            std::istringstream row(line);Event e{};
            if(!(row>>e.t>>e.button>>e.down>>e.first) || !std::isfinite(e.t) || e.t<0 ||
                (!parsed.empty() && e.t<parsed.back().t) || e.button<1 || e.button>3 || parsed.size()>=1000000) return false;
            parsed.push_back(e);
        }
        if(parsed.empty() || in.bad()) return false;
        events.swap(parsed);return true;
    }
    void stop() {
        if(active==Record && autosave && !events.empty() && !save())
            geode::Notification::create("Replay auto-save failed")->show();
        active=Idle; armed=Idle; time=0; cursor=0;
    }
    void reset() {
        auto next=armed;stop();active=armed=next;
        if(active==Record) events.clear();
    }
};
}
