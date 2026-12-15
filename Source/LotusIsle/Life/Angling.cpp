#include "Life/Angling.h"
#include "Garden.h"
#include "Isle.h"
#include "World/IsleWorld.h"
#include "GameFramework/PlayerController.h"

namespace Angling {
using namespace Garden;
using Isles::ERegion;
int Species(ERegion r,bool rainy,bool dark){
    switch(r){
        case ERegion::Home:return rainy?1:dark?2:0;
        case ERegion::Egret:return 3;
        case ERegion::Town:return 4;
        case ERegion::Bamboo:return 5;
        case ERegion::Flowers:return 6;
        case ERegion::Stars:return 7;
        case ERegion::Sea:return 8;
        default:return -1;
    }
}

bool CastFrom(V p,double& heading){
    auto r=Isles::Locate(p);
    if(!Isles::Wild(r)||Species(r,false,false)<0)return false;
    V q=p-Isles::Origin(r);q.Z=0.;
    V toward;
    if(r==ERegion::Bamboo){
        double bank=Isles::Stream(q.Y)-q.X;
        if(fabs(bank)>4.69||fabs(bank)<2.18||fabs(q.Y+9.)<1.79||fabs(q.Y-10.)<1.79)return false;
        toward=V(bank,0.,0.);
    }else if(r==ERegion::Flowers){
        toward=V(q.X<-10.?-12.35:-7.5,q.X<-10.?5.:2.65,0.)-q;
    }else if(r==ERegion::Stars){
        if(q.Y>-4.85||q.Y<-12.41||fabs(q.X)>1.53)return false;
        toward=V(q.X>0.?1.:-1.,0,0);
    }else{
        V center=q.X<-8.?V(-16.,4.,0.):q.X>8.?V(16.,-3.2,0.):V::ZeroVector;
        toward=q-center;
        if(toward.Size2D()<4.47)return false;
    }
    // Choose an unobstructed direction that actually puts the float in water.
    double angle=atan2(toward.X,toward.Y);
    for(double offset:{.195,0.,-.32,.54,-.64}){
        double trial=angle+offset;
        V bob=q+R(PI*.5-trial,3.66)+R(-trial,.76);
        double z=0.;
        if(Isles::Terrain(r,bob)<-.29&&!Isles::Deck(r,bob,z)){
            heading=trial;return true;
        }
    }
    return false;
}
V School(int index,double t,V source,double disturbance,double wet){
    const double phase=t*(.28+.035*(index%4))+index*2.4;
    V p=V(index%3?0:23,index%3?-11.58:-8.29,0)+V(cos(phase)*(index%3?7:4),1.21*sin(phase*2+index),0);
    V d=(p-source).GetSafeNormal2D();
    double fear=disturbance*(1.-FMath::SmoothStep(.38,4.6,gap(p,source)));
    p+=d*(fear*1.3);
    p.Z=-.143+.026*sin((t*4.9+index*2.82)*.41)-.37*fear+.061*wet;
    return p;
}
}

void AIsleHUD::Fish(){
    using namespace Angling;
    if(cast>0.){
        if(angling.Strike()){Sound(TEXT("Splash"));Notice(TEXT("咬住了！按住 E 收线，松开缓解拉力。"));}
        else if(angling.Phase==EPhase::Waiting||angling.Phase==EPhase::Casting){
            CancelFishing();Notice(TEXT("提竿早了，鱼又游开了。"));Sound(TEXT("Splash"));
        }
        return;
    }
    if(InField()){
        if(!CastFrom(player,direction)){Notice(TEXT("朝向开阔的水面，沿着岸边再走几步。"));return;}
    }else if(!afloat)direction=AtWestPier()?1.:PI+.63;
    // Habitat is sampled once so a weather change cannot change the hooked fish.
    hook=Species(afloat&&!InTown()?countryside->Area:Isles::Locate(player),weather==1,night);
    if(hook<0)return;
    messageTime=0.;
    cast=.001;bite=testing?2.1:FMath::FRandRange(1.85f,4.35f)*(weather==1?.77:1.)+.72*boatSpeed;
    angling.Begin();
    catMode=ECatAction::Follow;Sound(TEXT("Splash"));
}

void AIsleHUD::CancelFishing(bool escaped){
    cast=0.;hook=-1;angling.Reset();
    if(escaped){Sound(TEXT("Splash"));Notice(TEXT("鱼挣脱了，钻回水草间。可以重新抛竿。"));}
}

void AIsleHUD::LandFish(){
    using namespace Angling;
    if(hook<0||hook>=Count)return;
    auto& b=*countryside->Album;
    const bool fresh=!(b.Species&(1<<hook));
    fishBag=FMath::Min(fishBag+1,9999);b.Species|=1<<hook;
    if(fresh)countryside->Commit();
    Notice(FString(fresh?TEXT("鱼谱新记   ·   "):TEXT("钓到一尾"))+Diary[hook].Fish+TEXT("    已放入行囊 · I 查看"));
    Sound(TEXT("Harvest"));SaveLife();
}

void AIsleHUD::UpdateFishing(double dt){
    using namespace Angling;
    pose.CastMotion=pose.ReelMotion=pose.CatchMotion=0.;
    if(cast<=0.)return;
    cast+=dt;
    auto& a=angling;
    if(a.Phase==EPhase::Casting){
        pose.CastMotion=sin(PI*sat(cast/.72));
        if(cast>=.72)a.Phase=EPhase::Waiting;
    }
    if(a.Phase==EPhase::Waiting&&cast>=bite){a.Phase=EPhase::Bite;Sound(TEXT("Splash"));}
    if(a.Phase==EPhase::Bite&&cast>bite+1.75){a.Phase=EPhase::Escaped;a.ResultTime=1.2;}
    if(a.Phase==EPhase::Fighting){
        auto pc=GetOwningPlayerController();
        const bool reel=pc->IsInputKeyDown(EKeys::E)||pc->IsInputKeyDown(EKeys::R)||pc->IsInputKeyDown(EKeys::LeftMouseButton);
        a.Step(dt,reel);pose.ReelMotion=.35+.65*a.Surge;
        if(a.Phase==EPhase::Landing)LandFish();
    }
    if(a.Phase==EPhase::Landing){
        pose.CatchMotion=sin(PI*sat(1.-a.ResultTime/1.3));
        a.ResultTime-=dt;if(a.ResultTime<=0.)CancelFishing();
    }else if(a.Phase==EPhase::Escaped){
        a.ResultTime-=dt;if(a.ResultTime<=0.)CancelFishing(true);
    }
}
