#pragma once
namespace pulse {
class AutoDeafen {
    bool fired=false, outstanding=false;
public:
    void progress(float percent);
    void end();
    void reset();
};
}
