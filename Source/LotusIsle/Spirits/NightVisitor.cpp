#include "Spirits/NightVisitor.h"
#include "Garden.h"

namespace Isles {
FVector FNightVisitor::Foot(int n){
    using namespace Garden;
    static const V route[]={{-.3,-4.3,0},{-4.6,-4.1,0},{-7.29,-4.69,0},{-9.96,-5.18,0},{-10,-10.44,0},{-10,-15.12,0},{-10,-19.18,0}};
    int i=FMath::Clamp(n/6,0,5);
    V p=FMath::Lerp(route[i],route[i+1],(n-i*6)/6.);
    p+=R(atan2(route[i+1].Y-route[i].Y,route[i+1].X-route[i].X)+PI*.5,(n%2?.134:-.134));
    return n<26?floorAt(p)+Z(.145):p+Z(.142);
}

bool FNightVisitor::Update(double dt,bool clearNight,bool atHome,bool aboard,FVector p,bool walking,bool freeze){
    using namespace Garden;
    if(!atHome||!clearNight){*this={};return false;}
    if(freeze)return false;
    Time+=dt;
    if(Phase==EPhase::Absent){
        if(!aboard&&gap(p,V(-.53,-4.61,0))<4.2){
            Quiet=walking?0.:Quiet+dt;
            if(Quiet>=1.03){Phase=EPhase::Watching;Quiet=Time=0.;}
        }else Quiet=0.;
    }else if(Phase==EPhase::Watching){
        if(Time>=1.55){Phase=EPhase::Prints;Time=0.;}
    }else if(Phase==EPhase::Prints){
        if(gap(p,Pier)<4.38||aboard){Phase=EPhase::Reflection;Time=0.;}
    }else if(Phase==EPhase::Reflection){
        Quiet=aboard&&!walking&&gap(p,Lantern())<5.66?Quiet+dt:0.;
        if(Quiet>=2.5){Phase=EPhase::Remembered;return true;}
    }
    return false;
}
}
