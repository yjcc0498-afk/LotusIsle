#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"

// Runs at the end of Polish. Title, pause, confirmations and load use the
// same input dispatch as a player, with an isolated and empty test directory.
void AIsleHUD::ArchiveTest(int age){
    using namespace Garden;
    using namespace Isles;
    using Page=FIsleArchive::EPage;
    if(!testing||!polishTest)return;
    auto& a=archive;
    auto& world=*countryside;
    const auto tap=[&](int f,FKey key){if(age==f||age==f+1)InjectKey(key,age==f);};
    const auto manualIndex=[&](){
        return a.records.IndexOfByPredicate([](const FIsleRecord& row){return row.journey==1&&row.manual;});
    };
    const V saved=floorAt(River::At(8.5,-12.4));
    if(age==1){
        InitArchive();
        Expect(TEXT("archive starts in isolated title"),menu&&a.title&&a.records.IsEmpty()&&a.cursor==1);
    }
    if(!a.directory.StartsWith(FPaths::ProjectSavedDir()/TEXT("QA/Journeys36/"))){
        if(age==1)Expect(TEXT("archive test sandbox"),false);
        return;
    }
    if(age==5)TestShot(TEXT("ArchiveTitle"));
    tap(7,EKeys::E);
    if(age==11){
        Expect(TEXT("title creates independent journey"),!menu&&a.current==1&&fishBag==1&&found==0&&world.Album->Visits==1);
        world.Album->Visits|=Bit(ERegion::Town);
        ArriveAt(ERegion::Town,true);
        player=saved;pet=floorAt(saved+V(.8,0,0));focus=player+Z(1.3);
        town.memory.day=2;town.memory.journal=3;town.memory.seat=1;
        world.Album->Wardrobe=2;world.Album->Species=1;
        found=7;done=invited=true;heard=7;returned=companion=true;
        fishBag=8;rank=1;bond=6;herbs=4;guideActive=true;
        SaveJourney();
    }
    tap(13,EKeys::Escape);tap(15,EKeys::Down);
    if(age==17){
        Expect(TEXT("pause highlights manual save"),menu&&!a.title&&a.cursor==1);
        TestShot(TEXT("ArchivePause"));
    }
    tap(19,EKeys::E);
    if(age==22){
        RefreshArchive();
        Expect(TEXT("manual and automatic records are separate"),a.records.Num()==2&&manualIndex()>=0);
        fishBag=12;
    }
    tap(24,EKeys::E);
    if(age==27){
        Expect(TEXT("existing manual save asks before overwrite"),a.page==Page::Overwrite&&a.cursor==0);
        TestShot(TEXT("ArchiveOverwrite"));
    }
    tap(29,EKeys::Escape);
    if(age==31)Expect(TEXT("overwrite cancellation returns to manual save"),a.page==Page::Main&&a.cursor==1);
    tap(32,EKeys::E);tap(35,EKeys::Down);tap(38,EKeys::Enter);
    if(age==40){
        Expect(TEXT("confirmed overwrite rotates manual files"),a.page==Page::Main&&a.cursor==1&&
            IFileManager::Get().FileExists(*(a.directory/TEXT("Journey0001_Manual_B.sav"))));
        fishBag=51;bond=0;heard=found=0;companion=returned=done=invited=false;world.Album->Wardrobe=0;
        town.memory={};player=floorAt(River::Dock);
    }
    tap(42,EKeys::Down);tap(44,EKeys::E);
    if(age==46){
        Expect(TEXT("load menu sorted newest first"),a.page==Page::Load&&manualIndex()==0);
        TestShot(TEXT("ArchiveLoad"));
    }
    tap(48,EKeys::Enter);
    if(age==51){
        Expect(TEXT("manual load restores inventory"),!menu&&fishBag==12&&rank==1&&bond==6&&herbs==4);
        Expect(TEXT("manual load restores two island stories"),done&&invited&&found==7&&returned&&companion&&heard==7);
        Expect(TEXT("manual load restores district and exact footing"),world.Area==ERegion::Town&&gap(player,saved)<.01&&valid(player));
        Expect(TEXT("manual load restores river memories"),town.memory.day==2&&town.memory.journal==3&&town.memory.seat==1);
        Expect(TEXT("manual load restores wardrobe fish and guidance"),world.Album->Wardrobe==2&&world.Album->Species==1&&guideActive);
    }
    tap(52,EKeys::Escape);
    if(age==54)TestShot(TEXT("UIPause"));
    if(age==55){
        const auto damaged=a.directory/TEXT("Journey0001_Manual_B.sav");
        TArray<uint8> bytes;
        const bool read=FFileHelper::LoadFileToArray(bytes,*damaged)&&bytes.Num()>32;
        if(read)bytes[24]^=0x4e;
        Expect(TEXT("corruption fixture modifies latest test save"),read&&FFileHelper::SaveArrayToFile(bytes,*damaged));
        ArchivePage(Page::Load);
        const int i=manualIndex();
        Expect(TEXT("damage marked with available fallback"),i>=0&&a.records[i].readable&&a.records[i].backup);
        if(i>=0)a.cursor=i;
    }
    tap(57,EKeys::E);
    if(age==60){
        Expect(TEXT("CRC fallback restores previous manual save"),!menu&&fishBag==8&&gap(player,saved)<.01);
        Expect(TEXT("earlier manual restore creates separate journey"),a.current==2&&world.Album->JourneyId==2);
        Expect(TEXT("second damaged rotation isolated to QA"),FFileHelper::SaveStringToFile(TEXT("bad"),*(a.directory/TEXT("Journey0001_Manual_A.sav"))));
        RefreshArchive();
        const int i=manualIndex();
        Expect(TEXT("two damaged files cannot reset current progress"),i>=0&&!a.records[i].readable&&!OpenArchive(i)&&fishBag==8);
    }
    tap(62,EKeys::Escape);
    if(age==64){a.cursor=4;fishBag=27;}
    tap(65,EKeys::Enter);
    if(age==68)Expect(TEXT("return to title saves current session"),menu&&a.title&&a.current==0&&a.cursor==0);
    tap(70,EKeys::E);
    if(age==73)Expect(TEXT("continue opens latest good journey"),!menu&&a.current==2&&fishBag==27&&gap(player,saved)<.01);
    tap(75,EKeys::Escape);
    if(age==77){a.cursor=4;night=true;weather=1;twilight=rain=1.;angle=52.;zoom=12.;}
    tap(78,EKeys::E);tap(81,EKeys::Down);tap(84,EKeys::E);
    if(age==87){
        Expect(TEXT("new game resets stories and inventory without overwrite"),a.current==3&&!menu&&fishBag==1&&!found&&!done&&!heard&&rank==0&&world.Area==ERegion::Home);
        Expect(TEXT("new game clears river and companion state"),!companion&&!returned&&!town.memory.journal&&town.memory.day==1&&!guideActive);
        Expect(TEXT("new game restores clear daylight"),!night&&!weather&&!twilight&&!rain&&!mist&&!dusk&&!snow&&!spray->IsVisible()&&!flakes->IsVisible());
        Expect(TEXT("new game restores original camera and landing"),!angle&&zoom==36.&&gap(player,Landing(ERegion::Home))<.01&&
            valid(player)&&gap(pet,V(-1.24,-5.74,0))<.35&&gap(focus,V(0,-2.17,0))<.04);
        town.memory.day=2;
        const bool savedDayTwo=WriteArchive(false);
        RefreshArchive();
        Expect(TEXT("waiting at home until day two cannot unlock town on reload"),savedDayTwo&&OpenArchive(0)&&a.current==3&&
            town.memory.day==2&&world.Album->Visits==Bit(ERegion::Home));
        town.memory.day=3;
        const bool savedDayThree=WriteArchive(false);
        RefreshArchive();
        Expect(TEXT("waiting at home until day three cannot start illness on reload"),savedDayThree&&OpenArchive(0)&&a.current==3&&
            town.memory.day==3&&world.Album->Visits==Bit(ERegion::Home)&&!world.Album->TonicDay);
        RefreshArchive();
        const int index=a.records.IndexOfByPredicate([](const FIsleRecord& r){return r.journey==1&&!r.manual;});
        Expect(TEXT("original autosave survives manual rewind and restart"),index>=0&&OpenArchive(index)&&fishBag==12&&a.current==1);
    }
    if(age==91){
        player=floorAt(River::Dock);Board();
        Expect(TEXT("save while sailing"),afloat&&WriteArchive(false));
        RefreshArchive();
        Expect(TEXT("sailing save returns safely to dock"),!a.records.IsEmpty()&&OpenArchive(0)&&!afloat&&gap(player,River::Dock)<.01&&valid(player));
    }
    tap(94,EKeys::Escape);tap(97,EKeys::R);
    if(age==101)Expect(TEXT("old R shortcut still returns home"),!menu&&world.Area==ERegion::Home&&!InTown()&&valid(player));
    if(age==102){
        PauseArchive();a.cursor=5;
        const FString directory=a.directory;
        a.directory.Empty();ArchiveConfirm();a.directory=directory;
        Expect(TEXT("failed save on quit requests explicit confirmation"),menu&&a.page==Page::Discard&&!a.discardToTitle&&!a.cursor);
        ArchiveConfirm();
        Expect(TEXT("default cancellation keeps current progress"),menu&&a.page==Page::Main&&a.cursor==5&&a.current==1&&fishBag==12);
        a.cursor=4;a.directory.Empty();ArchiveConfirm();a.directory=directory;
        a.cursor=1;ArchiveConfirm();
        Expect(TEXT("explicit discard can return to title after save failure"),menu&&a.page==Page::Main&&a.title&&!a.current);
    }
    if(age==103){
        // Produce the text-only format, then add UE 5.8 Travels34 slots with
        // only pre-snapshot properties changed. Never read the player's files.
        const FString root=a.directory/TEXT("Legacy");
        const FString first=root/TEXT("SaveGames/Travels34_A.sav"),second=root/TEXT("SaveGames/Travels34_B.sav");
        const auto legacyIndex=[&](){
            RefreshArchive();
            return a.records.IndexOfByPredicate([](const FIsleRecord& r){return !r.journey;});
        };
        const auto put=[&](const TCHAR* name,const FString& value){return FFileHelper::SaveStringToFile(value,*(root/name));};
        const FString garden=TEXT("9 1 4 2 2 0 0.00 0 0.00 3 20.00 0.00 0.00 0.00 0.00 0.00 0.00");
        const bool texts=IFileManager::Get().MakeDirectory(*(root/TEXT("SaveGames")),true)&&
            put(TEXT("Journey.txt"),TEXT("31"))&&put(TEXT("GardenV2.txt"),garden);
        int legacy=legacyIndex();
        Expect(TEXT("text-only migration starts separate playable journey"),texts&&legacy>=0&&OpenArchive(legacy)&&
            a.current==4&&done&&found==7&&night&&fishBag==9&&bond==4&&rank==2&&world.Album->Visits==1);
        River::FRiverMemory river;river.day=2;river.seat=1;river.journal=3;
        auto* old=NewObject<UTrailAlbum>();
        old->Generation=2;old->Wardrobe=1;old->Visits|=Bit(ERegion::Bamboo);
        TArray<uint8> left,right;
        const bool slotA=UGameplayStatics::SaveGameToMemory(old,left)&&FFileHelper::SaveArrayToFile(left,*first);
        old->Generation=3;old->Wardrobe=2;
        const bool slotB=UGameplayStatics::SaveGameToMemory(old,right)&&FFileHelper::SaveArrayToFile(right,*second);
        const bool riverFiles=put(TEXT("Zhenxi.txt"),river.Encode())&&put(TEXT("Egret.txt"),TEXT("31"));
        legacy=legacyIndex();
        Expect(TEXT("six legacy files prefer newest complete UE slot"),slotA&&slotB&&riverFiles&&legacy>=0&&
            !a.records[legacy].backup&&OpenArchive(legacy)&&a.current==5&&world.Album->Wardrobe==2&&fishBag==9);
        const int visits=Bit(ERegion::Home)|Bit(ERegion::Town)|Bit(ERegion::Egret)|Bit(ERegion::Bamboo);
        Expect(TEXT("legacy migration infers missing visits and restores river story"),world.Album->Visits==visits&&
            town.memory.day==2&&town.memory.journal==3&&heard==7&&companion&&returned&&done);
        TArray<uint8> originalA,originalB;
        const auto unchanged=[&](const TCHAR* name,const FString& value){
            FString data;return FFileHelper::LoadFileToString(data,*(root/name))&&data==value;
        };
        Expect(TEXT("migration leaves all six legacy files intact"),WriteArchive(false)&&
            FFileHelper::LoadFileToArray(originalA,*first)&&originalA==left&&
            FFileHelper::LoadFileToArray(originalB,*second)&&originalB==right&&
            unchanged(TEXT("Journey.txt"),TEXT("31"))&&unchanged(TEXT("GardenV2.txt"),garden)&&
            unchanged(TEXT("Zhenxi.txt"),river.Encode())&&unchanged(TEXT("Egret.txt"),TEXT("31")));
        if(right.Num()>16)right.SetNum(right.Num()-15);
        const bool truncated=FFileHelper::SaveArrayToFile(right,*second);
        legacy=legacyIndex();
        Expect(TEXT("truncated old slot restores intact alternate"),truncated&&legacy>=0&&a.records[legacy].backup&&
            OpenArchive(legacy)&&a.current==6&&world.Album->Wardrobe==1);
        const bool damaged=FFileHelper::SaveStringToFile(TEXT("bad"),*first);
        legacy=legacyIndex();
        Expect(TEXT("two damaged legacy slots reject blank recovery"),damaged&&legacy>=0&&!a.records[legacy].readable&&
            !OpenArchive(legacy)&&a.current==6&&world.Album->Wardrobe==1&&fishBag==9);
    }
}
