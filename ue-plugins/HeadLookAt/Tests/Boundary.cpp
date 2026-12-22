#include "../Source/HeadLookAt/Private/GazeLimits.h"
#include <cassert>
int main()
{
    bool Outside = false;
    auto See = [&](double Y, double P) { return HeadGaze::Accept(Y,P,70,35,25,5,Outside); };
    assert(See(0,0));
    assert(See(70,35));
    assert(!See(70.01,0));
    assert(!See(66,0));
    assert(See(65,0));
    assert(!See(-71,0));
    assert(See(-65,0));
    assert(!See(0,36));
    assert(!See(0,31));
    assert(See(0,30));
    assert(See(0,-25));
    assert(!See(0,-26));
    assert(!See(0,-21));
    assert(See(0,-20));
    assert(!See(180,0));
    assert(!See(-179,0));
    assert(See(0,0));
}
