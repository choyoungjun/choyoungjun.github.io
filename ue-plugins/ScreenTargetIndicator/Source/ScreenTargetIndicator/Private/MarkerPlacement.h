#pragma once
#include <cmath>
#include <algorithm>

namespace ScreenTargetMath
{
    struct Result { double X,Y,DX,DY; bool Edge; };
    // Coordinates relative to view centre. Input Z test is provided by the caller.
    inline Result Place(double ClipX,double ClipY,double W,bool Behind,
                        double HalfW,double HalfH,double MarginX,double MarginY)
    {
        const double X=ClipX*HalfW, Y=-ClipY*HalfH;
        const double A=(std::max)(1.0,HalfW-MarginX);
        const double B=(std::max)(1.0,HalfH-MarginY);
        const double Ratio=(std::max)(std::abs(X)/A,std::abs(Y)/B);
        // Compare before dividing so the camera plane is well defined.
        if (!Behind && W>1.e-7 && Ratio<=W)
            return {X/W,Y/W,0,0,false};
        // Exactly behind the camera has no unique bearing. Use the lower edge.
        if (Ratio<=1.e-7*(std::max)(1.,std::abs(W)))
            return {0,B,0,1,true};
        const double Len=std::hypot(X,Y);
        return {X/Ratio,Y/Ratio,X/Len,Y/Len,true};
    }
}
