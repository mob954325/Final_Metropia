#pragma once

// UI-only timing, independent of damage calculations and the widget asset.
namespace MetropiaDamagePresentation
{
struct FFrame
{
    float Scale = 1.f;
    float Rise = 0.f;
    float Opacity = 1.f;
    bool bFinished = false;
};

inline FFrame Sample(double ElapsedSeconds)
{
    const double Time = ElapsedSeconds > 0.0 ? ElapsedSeconds : 0.0;
    FFrame Frame;
    if (Time < 0.1)
    {
        Frame.Scale = static_cast<float>(0.6 + 0.7 * Time / 0.1);
    }
    else if (Time < 0.18)
    {
        Frame.Scale = static_cast<float>(1.3 - 0.3 * (Time - 0.1) / 0.08);
    }
    else
    {
        const double Progress = Time >= 0.55 ? 1.0 : (Time - 0.18) / 0.37;
        Frame.Rise = static_cast<float>(48.0 * Progress);
        Frame.Opacity = static_cast<float>(1.0 - Progress);
        Frame.bFinished = Time >= 0.55;
    }
    return Frame;
}

inline double DelayForNumber(int Index)
{
    return Index > 0 ? Index * 0.1 : 0.0;
}
}
