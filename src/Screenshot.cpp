#include <Geode/Geode.hpp>
#include <asp/fs/std.hpp>
#include <windows.h>
#include <chrono>
#include <filesystem>
namespace pulse {
using namespace geode::prelude;
static bool copyImage(CCImage* image) {
    auto w=image->getWidth(),h=image->getHeight();
    size_t count=size_t(w)*h;
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,sizeof(BITMAPINFOHEADER)+count*4);
    if(!memory) return false;
    auto info=static_cast<BITMAPINFOHEADER*>(GlobalLock(memory));
    if(!info) {GlobalFree(memory);return false;}
    *info={};info->biSize=sizeof(*info);info->biWidth=w;info->biHeight=-int(h);
    info->biPlanes=1;info->biBitCount=32;info->biCompression=BI_RGB;
    auto pixels=reinterpret_cast<unsigned char*>(info+1);
    auto source=image->getData();
    for(size_t i=0;i<count;++i) {
        pixels[i*4]=source[i*4+2];pixels[i*4+1]=source[i*4+1];
        pixels[i*4+2]=source[i*4];pixels[i*4+3]=255;
    }
    GlobalUnlock(memory);
    bool copied=false;
    if(OpenClipboard(GetActiveWindow())) {
        if(EmptyClipboard()) copied=SetClipboardData(CF_DIB,memory)!=nullptr;
        CloseClipboard();
    }
    if(!copied) GlobalFree(memory);
    return copied;
}
void capture(CCNode* overlay,int mode) {
    auto director=CCDirector::get(); auto scene=director->getRunningScene();
    if(!scene) return;
    auto size=director->getWinSize();
    auto target=CCRenderTexture::create(int(size.width),int(size.height),kCCTexture2DPixelFormat_RGBA8888,GL_DEPTH24_STENCIL8);
    if(!target) {Notification::create("Could not allocate screenshot")->show();return;}
    overlay->setVisible(false);
    target->beginWithClear(0,0,0,1);scene->visit();target->end();
    overlay->setVisible(true);
    auto image=target->newCCImage(true);
    if(!image) {Notification::create("Screenshot readback failed")->show();return;}
    bool saved=false,copied=false;
    if(mode!=1) {
        auto directory = (Mod::get()->getSaveDir()/"screenshots").toStdPath();
        if (directory.isOk()) {
            auto const& dir = directory.unwrap();
            std::error_code ec;
            std::filesystem::create_directories(dir,ec);
            auto tick=std::chrono::system_clock::now().time_since_epoch().count();
            if (!ec) saved=image->saveToFile((dir/(std::to_string(tick)+".png")).string().c_str());
        }
    }
    if(mode!=2) copied=copyImage(image);
    image->release();
    Notification::create(saved&&copied?"Saved and copied":saved?"Screenshot saved":copied?"Copied to clipboard":"Capture failed")->show();
}
}
