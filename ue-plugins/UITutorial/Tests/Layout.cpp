#include "../Source/UITutorial/Private/GuideLayout.h"
#include <cassert>
#include <cmath>

int main()
{
    GuideLayout::Rect masks[4];
    for (int w : {100, 1280, 1920, 3440})
    for (int h : {100, 720, 1080})
    for (int l : {0, 13, w-40})
    for (int t : {0, 15, h-30})
    {
        assert(GuideLayout::Split(w,h,l,t,l+40,t+30,masks));
        int area=0;
        for (auto m : masks)
        {
            assert(m.W>=0 && m.H>=0);
            assert(m.X+m.W<=l || m.Y+m.H<=t || m.X>=l+40 || m.Y>=t+30);
            area+=int(m.W*m.H);
        }
        assert(area==w*h-1200);
    }
    assert(!GuideLayout::Split(100,100,-1,0,30,30,masks));
    assert(masks[1].W*masks[1].H==10000);
    assert(!GuideLayout::Split(100,100,0,0,0,0,masks));
    assert(!GuideLayout::Split(100,100,0,0,101,10,masks));
    assert(GuideLayout::Split(100,100,0.5f,1.25f,98.75f,99.5f,masks));
}
