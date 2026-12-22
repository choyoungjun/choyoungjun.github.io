#pragma once
#include <algorithm>
namespace GuideLayout
{
    struct Rect { float X,Y,W,H; };
    inline bool Split(float W,float H,float L,float T,float R,float B, Rect (&Out)[4])
    {
        const bool Good = L>=0 && T>=0 && R<=W && B<=H && R-L>=1 && B-T>=1;
        if (!Good) { L=T=R=B=0; }
        Out[0]={0,0,W,T};
        Out[1]={0,B,W,H-B};
        Out[2]={0,T,L,B-T};
        Out[3]={R,T,W-R,B-T};
        return Good;
    }
}
