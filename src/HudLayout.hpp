#pragma once
#include <array>
namespace pulse {
enum Metric { Attempt, Deaths, Accuracy, RetiredAssisted, Progress, Fps, Cps, AttemptTime, SessionTime, RetiredPosition, RetiredFrames, Best, LocalClock, Jumps, ReplayState, Count };
inline constexpr std::array<char const*,Count> metricNames={"Attempts","Noclip deaths","Noclip accuracy","","Level progress","Frame rate","Clicks per second","Attempt time","Session time","","","Best run","Clock","Jumps","Replay state"};
inline constexpr bool availableMetric(int index) { return metricNames[index][0] != '\0'; }
inline constexpr char const* anchors[]={"Top left","Top center","Top right","Bottom left","Bottom center","Bottom right"};
}
