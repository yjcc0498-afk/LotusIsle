#include "Isle.h"
#include "World/IsleWorld.h"
#include "Garden.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"

void AIsleHUD::ApplyBookLook(){
    const TCHAR* variants[]={TEXT("Traveler34"),TEXT("Maple34"),TEXT("Moon34")};
    hero->Dress(variants[countryside->Album->Wardrobe]);
    hero->Pose(seconds,step,walkWeight,0.,false,0.);
}

void AIsleHUD::PortraitTest(){
    using namespace Garden;
    ++frame;
    auto tap=[&](int f,FKey key){
        if(frame==f||frame==f+1)InjectKey(key,frame==f);
    };
    if(frame==40){
        Expect(TEXT("seven rigs"),hero->JointCount()==22&&folk[0]->JointCount()==22&&folk[1]->JointCount()==22&&
            neighbors[0]->JointCount()==22&&neighbors[1]->JointCount()==22&&neighbors[2]->JointCount()==22&&neighbors[3]->JointCount()==22);
        Preset(4);cameraHelp=0;
    }
    if(frame==80)TestShot(TEXT("PortraitJade"));
    tap(84,EKeys::P);tap(91,EKeys::X);tap(97,EKeys::P);tap(100,EKeys::Four);
    if(frame==131){Expect(TEXT("maple"),hero->JointCount()==22&&countryside->Album->Wardrobe==1);cameraHelp=0;TestShot(TEXT("PortraitMaple"));}
    tap(136,EKeys::P);tap(141,EKeys::X);tap(147,EKeys::P);tap(151,EKeys::Four);
    if(frame==186){Expect(TEXT("moon"),hero->JointCount()==22&&countryside->Album->Wardrobe==2);cameraHelp=0;TestShot(TEXT("PortraitMoon"));}
    tap(188,EKeys::P);tap(196,EKeys::X);
    if(frame==221){
        Expect(TEXT("jade again"),hero->JointCount()==22&&countryside->Album->Wardrobe==0);
        bool a=false,b=false;
        auto album=UTrailAlbum::Open(true,a,b);Expect(TEXT("save look"),album&&!a&&!b&&album->Wardrobe==0);
        FString result=FString::Printf(TEXT("portrait_checks=%d/%d bones=%d failures=%s"),journeyQA.passed,journeyQA.checks,hero->JointCount(),*journeyQA.failures);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("PortraitResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("PORTRAIT %s"),*result);
        FPlatformMisc::RequestExit(false);
    }
}
