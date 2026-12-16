#pragma once
#include <array>
#include <cmath>
#include <optional>
namespace pulse {
class HudNumber {
    std::optional<double> value;

public:
    void reset() { value.reset(); }

    double update(double target, double dt, double response = .035) {
        if (!value || dt > .20) value = target;
        else if (dt > 0.) value = std::lerp(*value,target,-std::expm1(-dt / response));
        return *value;
    }
};

enum Metric { Attempt, Deaths, Accuracy, RetiredAssisted, Progress, Fps, Cps, AttemptTime, SessionTime, RetiredPosition, RetiredFrames, Best, LocalClock, Jumps, ReplayState, Count };
inline constexpr std::array<char const*,Count> metricNames={"Attempts","Noclip deaths","Noclip accuracy","","Level progress","Frame rate","Clicks per second","Attempt time","Session time","","","Best run","Clock","Jumps","Replay state"};
inline constexpr bool availableMetric(int index) { return metricNames[index][0] != '\0'; }
inline constexpr char const* anchors[]={"Top left","Top center","Top right","Bottom left","Bottom center","Bottom right"};
}
