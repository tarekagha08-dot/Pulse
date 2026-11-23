#include "AutoDeafen.hpp"
#include "Config.hpp"
#include <windows.h>
namespace pulse {
static bool toggleDiscord() {
    INPUT chord[2]{};
    for (auto& event:chord) { event.type=INPUT_KEYBOARD; event.ki.wVk=VK_F10; }
    chord[1].ki.dwFlags=KEYEVENTF_KEYUP;
    auto count=SendInput(2,chord,sizeof(INPUT));
    if (count==1) SendInput(1,&chord[1],sizeof(INPUT));
    return count!=0;
}
void AutoDeafen::progress(float p) {
    auto& c=Config::get();
    if (!c.audio) { end(); return; }
    if (fired || p<c.threshold) return;
    fired=true;
    outstanding=toggleDiscord();
}
void AutoDeafen::end() {
    if (outstanding) {
        auto& c=Config::get();
        if (c.restore) toggleDiscord();
        else { c.audio=false; c.save(); } // Re-arm manually after restoring Discord.
    }
    outstanding=false;
}
void AutoDeafen::reset() { end(); fired=false; }
}
