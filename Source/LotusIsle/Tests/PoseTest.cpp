#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "Misc/FileHelper.h"

void AIsleHUD::PoseTest(){
    using namespace Garden;
    using Phase=Isles::FNightVisitor::EPhase;
    auto& w=*countryside;
    auto& b=*w.Album;
    ++frame;
    struct FSamples {
        FTravelPose previous;
        V start=V::ZeroVector,followFrom=V::ZeroVector;
        double heading=0.,pauseTime=0.,pauseQuiet=0.;
        double holdingDelta=0.,runDelta=0.,turnDelta=0.,floorDelta=0.,pelvisDelta=0.,headingDelta=0.;
        bool finite=true,bounded=true,heldMotion=true;
        int movingFrames=0;
    };
    static FSamples samples;
    auto tap=[&](int f,FKey key){
        if(frame==f||frame==f+1)InjectKey(key,frame==f);
    };
    // Teleport only between fixtures. Pickup, movement, release and boarding
    // all use the same key events as play.
    auto place=[&](V p){
        player=floorAt(p);pet=floorAt(player+V(-.55,.2,0));
        catMode=ECatAction::Follow;catTime=sleepClock=0.;
        direction=heroHeading=PI;angle=0.;zoom=12.;
        focus=player+Z(1.12);trail.Reset();trail.Add(player);
        speech.Empty();hint=messageTime=0.;photo=view=false;
    };
    auto inRange=[](double value,double low,double high){
        return value>=low-.00001&&value<=high+.00001;
    };
    if(frame==1){
        samples={};pose={};night=false;weather=0;
        place(V(3.6,-4.2,0));samples.start=player;
        Expect(TEXT("pose fixture"),w.Area==Isles::ERegion::Home&&valid(player)&&valid(pet)&&!afloat);
    }
    if(frame>1){
        const double values[]={pose.Run,pose.Holding,pose.Gaze,pose.Turn,pose.Reach,
            pose.LeftFloor,pose.RightFloor,pose.Pelvis,heroHeading,pet.X,pet.Y,pet.Z};
        for(double value:values)samples.finite&=FMath::IsFinite(value);
        samples.bounded&=inRange(pose.Run,0.,1.)&&inRange(pose.Holding,0.,1.)&&
            inRange(pose.Gaze,0.,.28)&&inRange(pose.Turn,-.72,.72)&&inRange(pose.Reach,-1.,1.)&&
            inRange(pose.LeftFloor,-.213,.233)&&inRange(pose.RightFloor,-.213,.233)&&
            inRange(pose.Pelvis,-.114,.12);
        auto delta=[](double a,double c){return FMath::Abs(a-c);};
        samples.holdingDelta=FMath::Max(samples.holdingDelta,delta(pose.Holding,samples.previous.Holding));
        samples.runDelta=FMath::Max(samples.runDelta,delta(pose.Run,samples.previous.Run));
        samples.turnDelta=FMath::Max(samples.turnDelta,delta(pose.Turn,samples.previous.Turn));
        samples.floorDelta=FMath::Max(samples.floorDelta,FMath::Max(
            delta(pose.LeftFloor,samples.previous.LeftFloor),delta(pose.RightFloor,samples.previous.RightFloor)));
        samples.pelvisDelta=FMath::Max(samples.pelvisDelta,delta(pose.Pelvis,samples.previous.Pelvis));
    }
    if(frame>=67&&frame<=102){
        ++samples.movingFrames;
        samples.heldMotion&=Carrying()&&gap(pet,player)>.35&&gap(pet,player)<.43&&
            pet.Z-player.Z>.5&&pet.Z-player.Z<.95;
        samples.headingDelta=FMath::Max(samples.headingDelta,
            FMath::Abs(FMath::FindDeltaAngleRadians(samples.heading,heroHeading)));
    }
    samples.previous=pose;samples.heading=heroHeading;

    tap(8,EKeys::O);
    if(frame==12)Expect(TEXT("pickup blends in"),Carrying()&&pose.Holding>.1&&pose.Holding<.9);
    if(frame==30){
        Expect(TEXT("cat in arms"),Carrying()&&pose.Holding>.98&&pose.bGrounded&&
            gap(pet,player)<.43&&pet.Z-player.Z>.5);
        Expect(TEXT("held route stays empty"),trail.IsEmpty());
    }
    if(frame==34){
        Preset(4);lensWidth=4.6;tilt=14.;angle=-18.;
        subject=player+Z(1.);focus=subject;cameraHelp=0.;
    }
    if(frame==55){
        Expect(TEXT("carry portrait settled"),Carrying()&&pose.Holding>.999&&photo&&view);
        TestShot(TEXT("CarryCat"));
    }
    tap(60,EKeys::P);
    if(frame==66){InjectKey(EKeys::LeftShift,true);InjectKey(EKeys::W,true);}
    if(frame==84)Expect(TEXT("running with cat"),Carrying()&&pose.Run>.9&&
        pose.Holding>.999&&gap(player,samples.start)>2.&&valid(player));
    if(frame==86){InjectKey(EKeys::W,false);InjectKey(EKeys::D,true);}
    if(frame==89)Expect(TEXT("turning with cat"),Carrying()&&pose.Turn>.08);
    if(frame==101)Expect(TEXT("run survives turn"),Carrying()&&pose.Run>.95&&
        FMath::Abs(FMath::FindDeltaAngleRadians(heroHeading,PI*.5))<.15);
    if(frame==102){InjectKey(EKeys::D,false);InjectKey(EKeys::LeftShift,false);}
    if(frame==120){
        Expect(TEXT("running blends out"),Carrying()&&pose.Run<.01&&walkWeight<.01);
        Expect(TEXT("cat follows arms while moving"),samples.movingFrames==36&&samples.heldMotion);
        Expect(TEXT("heading turns smoothly"),samples.headingDelta<=11./30.+.002);
    }
    tap(124,EKeys::O);
    if(frame==129){
        Expect(TEXT("manual release"),!Carrying()&&catMode==ECatAction::Follow);
        Expect(TEXT("release on terrain"),valid(pet)&&FMath::Abs(pet.Z-height(pet))<.01&&
            gap(pet,player)>.2&&gap(pet,player)<1.2&&FMath::Abs(pet.Z-player.Z)<.32);
        samples.followFrom=pet;
    }
    if(frame==142)Expect(TEXT("holding blends out"),!Carrying()&&pose.Holding<.001);
    if(frame==146)InjectKey(EKeys::W,true);
    if(frame==167)InjectKey(EKeys::W,false);
    if(frame==180)Expect(TEXT("following restored"),!Carrying()&&catMode==ECatAction::Follow&&
        valid(pet)&&gap(pet,player)<1.3&&gap(pet,samples.followFrom)>.5);

    if(frame==184)place(Pier);
    tap(190,EKeys::O);
    if(frame==210)Expect(TEXT("pickup at pier"),Carrying()&&pose.Holding>.97&&onPier);
    tap(212,EKeys::R);
    if(frame==218){
        Expect(TEXT("rod releases cat"),!Carrying()&&cast>0&&catMode==ECatAction::Follow&&pose.Holding<.2);
        Expect(TEXT("rod release on terrain"),valid(pet)&&FMath::Abs(pet.Z-height(pet))<.01);
    }
    tap(222,EKeys::O);
    if(frame==226)Expect(TEXT("pickup blocked while fishing"),!Carrying()&&cast>0);
    tap(228,EKeys::Escape);
    if(frame==234)Expect(TEXT("rod put away"),cast<=0&&!menu);
    tap(238,EKeys::O);
    if(frame==258)Expect(TEXT("pickup before boarding"),Carrying()&&pose.Holding>.97);
    tap(260,EKeys::B);
    if(frame==266)Expect(TEXT("boarding releases cat"),afloat&&!Carrying()&&
        catMode==ECatAction::Follow&&!pose.bGrounded&&gap(pet,player)<1.05&&pose.Holding<.2);
    tap(268,EKeys::O);
    if(frame==274)Expect(TEXT("pickup blocked aboard"),afloat&&!Carrying());
    tap(276,EKeys::B);
    if(frame==283)Expect(TEXT("return with cat"),!afloat&&!Carrying()&&valid(player)&&valid(pet));

    if(frame==290){
        place(V(0,-5.66,0));night=true;weather=0;town.memory.hour=River::EHour::Night;
        b.Visits|=Isles::Bit(Isles::ERegion::Bamboo);
        b.Keepsakes=b.Encounters=Isles::Bit(Isles::ERegion::Bamboo);
        b.bClock=false;b.bPavilion=false;w.Visitor={};RefreshSouvenir();
    }
    tap(294,EKeys::O);
    if(frame==300){
        Expect(TEXT("pavilion pause fixture"),Carrying()&&night&&weather==0&&
            w.Visitor.Phase==Phase::Absent&&w.Visitor.Quiet>0.&&w.Visitor.Quiet<1.03);
        samples.pauseTime=w.Visitor.Time;samples.pauseQuiet=w.Visitor.Quiet;
    }
    if(frame==340)Expect(TEXT("holding pauses pavilion"),Carrying()&&!b.bPavilion&&
        w.Visitor.Phase==Phase::Absent&&FMath::Abs(w.Visitor.Time-samples.pauseTime)<.00001&&
        FMath::Abs(w.Visitor.Quiet-samples.pauseQuiet)<.00001);
    tap(344,EKeys::O);
    if(frame==380)Expect(TEXT("pavilion resumes after release"),!Carrying()&&
        w.Visitor.Phase==Phase::Watching&&!b.bPavilion);
    if(frame==435)Expect(TEXT("pavilion trail returns"),w.Visitor.Phase==Phase::Prints&&silverSteps->IsVisible());
    if(frame==440){
        Expect(TEXT("pose values finite"),samples.finite);
        Expect(TEXT("pose values bounded"),samples.bounded);
        // At the fixed 30 Hz test step these limits exceed the largest
        // exponential blend step for the full allowed range of each channel.
        Expect(TEXT("pose blends smoothly"),samples.holdingDelta<.38&&samples.runDelta<.27&&
            samples.turnDelta<.42&&samples.floorDelta<.23&&samples.pelvisDelta<.1);
        auto& qa=journeyQA;
        FString result=FString::Printf(TEXT("pose_checks=%d/%d moving=%d holding_step=%.4f run_step=%.4f turn_step=%.4f heading_step=%.4f failures=%s"),
            qa.passed,qa.checks,samples.movingFrames,samples.holdingDelta,samples.runDelta,
            samples.turnDelta,samples.headingDelta,*qa.failures);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("PoseResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("POSE %s"),*result);
        FPlatformMisc::RequestExit(false);
    }
}
