#pragma once
#include <algorithm>
#include <cmath>

namespace HeadGaze
{
    inline bool Accept(double Yaw, double Pitch, double Side, double Up, double Down, double Margin, bool& Outside)
    {
        const double Pad = Outside ? std::max(0., Margin) : 0.;
        Outside = std::abs(Yaw) > std::max(0., std::min(179., Side) - Pad)
            || Pitch > std::max(0., std::min(89., Up) - Pad)
            || -Pitch > std::max(0., std::min(89., Down) - Pad);
        return !Outside;
    }
}
