#include "../Source/ScreenTargetIndicator/Private/MarkerPlacement.h"
#include <cassert>
#include <iostream>
#include <random>
using ScreenTargetMath::Place;
int main()
{
    auto test=[](double x,double y,double w){return Place(x,y,w,w<=0,960,540,60,60);};
    auto a=test(.5,.5,1);
    assert(!a.Edge && a.X==480 && a.Y==-270);
    assert(test(2,0,1).X==900 && test(-2,0,1).X==-900);
    assert(test(0,2,1).Y==-480 && test(0,-2,1).Y==480);
    assert(test(0,0,-1).Y==480 && test(0,0,0).Edge);
    assert(test(1,0,-1).X==900 && test(-1,0,0).X==-900);
    assert(!test(900./960,0,1).Edge && test(901./960,0,1).Edge);
    std::mt19937 rng(31);
    std::uniform_real_distribution<double> rand(-4,4);
    for(double ratio:{16./9.,21./9.,4./3.,9./16.,1.})
    for(int i=0;i<20000;i++)
    {
        double h=540,w=h*ratio,x=rand(rng),y=rand(rng),z=rand(rng);
        auto r=Place(x,y,z,z<=0,w,h,60,50);
        assert(std::abs(r.X)<=w-60+1e-6 && std::abs(r.Y)<=h-50+1e-6);
        if(r.Edge)
        {
            assert(std::abs(std::hypot(r.DX,r.DY)-1)<1e-6);
            assert(std::abs(std::abs(r.X)-w+60)<1e-6 || std::abs(std::abs(r.Y)-h+50)<1e-6);
            assert(r.DX*x>=0 && r.DY*y<=0);
        }
        else assert(z>0 && std::abs(r.X-x*w/z)<1e-6 && std::abs(r.Y+y*h/z)<1e-6);
    }
    std::cout<<"PASS: edge cases and 100000 projections\n";
}
