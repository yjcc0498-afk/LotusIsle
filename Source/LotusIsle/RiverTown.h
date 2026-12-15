#pragma once
#include "CoreMinimal.h"

// River coordinates (u,y) measure horizontal distance from the channel's centreline
// and distance upstream. Both crossings, routes, fishing and scenery use this chart.
#include "World/ShopFloor.h"
namespace River {
inline bool Inside(V p){return p.X>64.&&p.Y<80.;}
inline const V Dock=At(6.2,-16.), Launch=At(2.78,-16.), Well=At(-10.,9.);
inline const V Tea=At(10.,-6.), Dye=At(-10.,-6.), Stall=At(10.,5.), Boatman=At(7.65,-16.);
inline const V Seats[]={At(6.96,-7.8),At(11.35,-7.8)};
inline const V Table[]={Seats[0]+V(.11,-.95,0),Seats[1]+V(.54,-.79,0)};
inline const V TeaStove=At(12.34,-9.46,Quay);
// The stalls are straight along their storefronts, not bent with the channel.
inline const V ParasolBench=At(13.02,5.2,Quay), FruitStand=At(12.12,11.84,Quay);
inline const V WestBaskets=At(-12.1,2.84,Quay);
inline const V Willows[]={At(-5.72,5.25,Quay),At(5.69,12.3,Quay),At(-5.71,-15.1,Quay),At(5.77,-27.,Quay)};
inline const V DyeVats[]={At(-11.75,-7.82,Quay),At(-11.75,-4.92,Quay)};
inline const V Glimmer=At(-.7,19.45,.22);
inline V Guardian(double time){
    const double t=time*.62;
    return Glimmer+V(1.47*sin(t),.56*sin(2*t),.14+.19*sin(2.*t));
}
inline const V Tree=At(12.,22.), Grove=At(18.7,25.);
inline double Deck(double u,bool arch){
    double s=FMath::Clamp(u/(arch?7.75:5.9),-1.,1.);
    return Quay+(arch?3.05:.36)*(1.-s*s);
}
inline double Height(V p){
    if(p.Y>-9.35&&p.Y<-1.13){
        const V q=Rooms::Local(p,Rooms::Side(p));
        if(Rooms::InsideFloor(q))return Quay+Rooms::PlankHeight;
        if(Rooms::Doorway(q)&&q.X<-.34&&q.X>-1.37)return Quay+Rooms::PlankHeight*.5;
    }
    double u=Bank(p);
    if(fabs(p.Y-Arch)<1.78&&fabs(u)<7.75)return Deck(u,true);
    if(fabs(p.Y-Timber)<1.55&&fabs(u)<5.9)return Deck(u,false);
    if(p.Y>17.&&u>13.)return Quay+FMath::SmoothStep(13.,20.,u)*1.35*FMath::SmoothStep(17.,24.,p.Y);
    return Quay;
}
inline bool Walkable(V p){
    const double u=Bank(p),x=fabs(u),y=p.Y;
    if(fabs(y-Arch)<1.42&&x<7.75)return true;
    if(fabs(y-Timber)<1.21&&x<5.92)return true;
    if(x<5.59||fabs(y)>27.8)return false;
    if(fabs(y-Arch)<1.97&&x<7.32)return false;
    if(x>12.37&&!(u>0&&u<=21.4&&y>19.4))return y>-9.35&&y<-1.13&&Rooms::Walk(p);
    if(fabs(p.X-ParasolBench.X)<1.77&&fabs(y-ParasolBench.Y)<3.77)return false;
    if(fabs(p.X-FruitStand.X)<.76&&fabs(y-FruitStand.Y)<1.74)return false;
    if(fabs(p.X-WestBaskets.X)<.76&&fabs(y-WestBaskets.Y)<1.24)return false;
    if(V::DistSquared2D(p,TeaStove)<.71*.71)return false;
    for(V q:Willows)if(V::DistSquared2D(p,q)<.72*.72)return false;
    for(V q:{Well,Tree,Grove,Table[0],Table[1],DyeVats[0],DyeVats[1]})
        if(V::DistSquared2D(p,q)<.85*.85)return false;
    return true;
}
inline bool Waterway(V p){
    double u=fabs(Bank(p));
    return p.Y>Timber+2.4&&p.Y<31.5&&u<3.21&&(fabs(p.Y-Arch)>3.35||u<1.62);
}
inline bool StillPool(V p){return p.Y>=11.&&p.Y<=20.55&&fabs(Bank(p))<2.95;}
enum class EHour : uint8 { Morning, Noon, Sunset, Night };
enum class ECloth : uint8 { Hanging, InRain, Helped, Stored, Delivered, GiftReady, Knot };
enum class ELight : uint8 { Unknown, Seen, Photo, Told };
struct FRiverMemory {
    EHour hour=EHour::Noon;
    ECloth cloth=ECloth::Hanging;
    ELight light=ELight::Unknown;
    int seat=0, umbrella=0, journal=0, day=1, photoDay=0;
    bool wet=false;
    void Rain(bool raining,bool closed=false);
    void Advance(bool raining,bool closed=false);
    FString Encode() const;
    bool Decode(const FString& text);
    bool Curtain() const {return cloth>=ECloth::Delivered;}
    bool CanShow() const {return light==ELight::Photo&&day>photoDay;}
    bool Dark() const {return hour==EHour::Night;}
};
struct FWalker {
    V pos=V::ZeroVector;
    double gait=0,speed=0,yaw=0;
    int bank=1;
    bool crossing=false;
};
struct FVisit {
    FRiverMemory memory;
    FWalker people[4];
    bool arriving=false,choosing=false,seated=false,spirit=false,coasting=false;
    bool homeNight=false;
    int homeWeather=0,talking=-1;
    double crossing=0.,stillness=0.,localTime=0.,frameTime=0.,restOars=0.;
    FString pendingPhoto;
};
}
