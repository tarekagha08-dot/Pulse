#pragma once
#include <array>
namespace pulse {
enum Metric { Attempt, Deaths, Accuracy, Assisted, Progress, Fps, Cps, AttemptTime, SessionTime, Position, Frames, Best, Count };
inline constexpr std::array<char const*,Count> metricNames={"Attempts","Noclip deaths","Noclip accuracy","Assisted indicator","Level progress","Frame rate","Clicks per second","Attempt time","Session time","Player position","Frame count","Session best"};
inline constexpr char const* anchors[]={"Top left","Top center","Top right","Bottom left","Bottom center","Bottom right"};
}
