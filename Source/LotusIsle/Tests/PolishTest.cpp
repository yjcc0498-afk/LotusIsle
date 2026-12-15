#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "Ecology/LakeFish.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"

void AIsleHUD::PolishTest(){
    using namespace Garden;
    using namespace Isles;
    using Angling::EPhase;
    ++frame;
    struct FSamples {
        int stage=0,age=0,bag=0,species=0,strikeAt=0;
        bool reel=false,fightShot=false,landingShot=false;
        V position=V::ZeroVector,camera=V::ZeroVector;
        double time=0.;
    };
    static FSamples s;
    ++s.age;
    auto& w=*countryside;
    auto& b=*w.Album;
    auto tap=[&](int f,FKey key){if(s.age==f||s.age==f+1)InjectKey(key,s.age==f);};
    auto next=[&](){InjectKey(EKeys::E,false);InjectKey(EKeys::R,false);s.reel=false;s.strikeAt=0;s.fightShot=s.landingShot=false;++s.stage;s.age=0;};
    auto place=[&](V p){
        player=floorAt(p);pet=floorAt(p+V(.5,.4,0));focus=player+Z(1.12);
        trail.Reset();trail.Add(player);catMode=ECatAction::Follow;
        menu=helpOpen=actionsOpen=journal=chart=photo=view=false;
        speech.Empty();hint=messageTime=0.;angle=0.;zoom=16.;direction=heroHeading=PI;
    };
    auto routeCheck=[&](FString name){
        guideReplan=0.;UpdateGuide(2.);
        bool safe=!guidePath.IsEmpty();V last=player;
        for(V p:guidePath){
            safe&=valid(p)&&gap(p,last)<.66;
            for(int k=1;k<=5;k++){
                V q=floorAt(FMath::Lerp(last,p,k*.2));
                safe&=valid(q)&&fabs(q.Z-floorAt(FMath::Lerp(last,p,(k-1)*.2)).Z)<.4;
            }
            last=p;
        }
        Expect(name,safe&&gap(last,GuideTo())<1.51);
    };
    if(s.stage==0){
        if(s.age==1){
            bool characterSurfaces=true;
            for(const TCHAR* name:{TEXT("Traveler34"),TEXT("Tang34"),TEXT("Zisu34"),TEXT("Xia34"),TEXT("Yan34"),TEXT("Lu34"),TEXT("Zhou34"),TEXT("Maple34"),TEXT("Moon34")}){
                auto mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Garden/%s.%s"),name,name));
                TSet<FName> materials;
                if(mesh)for(const auto& slot:mesh->GetMaterials())if(slot.MaterialInterface)materials.Add(slot.MaterialInterface->GetFName());
                characterSurfaces&=mesh&&mesh->GetMaterials().Num()==6&&materials.Num()==6;
                for(const TCHAR* surface:{TEXT("Cloth35"),TEXT("Skin35"),TEXT("Hair35"),TEXT("Metal35"),TEXT("Leather35"),TEXT("Eyes35")})characterSurfaces&=materials.Contains(FName(surface));
            }
            Expect(TEXT("all nine characters retain six distinct surfaces"),characterSurfaces);
            double firstTime=0.;
            for(int mode=0;mode<4;mode++){
                Angling::FFight f;f.Begin();Expect(TEXT("strike requires bite"),!f.Strike());
                f.Phase=EPhase::Bite;Expect(TEXT("strike starts struggle"),f.Strike());
                bool reel=true;int steps=0;
                while(f.Phase==EPhase::Fighting&&steps<12000){
                    double dt=mode==0?1./30:mode==1?1./60:mode==2?1./120:(steps%2?1./24:1./120);
                    if(f.Tension>.66)reel=false;else if(f.Tension<.43)reel=true;
                    f.Step(dt,reel);++steps;
                }
                Expect(TEXT("controlled line catches at variable frame rate"),f.Phase==EPhase::Landing&&f.Risk<1.65);
                if(!mode)firstTime=f.Time;
                else Expect(TEXT("struggle timing stable"),fabs(f.Time-firstTime)<.25);
                for(bool held:{false,true}){
                    f.Begin();f.Phase=EPhase::Bite;f.Strike();
                    for(int i=0;i<2400&&f.Phase==EPhase::Fighting;i++)f.Step(1./60,held);
                    Expect(held?TEXT("constant tension loses fish"):TEXT("slack line loses fish"),f.Phase==EPhase::Escaped);
                }
            }
            place(V(0,-5.65,0));s.position=player;
        }
        tap(2,EKeys::F1);
        if(s.age==8){Expect(TEXT("help opens"),helpOpen&&!journal&&!chart);s.time=seconds;TestShot(TEXT("ControlsHelp"));}
        if(s.age==9)InjectKey(EKeys::W,true);
        if(s.age==16)InjectKey(EKeys::W,false);
        if(s.age==18)Expect(TEXT("help pauses simulation and movement"),helpOpen&&gap(player,s.position)<.001&&seconds==s.time);
        tap(19,EKeys::Right);
        if(s.age==23){Expect(TEXT("advanced help page"),helpPage==1);TestShot(TEXT("AdvancedHelp"));}
        tap(26,EKeys::F1);
        if(s.age==30){
            Expect(TEXT("help closes"),!helpOpen&&!menu);
            Expect(TEXT("help key preserves lit rendering"),GetWorld()->GetGameViewport()->ViewModeIndex==VMI_Lit);
            next();
        }
    }else if(s.stage==1){
        tap(2,EKeys::I);
        if(s.age==8){Expect(TEXT("inventory is default page"),journal&&bookPage==4);TestShot(TEXT("Inventory"));}
        tap(11,EKeys::Left);
        if(s.age==16)Expect(TEXT("inventory navigates to fish diary"),journal&&bookPage==3);
        tap(19,EKeys::I);
        if(s.age==24){Expect(TEXT("inventory closes"),!journal);Expect(TEXT("all jade paper textures staged"),jade.Num()==20);}
        tap(26,EKeys::V);tap(29,EKeys::E);
        if(s.age==32)Expect(TEXT("map cycles to fish book"),chart&&bookPage==3);
        tap(34,EKeys::E);tap(37,EKeys::E);tap(40,EKeys::E);tap(43,EKeys::E);
        if(s.age==46){Expect(TEXT("five tabs return to map"),chart&&bookPage==2&&chartAt==0);TestShot(TEXT("AtlasTabs"));}
        tap(49,EKeys::Q);
        if(s.age==52)Expect(TEXT("previous tab wraps to town diary"),chart&&bookPage==1&&riverPage);
        tap(54,EKeys::V);tap(57,EKeys::Escape);
        if(s.age==60)Expect(TEXT("Esc opens rest after map closes"),!chart&&menu);
        tap(62,EKeys::Escape);
        tap(65,EKeys::I);
        if(s.age==69){
            // The book is centred, including when the viewport has extra width or height.
            BookClick(567,120,1920,810);
            Expect(TEXT("ultrawide tab hit"),journal&&bookPage==2);
            BookClick(475,484,1440,1080);
            Expect(TEXT("tall viewport map hit"),chartAt==int(ERegion::Bamboo));
            BookClick(20,20,1440,1080);
            Expect(TEXT("off-page click ignored"),chartAt==int(ERegion::Bamboo)&&bookPage==2);
        }
        tap(71,EKeys::V);
        if(s.age==74)Expect(TEXT("journal map preserves selection"),chart&&!journal&&chartAt==int(ERegion::Bamboo));
        tap(76,EKeys::F);
        if(s.age==79)Expect(TEXT("map guides to selection"),guideActive&&guideRegion==int(ERegion::Bamboo)&&!chart);
        tap(81,EKeys::V);tap(84,EKeys::F);
        if(s.age==88){
            Expect(TEXT("choosing current place clears guide"),!guideActive&&guideRegion<0&&guidePath.IsEmpty()&&!chart);
            place(Pier);found=7;done=invited=true;guideRegion=int(ERegion::Sea);next();
        }
    }else if(s.stage==2){
        tap(2,EKeys::E);
        if(s.age==8){Expect(TEXT("E opens pier actions"),actionsOpen&&actionChoices.Contains(5)&&actionChoices.Contains(4));TestShot(TEXT("ContextActions"));}
        if(s.age==9)Expect(TEXT("prioritize route at shared landing"),actionChoices.Num()>VisibleChoices&&actionChoices[0]==100+int(ERegion::Sea));
        for(int tick:{11,14,17,20,23})tap(tick,EKeys::Down);
        if(s.age==26){Expect(TEXT("selection scrolls below fold"),actionCursor==5&&actionTop==2);TestShot(TEXT("ActionScroll"));}
        tap(28,EKeys::Up);
        if(s.age==31)Expect(TEXT("up moves highlight"),actionCursor==4);
        tap(33,EKeys::Escape);
        if(s.age==36)Expect(TEXT("action cancel stays in play"),!actionsOpen&&!menu);
        tap(38,EKeys::E);tap(41,EKeys::Up);
        if(s.age==43)Expect(TEXT("up wraps to leave"),actionCursor+1==actionChoices.Num());
        tap(45,EKeys::E);
        if(s.age==48)Expect(TEXT("E confirms leave without travel"),!actionsOpen&&!crossingTime);
        tap(50,EKeys::E);tap(53,EKeys::Down);tap(56,EKeys::Enter);
        if(s.age==60){Expect(TEXT("enter chooses fishing"),cast>0&&!actionsOpen);CancelFishing();next();}
    }else if(s.stage==3){
        if(s.age==1){
            place(V(0,-5.65,0));invited=done=false;found=0;guideRegion=int(ERegion::Sea);
        }
        tap(2,EKeys::F);
        if(s.age==8){
            Expect(TEXT("F restores main story"),guideActive&&guideRegion==-1&&MissionRegion()==int(ERegion::Home));
            Expect(TEXT("guide starts with invitation"),gap(MissionTarget(),Garden::Guide)<.01);
            invited=true;found=3;messageTime=0.;
            Expect(TEXT("guide updates next bell"),gap(MissionTarget(),Garden::Tea)<.01);
            routeCheck(TEXT("home guide follows red bridge"));TestShot(TEXT("MainStoryGuide"));
        }
        if(s.age==14){
            done=true;found=7;town.memory={};
            Expect(TEXT("next main chapter is town"),MissionRegion()==int(ERegion::Town));
            ArriveAt(ERegion::Town,true);place(River::Dock);town.memory.seat=1;
            Expect(TEXT("town well text and target agree"),MissionText().Contains(TEXT("井"))&&gap(MissionTarget(),River::Well)<.01);
            routeCheck(TEXT("town guide crosses bridges"));
            town.memory.journal=1;
            Expect(TEXT("town grove text and target agree"),MissionText().Contains(TEXT("石刻"))&&gap(MissionTarget(),River::Grove)<.01);
            place(River::Grove);
            Expect(TEXT("unread carving takes priority over trail"),!ContextAction()&&!actionsOpen);
            town.memory.journal|=2;
            Expect(TEXT("after reading, E also offers the bamboo trail"),ContextAction()&&actionsOpen&&actionChoices.Contains(100+int(ERegion::Bamboo)));
            actionsOpen=false;
            town.memory.light=River::ELight::Told;returned=false;
            Expect(TEXT("guide continues to egret song"),MissionRegion()==int(ERegion::Egret));
            returned=true;b.Keepsakes=0;
            for(ERegion r:{ERegion::Bamboo,ERegion::Flowers,ERegion::Stars,ERegion::Frost,ERegion::Temple,ERegion::Sea}){
                Expect(TEXT("six keepsakes remain in main journey"),MissionRegion()==int(r));b.Keepsakes|=Bit(r);
            }
            Expect(TEXT("guide returns for moon pavilion"),MissionRegion()==int(ERegion::Home));
            const V townPosition=player;
            player=floorAt(V(0,-5.66,0));catMode=ECatAction::Carry;
            Expect(TEXT("pavilion guide asks to put down the cat"),MissionText().Contains(TEXT("放下栗子")));
            catMode=ECatAction::Follow;afloat=true;
            Expect(TEXT("pavilion guide brings early sailors ashore"),MissionText().Contains(TEXT("靠岸返航")));
            afloat=false;player=townPosition;
            // The keepsakes above only exercise route selection. Restore the
            // actual journey before Visit writes its next test save.
            b.Keepsakes=0;
            ArriveAt(ERegion::Flowers,true);place(Landing(ERegion::Flowers));guideRegion=int(ERegion::Flowers);
            Expect(TEXT("test journey can be saved after route selection"),b.Valid()&&!w.bSaveFailed);
            b.Seedlings=1;b.Blooms=0;routeCheck(TEXT("flower guide avoids pools"));
        }
        if(s.age==20){
            ArriveAt(ERegion::Home,true);place(Pier);b.Visits=Bit(ERegion::Home);guideActive=false;guideRegion=-1;
            TravelTo(ERegion::Sea,false);
            Expect(TEXT("first crossing uses extended cinematic"),crossingTime>0&&crossingDuration==4.6);
            s.camera=eye->GetActorLocation();next();
        }
    }else if(s.stage==4){
        if(s.age==33){
            Expect(TEXT("cinematic arrives in destination"),arrived&&w.Area==ERegion::Sea&&crossingTime>0);
            Expect(TEXT("cinematic camera moves"),FVector::Dist(eye->GetActorLocation(),s.camera)>50.);
            const auto& post=eye->GetCameraComponent()->PostProcessSettings;
            const double distance=V::Dist(eye->GetActorLocation(),World(Outlook(w.Area)+Z(2.45)));
            Expect(TEXT("cinematic focus follows the lighthouse"),distance>4000.&&fabs(post.DepthOfFieldFocalDistance-distance)<1.);
            TestShot(TEXT("SeaArrivalAnimation"));
        }
        tap(40,EKeys::SpaceBar);
        if(s.age==45){
            Expect(TEXT("cinematic skip restores play"),crossingTime==0&&valid(player));
            TravelTo(ERegion::Home,false);
            Expect(TEXT("repeat crossing is shorter"),crossingDuration==2.65&&crossingTime>0);
        }
        tap(65,EKeys::Escape);
        if(s.age==70){
            Expect(TEXT("escape skips without pause menu"),crossingTime==0&&!menu&&w.Area==ERegion::Home);
            place(Pier);onPier=true;night=false;weather=0;s.bag=fishBag;s.species=b.Species;next();
        }
    }else if(s.stage>=5&&s.stage<=8){
        // All four outcomes use controller input and the production fishing update.
        const int offset=s.stage==5?20:0;
        if(s.stage==5&&s.age<=20){
            tap(2,EKeys::R);tap(8,EKeys::E);
            if(s.age==13){
                Expect(TEXT("early E retracts without reward"),cast==0&&fishBag==s.bag&&b.Species==s.species);
                Expect(TEXT("early E is consumed without contextual action"),!actionsOpen&&speech.IsEmpty());
            }
            return;
        }
        const int fishingAge=s.age-offset;
        tap(offset+2,EKeys::R);
        if(fishingAge==12){Expect(TEXT("casting starts from input"),cast>0&&angling.Phase==EPhase::Casting);if(s.stage==8)TestShot(TEXT("FishingCast"));}
        if(fishingAge==45){Expect(TEXT("waiting keeps fish unawarded"),angling.Phase==EPhase::Waiting&&fishBag==s.bag);if(s.stage==8)TestShot(TEXT("UnderwaterFish"));}
        if(s.stage==5){
            if(fishingAge==72){Expect(TEXT("bite has response window"),angling.Phase==EPhase::Bite);TestShot(TEXT("FishingBite"));}
            if(fishingAge==130){Expect(TEXT("missed bite shows the escaping fish"),angling.Phase==EPhase::Escaped&&hook>=0);TestShot(TEXT("FishingEscape"));}
            if(fishingAge==165){Expect(TEXT("missed bite escapes without reward"),cast==0&&angling.Phase==EPhase::Idle&&fishBag==s.bag&&b.Species==s.species);next();}
        }else{
            if(angling.Phase==EPhase::Bite&&!s.strikeAt){s.strikeAt=s.age;s.reel=true;InjectKey(EKeys::E,true);}
            if(s.strikeAt&&s.age==s.strikeAt+1&&s.stage!=6){s.reel=false;InjectKey(EKeys::E,false);}
            if(angling.Phase==EPhase::Fighting){
                if(s.stage==8){
                    bool desired=s.reel;
                    if(angling.Tension>.66)desired=false;else if(angling.Tension<.43)desired=true;
                    if(desired!=s.reel){s.reel=desired;InjectKey(EKeys::E,s.reel);}
                    if(!s.fightShot&&angling.Time>2.){Expect(TEXT("struggle requires time and keeps reward pending"),fishBag==s.bag&&angling.Progress>0&&angling.Progress<1);TestShot(TEXT("FishingStruggle"));s.fightShot=true;}
                }
            }
            if(angling.Phase==EPhase::Landing&&!s.landingShot&&angling.ResultTime<.7){
                Expect(TEXT("landing awards exactly one fish"),s.stage==8&&fishBag==s.bag+1);
                bool recovered=false,incompatible=false;
                auto* saved=UTrailAlbum::Open(true,recovered,incompatible);
                Expect(TEXT("landed species survives reload"),b.Valid()&&!w.bSaveFailed&&saved&&!recovered&&!incompatible&&
                    saved->Generation==b.Generation&&saved->Species==b.Species&&b.Species!=s.species);
                TestShot(TEXT("FishingLanding"));s.landingShot=true;InjectKey(EKeys::E,false);s.reel=false;
            }
            if(s.strikeAt&&cast==0){
                if(s.stage==8){Expect(TEXT("successful catch settles once"),s.landingShot&&fishBag==s.bag+1);next();}
                else{Expect(s.stage==6?TEXT("overloaded line escapes without reward"):TEXT("slack line escapes without reward"),!s.landingShot&&fishBag==s.bag&&b.Species==s.species);next();}
            }
            if(s.age>1400){Expect(TEXT("fishing outcome completed before timeout"),false);CancelFishing();next();}
        }
    }else if(s.stage==9){
        if(s.age==1){
            rank=3;MakeGarden();place(bed(1)+V(0,1.2,0));
            done=true;night=false;twilight=0.;weather=0;
            photo=view=true;cameraHelp=0.;focusShift=0.;
            subject=V(23.9,-1.65,1.7);focus=subject;lensWidth=12.8;tilt=30.;angle=0.;
        }
        if(s.age==40){
            Expect(TEXT("completed festival keeps floating lights hidden in daylight"),done&&!lamps->IsVisible());
            TestShot(TEXT("RefinedCourtyard"));
        }
        if(s.age==45){
            place(V(0,-5.65,0));night=true;weather=0;
            photo=view=true;cameraHelp=0.;focusShift=0.;
            subject=V(5.6,-13.95,.28);focus=subject;lensWidth=35.5;tilt=38.;angle=0.;
        }
        if(s.age==125){
            Expect(TEXT("completed festival shows floating lights on a clear night"),done&&twilight>.9&&lamps->IsVisible());
            const FProcMeshSection* shells=lamps->GetProcMeshSection(0);
            const FProcMeshSection* flames=lamps->GetProcMeshSection(1);
            const FProcMeshSection* reflections=lamps->GetProcMeshSection(2);
            Expect(TEXT("visible floating lights contain lanterns and flames"),shells&&flames&&!shells->ProcVertexBuffer.IsEmpty()&&!flames->ProcVertexBuffer.IsEmpty());
            Expect(TEXT("lotus lamps retain emission and water glints"),reflections&&!reflections->ProcVertexBuffer.IsEmpty()&&
                lamps->GetMaterial(0)&&lamps->GetMaterial(0)->GetName().Contains(TEXT("Bloom"))&&
                lamps->GetMaterial(1)==lamps->GetMaterial(0)&&lamps->GetMaterial(2)==spray->GetMaterial(0));
            TestShot(TEXT("FloatingLotusLights"));
        }
        if(s.age==135){photo=view=guideActive=false;guideRegion=-1;night=false;twilight=0.;weather=0;next();}
    }else if(s.stage==10){
        auto framePool=[&](ERegion region,V target,double width,double pitch){
            ArriveAt(region,true);place(Landing(region));
            photo=view=true;cameraHelp=focusShift=0.;
            subject=focus=Origin(region)+target;lensWidth=width;tilt=pitch;angle=0.;
            // Direct placement bypasses the normal weather update on arrival.
            Camera(1.);Weather(1.);
        };
        if(s.age==1)framePool(ERegion::Flowers,V(-9,3.8,.1),19,62);
        if(s.age==42)TestShot(TEXT("BlossomPond"));
        if(s.age==47)framePool(ERegion::Frost,V(6.1,10,3.19),13,40);
        if(s.age==88)TestShot(TEXT("SnowSpring"));
        if(s.age==93)framePool(ERegion::Temple,V(-8.7,6.4,3.04),14,42);
        if(s.age==134)TestShot(TEXT("TemplePond"));
        if(s.age==139)framePool(ERegion::Stars,V(0,-.5,.4),34,43);
        if(s.age==179){
            bool submerged=LakeFishCount>0,swimming=submerged;
            for(int i=0;i<LakeFishCount;i++){
                for(int j=0;j<240;j++){
                    const double t=.5*j;
                    const V p=LakeFishAt(i,t),q=p-Origin(ERegion::Stars);
                    double deckHeight=0;
                    submerged&=p.Z<0.&&p.Z>Terrain(ERegion::Stars,q)&&q.Size2D()>4.5&&!Deck(ERegion::Stars,q,deckHeight);
                    swimming&=gap(p,LakeFishAt(i,t+2.))>.01;
                }
            }
            Expect(TEXT("star lake fish stay underwater outside the stone deck"),submerged);
            Expect(TEXT("star lake schools move without casting"),swimming);
            TestShot(TEXT("StarShoal"));
        }
        if(s.age==239)TestShot(TEXT("StarShoalLater"));
        if(s.age==244){
            ArriveAt(ERegion::Home,true);place(V(0,-5.65,0));next();
        }
    }else if(s.stage==11){
        if(s.age<=105)ArchiveTest(s.age);
        if(s.age==106){
            auto& q=journeyQA;
            FString result=FString::Printf(TEXT("polish_checks=%d/%d failures=%s"),q.passed,q.checks,*q.failures);
            FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("PolishResult.txt")));
            UE_LOG(LogTemp,Display,TEXT("POLISH %s"),*result);FPlatformMisc::RequestExit(false);
        }
    }
}
