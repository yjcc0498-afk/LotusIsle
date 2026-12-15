#include "Isle.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"

void UHanfuRig::Dress(const TCHAR* asset){
    bindLocal.Reset();restAxes.Reset();joints.Reset();
    auto sk=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Garden/%s.%s"),asset,asset));
    check(sk);
    SetSkinnedAssetAndUpdate(sk,true);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    EmptyOverrideMaterials();
    for(int slot=0;slot<sk->GetMaterials().Num();++slot)SetMaterial(slot,sk->GetMaterials()[slot].MaterialInterface);
    if(!IsRegistered())RegisterComponent();
    const FReferenceSkeleton& bones=sk->GetRefSkeleton();
    bindLocal=bones.GetRefBonePose();
    for(int i=0;i<bindLocal.Num();++i){
        int parent=bones.GetParentIndex(i);
        FQuat basis=bindLocal[i].GetRotation();
        restAxes.Add(parent<0?basis:restAxes[parent]*basis);
        joints.Add(bones.GetBoneName(i),i);
    }
    UE_LOG(LogTemp,Display,TEXT("Dressed %s bones=%d"),asset,JointCount());
}

// Work in reference component axes, then convert deltas into each bone's bind basis.
// Parent-relative translations and the FBX skin weights stay intact.
void UHanfuRig::Pose(double t,double phase,double speed,double bow,bool rod,double paddle,double gesture,bool seated,bool liftHat,const FTravelPose* gait){
    if(bindLocal.Num()!=BoneSpaceTransforms.Num())return;
    BoneSpaceTransforms=bindLocal;
    auto spin=[this](FName n,double bend,double side=0,double turn=0){
        const int* idx=joints.Find(n);if(!idx)return;
        const int i=*idx;
        FQuat q=FQuat(FVector::UpVector,turn)*FQuat(FVector::RightVector,side)*FQuat(FVector::ForwardVector,bend);
        FQuat local=restAxes[i].Inverse()*q*restAxes[i];
        BoneSpaceTransforms[i].SetRotation((bindLocal[i].GetRotation()*local).GetNormalized());
    };
    double dt=FMath::Clamp(t-lastTime,0.,.05);lastTime=t;
    double target=-.48*speed+.086*sin(t*3.8)+.11*speed*sin(phase*2.);
    velocity+=((target-flutter)*103-velocity*13)*dt;
    flutter+=velocity*dt;
    const double run=gait?gait->Run:0.,hold=gait?gait->Holding:0.;
    const double turn=gait?gait->Turn:0.,gazeAngle=gait?gait->Gaze:0.;
    const double casting=gait?FMath::Clamp(gait->CastMotion,0.,1.):0.;
    const double reeling=gait?FMath::Clamp(gait->ReelMotion,0.,1.):0.;
    const double landed=gait?FMath::Clamp(gait->CatchMotion,0.,1.):0.;
    const double pull=reeling*(.68+.32*sin(t*8.4));
    double swing=sin(phase)*speed;
    double effort=speed*(1.-hold*.7);
    spin("pelvis",0,.039*swing,.101*swing+.054*turn);
    spin("spine",-.058*effort-.107*run-.83*bow+.017*sin(2.7*t)-.11*fabs(paddle)-.08*gesture+.043*hold+.105*casting+.13*pull+.045*landed,
        .02*sin(t*1.53)-turn*effort*.11,-.17*swing+.22*paddle+.11*turn-.075*casting+.035*pull);
    spin("neck",-.018+.036*cos(t*1.9)+.21*bow-.10*gesture*sin(t*4)-gazeAngle+.055*run-.055*casting-.08*pull-.04*landed,.016*sin(2.1*t),.073*sin(t*1.4)+.22*turn+.12*hold);
    spin("hem",seated?1.18:flutter*.29,.07*swing,.06*sin(t*2.8));
    const double blink=FMath::Max(0.,(cos(1.6*t+.35*sin(.62*t))-.988)/.012);
    if(const int* gaze=joints.Find("gaze"))BoneSpaceTransforms[*gaze].SetScale3D(FVector(1.,1.,1.-.92*blink));
    for(int j:{-1,1}){
        double lift=speed*FMath::Max(0.,cos(phase)*j);
        double knee=-(.73+.49*run)*lift-.73*bow;
        double hip=(.425+.16*run)*swing*j+(.37+.21*run)*lift+.45*bow;
        if(gait&&gait->bGrounded&&speed>.01){
            const double rise=(j<0?gait->LeftFloor:gait->RightFloor)-gait->Pelvis;
            const double extra=FMath::Clamp(rise,.0,.225)*speed;
            // Equal-length approximation for the two shins. Open the hip in
            // tandem with the knee so the planted foot moves almost vertically.
            const double bend=2.*acos(FMath::Clamp(1.-extra/.696,.6,1.));
            const double adjust=FMath::Min(1.31,sqrt(knee*knee+bend*bend))+knee;
            hip+=adjust*.47;
            knee-=adjust;
        }
        spin(j<0?"hipL":"hipR",seated?1.48:hip);
        spin(j<0?"kneeL":"kneeR",seated?-1.48:knee);
        spin(j<0?"ankleL":"ankleR",seated?0.:-.8*(hip+knee)-.13*lift);
        double hat=liftHat&&j==1?speed*(.8+.18*sin(t*2)):0.;
        double reach=-(.39+.21*run)*swing*j*(1.-hat)+.042*cos(t*2)+1.33*bow+(rod?.86:0)+paddle*j*.37+.58*gesture+hat*1.59;
        // The cast starts with a bent-elbow backswing and settles into the
        // existing waiting pose. Pulls and the landed-fish lift add no motion
        // when the corresponding gameplay phase is inactive.
        reach+=-.94*casting+.21*pull+.44*landed;
        // Cradle the kitten between its legs. Counter the torso lean so
        // the upturned palms stay under the belly while walking or running.
        const double cradle=.44+.058*effort+.107*run-.017*sin(2.7*t);
        spin(j<0?"armL":"armR",FMath::Lerp(reach,cradle,hold),
             j*(.34*bow+.23*gesture+.16*hat-.022+.252*hold+.025*pull),.38*j*hold);
        spin(j<0?"elbowL":"elbowR",FMath::Lerp(.13+.22*speed+.42*run+.18*bow+(rod?.26:0)+.82*gesture+hat*1.14+.69*casting+.34*pull+.15*landed,.56,hold));
        spin(j<0?"handL":"handR",FMath::Lerp(bow*.24*sin(t*11)+.07*pull+.10*landed,.54,hold));
        spin(j<0?"silkL":"silkR",flutter+.085*sin(t*5+j),-.14*j+.1*sin(t*3));
        spin(j<0?"tailL":"tailR",flutter*.42-.038*velocity+.16*sin(t*5+j),.15*sin(t*4+j));
    }
    MarkRefreshTransformDirty();
}
