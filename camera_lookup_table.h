#pragma once
#include <array>
#include "camera_data_processing.h"

namespace camera_data_processing {
// TEST ONLY: full RGB ranges force every captured square to match. Labels were randomly
// assigned for software testing and are not validated test interpretations.
// Format: { square (0=all), {min R,G,B}, {max R,G,B}, "result" }
// All channel limits are inclusive. First matching entry wins.
inline const std::array<LookupEntry, 4> LOOKUP_TABLE = {{
    {1, {0, 0, 0}, {255, 255, 255}, "Leukocytes - Small"},
    {2, {0, 0, 0}, {255, 255, 255}, "pH - 6.5"},
    {3, {0, 0, 0}, {255, 255, 255}, "Protein - Trace"},
    {4, {0, 0, 0}, {255, 255, 255}, "Nitrite - Positive"},
}};
}
