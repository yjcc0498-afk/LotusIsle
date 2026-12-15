#include "Isle.h"
#include "Garden.h"
#include "Life/Angling.h"
#include "World/IsleWorld.h"
#include "Misc/FileHelper.h"

void AIsleHUD::ShoreTest(){
    using namespace Garden;
    using Isles::ERegion;
    using Phase=Isles::FNightVisitor::EPhase;
    auto& w=*countryside;
    auto& b=*w.Album;
    static double photoQuiet=0.;
    static bool fishing=false,reelHeld=false,controlledLine=false;
    static int fishingFrames=0;
    if(!fishing)++frame;
    if(fishing){
        ++fishingFrames;
        const auto phase=angling.Phase;
        bool nextHeld=reelHeld;
        if(phase==Angling::EPhase::Bite)nextHeld=true;
        else if(phase==Angling::EPhase::Fighting){
            if(angling.Tension<.48)nextHeld=true;
            if(angling.Tension>.68)nextHeld=false;
            if(angling.Time>=4.&&cast>bite+4.&&angling.Progress>0.&&angling.Risk<.2)controlledLine=true;
        }else nextHeld=false;
        if(nextHeld!=reelHeld){InjectKey(EKeys::E,nextHeld);reelHeld=nextHeld;}
        // Freeze the scripted route while the real input-driven fight and
        // landing run. A separate physical-frame limit prevents a stuck suite.
        if(cast<=0.||fishingFrames>1200){
            if(reelHeld){InjectKey(EKeys::E,false);reelHeld=false;}
            fishing=false;
        }
        return;
    }
    auto tap=[&](int f,FKey key){
        if(frame==f||frame==f+1)InjectKey(key,frame==f);
    };
    auto stepTo=[&](V p){
        player=floorAt(p);pet=floorAt(p+V(.55,.48,0));angle=0;zoom=18;direction=PI;
        trail.Reset();trail.Add(player);focus=player+Z(1.12);hint=messageTime=0;
        Expect(TEXT("shore on land"),valid(player)&&!afloat);
    };
    auto fishAt=[&](int f,int i){
        tap(f,EKeys::R);
        if(frame==f+12)Expect(FString::Printf(TEXT("habitat %d"),i),cast>0&&hook==i&&cast<bite);
        if(frame==f+71){
            Expect(FString::Printf(TEXT("biting %d"),i),cast>=bite&&cast>0&&angling.Phase==Angling::EPhase::Bite);
            fishing=true;fishingFrames=0;
            InjectKey(EKeys::E,true);reelHeld=true;
        }
        int catchAt=i?f+76:f+235;
        if(i==0&&frame==catchAt-5)Expect(TEXT("controlled line after four seconds"),controlledLine);
        if(frame==catchAt+4)Expect(FString::Printf(TEXT("catch %d"),i),b.Species==((1<<(i+1))-1)&&cast<=0&&fishBag==i+2);
    };
    if(frame==8){
        Expect(TEXT("first visit"),!b.bPavilion&&!b.Species&&w.Visitor.Phase==Phase::Absent);
        V shoal=Angling::School(1,2.,player,0.,0.);
        Expect(TEXT("fish dive"),Angling::School(1,2.,shoal+V(0,1,0),1.,0.).Z<shoal.Z-.21);
        Expect(TEXT("rain surface"),Angling::School(1,2.,player,0.,1.).Z>shoal.Z);
        stepTo(Pier);
    }
    tap(13,EKeys::R);tap(19,EKeys::Escape);
    if(frame==23)Expect(TEXT("can put rod away"),!cast&&!menu&&!b.Species&&fishBag==1);
    fishAt(33,0);
    tap(280,EKeys::T);fishAt(286,1);
    tap(375,EKeys::Y);tap(381,EKeys::Y);
    if(frame==385)Expect(TEXT("manual home night"),night&&weather==0);
    fishAt(391,2);
    if(frame==478){ArriveAt(ERegion::Egret,true);stepTo(WestPier);}
    fishAt(485,3);
    if(frame==573)ArriveAt(ERegion::Town,true);
    tap(578,EKeys::B);fishAt(586,4);tap(670,EKeys::B);
    if(frame==680){ArriveAt(ERegion::Bamboo,true);stepTo(Isles::At(w.Area,Isles::Stream(-11.8)+3.64,-11.8));}
    fishAt(685,5);
    if(frame==743)TestShot(TEXT("StreamFishing"));
    if(frame==775){ArriveAt(ERegion::Flowers,true);stepTo(Isles::At(w.Area,-1.18,2.65));}
    fishAt(780,6);
    if(frame==868){ArriveAt(ERegion::Stars,true);stepTo(Isles::At(w.Area,0,-8.5));}
    fishAt(873,7);
    if(frame==935)TestShot(TEXT("StarFishing"));
    if(frame==956){ArriveAt(ERegion::Sea,true);stepTo(Isles::At(w.Area,16,-8.89));}
    fishAt(961,8);
    if(frame==1028)TestShot(TEXT("TideFishing"));
    if(frame==1049){
        Expect(TEXT("fish album"),b.Species==Angling::AllFish&&b.Valid());
        ArriveAt(ERegion::Home,true);
        stepTo(V(0,-5.66,0));
    }
    if(frame==1091){
        Expect(TEXT("no footprints yet"),night&&w.Visitor.Phase==Phase::Absent);
        b.Keepsakes=b.Encounters=Isles::Bit(ERegion::Bamboo);b.Display=2;
        RefreshSouvenir();w.Commit();
    }
    if(frame==1130)Expect(TEXT("cat sees something"),w.Visitor.Phase==Phase::Watching&&!b.bPavilion);
    if(frame==1170){zoom=11.72;angle=-21.;}
    if(frame==1220){Expect(TEXT("trail to shore"),w.Visitor.Phase==Phase::Prints&&silverSteps->IsVisible());TestShot(TEXT("CatTracks"));}
    tap(1226,EKeys::Y);
    if(frame==1232)Expect(TEXT("tracks disappear"),!night&&!silverSteps->IsVisible()&&!b.bPavilion);
    tap(1236,EKeys::Y);tap(1242,EKeys::Y);tap(1249,EKeys::Y);
    if(frame==1370){
        Expect(TEXT("second chance"),night&&w.Visitor.Phase==Phase::Prints);
        stepTo(Pier);
    }
    if(frame==1394)Expect(TEXT("reflected pavilion"),moonRoof->IsVisible()&&moonTimber->IsVisible()&&!b.bPavilion);
    tap(1398,EKeys::B);
    if(frame==1404)InjectKey(EKeys::S,true);
    if(frame==1430)InjectKey(EKeys::S,false);
    if(frame==1463)Expect(TEXT("waiting on boat"),afloat&&gap(player,Isles::FNightVisitor::Lantern())<5.66&&!b.bPavilion);
    tap(1464,EKeys::P);
    if(frame==1470){
        photoQuiet=w.Visitor.Quiet;
        Expect(TEXT("photography before arrival"),photo&&view&&w.Visitor.Phase==Phase::Reflection&&!b.bPavilion);
    }
    if(frame==1515)Expect(TEXT("photography pauses waiting"),photo&&!b.bPavilion&&FMath::IsNearlyEqual(w.Visitor.Quiet,photoQuiet,1.e-9));
    tap(1521,EKeys::P);
    if(frame==1548)Expect(TEXT("waiting resumes"),!photo&&w.Visitor.Quiet>photoQuiet+.6);
    if(frame==1608)Expect(TEXT("quiet arrival"),afloat&&b.bPavilion&&w.Visitor.Phase==Phase::Remembered);
    tap(1614,EKeys::P);
    if(frame==1655){cameraHelp=0;TestShot(TEXT("MoonPavilion"));}
    tap(1661,EKeys::P);tap(1667,EKeys::B);
    tap(1676,EKeys::I);tap(1680,EKeys::Left);
    if(frame==1691){Expect(TEXT("diary"),journal&&bookPage==3);TestShot(TEXT("FishBook"));}
    tap(1699,EKeys::I);
    if(frame==1705){
        b.bClock=true;
        w.ClockTime=179.999;
    }
    if(frame==1712){
        Expect(TEXT("automatic dawn"),!night&&town.memory.hour==River::EHour::Morning&&!moonRoof->IsVisible());
        bool restored=false,newer=false;
        auto read=UTrailAlbum::Open(true,restored,newer);
        Expect(TEXT("field notes reload"),read&&read->bPavilion&&read->Species==Angling::AllFish&&!restored&&!newer);
        auto& q=journeyQA;
        FString result=FString::Printf(TEXT("shore_checks=%d/%d species=%x pavilion=%d failures=%s"),q.passed,q.checks,b.Species,b.bPavilion,*q.failures);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("ShoreResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("SHORE %s"),*result);FPlatformMisc::RequestExit(false);
    }
}
