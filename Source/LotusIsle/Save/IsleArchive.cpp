#include "Save/IsleArchive.h"
#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "World/Scenery.h"
#include "NPC/Households.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"

using namespace Isles;
using namespace Garden;

namespace {
FString JourneyFile(int journey,bool manual,int side){
    return FString::Printf(TEXT("Journey%04d_%s_%s.sav"),journey,manual?TEXT("Manual"):TEXT("Auto"),side?TEXT("B"):TEXT("A"));
}

bool GardenFormat(const FString& data){
    TArray<FString> words;
    if(data.ParseIntoArrayWS(words)!=17)return false;
    for(const FString& word:words)
        if(word.Len()>16||!word.IsNumeric()||!FMath::IsFinite(FCString::Atod(*word)))return false;
    return true;
}

bool ValidJourney(const UTrailAlbum& b){
    River::FRiverMemory memory;
    return b.Valid()&&b.JourneyVersion==1&&b.JourneyId>0&&b.SavedUtc>0&&b.SavedUtc<=FDateTime::MaxValue().GetTicks()&&
        !(b.JourneyBits&~31)&&!(b.EgretBits&~31)&&GardenFormat(b.GardenState)&&memory.Decode(b.RiverState)&&
        b.MapIndex>=0&&b.MapIndex<RegionCount&&(b.Visits&(1<<b.MapIndex))&&
        !b.Footing.ContainsNaN()&&b.Footing.SizeSquared()<2000.*2000.&&int(Locate(b.Footing))==b.MapIndex&&
        b.WeatherIndex>=0&&b.WeatherIndex<=4&&b.HomeWeather>=0&&b.HomeWeather<=4&&
        FMath::IsFinite(b.Facing)&&FMath::IsFinite(b.CameraAngle)&&b.CameraZoom>=7.&&b.CameraZoom<=45.;
}

// Check the entire serialized payload before asking UE to construct an object.
// Each checkpoint is independent of the previous session and of the old slots.
UTrailAlbum* ReadJourney(const FString& file,bool& future){
    TArray<uint8> data;
    const int64 size=IFileManager::Get().FileSize(*file);
    if(size<=8||size>1024*1024||!FFileHelper::LoadFileToArray(data,*file)||data.Num()!=size)return nullptr;
    uint32 expected;
    FMemory::Memcpy(&expected,data.GetData()+data.Num()-4,4);
    data.SetNum(data.Num()-4);
    if(FCrc::MemCrc32(data.GetData(),data.Num())!=expected)return nullptr;
    auto* book=Cast<UTrailAlbum>(UGameplayStatics::LoadGameFromMemory(data));
    if(book&&(book->JourneyVersion>1||book->Revision>1))future=true;
    return book&&ValidJourney(*book)?book:nullptr;
}

struct FPair {
    UTrailAlbum* latest=nullptr;
    int side=-1;
    bool broken=false,future=false;
};
FPair ReadPair(const FString& directory,int journey,bool manual){
    FPair pair;
    for(int side=0;side<2;side++){
        const FString path=directory/JourneyFile(journey,manual,side);
        if(!IFileManager::Get().FileExists(*path))continue;
        auto* book=ReadJourney(path,pair.future);
        if(!book||book->JourneyId!=journey||book->bManual!=manual){pair.broken=true;continue;}
        if(!pair.latest||book->SavedUtc>pair.latest->SavedUtc){pair.latest=book;pair.side=side;}
    }
    return pair;
}

bool StoreJourney(UTrailAlbum& book,const FString& directory){
    auto& files=IFileManager::Get();
    if(!files.MakeDirectory(*directory,true))return false;
    const FPair pair=ReadPair(directory,book.JourneyId,book.bManual);
    if(pair.future)return false;
    if(pair.latest)book.SavedUtc=FMath::Max(book.SavedUtc,pair.latest->SavedUtc+1);
    TArray<uint8> payload;
    if(!ValidJourney(book)||!UGameplayStatics::SaveGameToMemory(&book,payload))return false;
    const uint32 crc=FCrc::MemCrc32(payload.GetData(),payload.Num());
    payload.Append(reinterpret_cast<const uint8*>(&crc),4);
    // Never replace the last known-good copy. Validate the staged file before
    // publishing it, including when the other file was damaged.
    const FString path=directory/JourneyFile(book.JourneyId,book.bManual,pair.side==0?1:0);
    const FString temp=path+TEXT(".new");
    if(!FFileHelper::SaveArrayToFile(payload,*temp))return false;
    bool future=false;
    const auto* staged=ReadJourney(temp,future);
    return staged&&staged->SavedUtc==book.SavedUtc&&staged->JourneyId==book.JourneyId&&
        staged->bManual==book.bManual&&files.Move(*path,*temp,true,false,false,true);
}

bool LegacyExists(const FString& fixture){
    const FString root=fixture.IsEmpty()?FPaths::ProjectSavedDir():fixture;
    for(const TCHAR* name:{TEXT("Journey.txt"),TEXT("GardenV2.txt"),TEXT("Egret.txt"),TEXT("Zhenxi.txt")})
        if(IFileManager::Get().FileExists(*(root/name)))return true;
    if(!fixture.IsEmpty())return FPaths::FileExists(root/TEXT("SaveGames/Travels34_A.sav"))||
        FPaths::FileExists(root/TEXT("SaveGames/Travels34_B.sav"));
    return UGameplayStatics::DoesSaveGameExist(TEXT("Travels34_A"),0)||UGameplayStatics::DoesSaveGameExist(TEXT("Travels34_B"),0);
}
UTrailAlbum* ReadLegacy(const FString& fixture,bool& recovered){
    bool future=false;
    auto* book=UTrailAlbum::Open(false,recovered,future,fixture);
    if(future||!book||!book->Valid()||book->JourneyVersion||book->JourneyId||book->bManual)return nullptr;
    const FString root=fixture.IsEmpty()?FPaths::ProjectSavedDir():fixture;
    auto text=[&](const TCHAR* name,FString& data){
        const FString file=root/name;
        return !IFileManager::Get().FileExists(*file)||FFileHelper::LoadFileToString(data,*file);
    };
    FString journey=TEXT("0"),egret=TEXT("0");
    River::FRiverMemory memory;
    book->RiverState=memory.Encode();
    book->GardenState=TEXT("1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0");
    if(!text(TEXT("Journey.txt"),journey)||!text(TEXT("Egret.txt"),egret)||
       !text(TEXT("Zhenxi.txt"),book->RiverState)||!text(TEXT("GardenV2.txt"),book->GardenState)||
       !memory.Decode(book->RiverState)||!GardenFormat(book->GardenState)||
       !LexTryParseString(book->JourneyBits,*journey)||!LexTryParseString(book->EgretBits,*egret)||
       (book->JourneyBits&~31)||(book->EgretBits&~31))return nullptr;
    // Only pre-album journeys need visit credit inferred from the text files.
    // Modern snapshots have their own exact visit and calendar state.
    if(memory.seat||memory.umbrella||memory.journal||memory.day>1||memory.cloth!=River::ECloth::Hanging)
        book->Visits|=Bit(ERegion::Town);
    if(book->EgretBits&7)book->Visits|=Bit(ERegion::Egret);
    Neighbours::OnCalendar(*book,memory);
    book->bNight=(book->JourneyBits&16)!=0;
    book->Footing=Landing(ERegion::Home);book->Facing=PI;
    return book;
}
}

void AIsleHUD::RefreshArchive(){
    auto& a=archive;
    a.records.Reset();a.next=1;
    if(a.directory.IsEmpty())return;
    TArray<FString> names;
    IFileManager::Get().FindFiles(names,*(a.directory/TEXT("Journey*.sav")),true,false);
    TSet<int> seen;
    for(const auto& name:names){
        const int id=FCString::Atoi(*name.Mid(7));
        if(id<1||id>=100000000)continue;
        const bool manual=name.Contains(TEXT("_Manual_"));
        if(name!=JourneyFile(id,manual,0)&&name!=JourneyFile(id,manual,1))continue;
        a.next=FMath::Max(a.next,id+1);
        const int key=id*2+int(manual);
        if(seen.Contains(key))continue;
        seen.Add(key);
        const auto pair=ReadPair(a.directory,id,manual);
        FIsleRecord entry;
        entry.journey=id;entry.manual=manual;entry.backup=pair.broken;
        entry.readable=pair.latest&&!pair.future;
        if(entry.readable){
            const auto& b=*pair.latest;
            River::FRiverMemory memory;memory.Decode(b.RiverState);
            entry.stamp=b.SavedUtc;
            const auto date=FDateTime(b.SavedUtc)+(FDateTime::Now()-FDateTime::UtcNow());
            entry.detail=FString::Printf(TEXT("%s   ·   第 %d 日    %s%s"),*countryside->Row(ERegion(b.MapIndex)).Title,
                memory.day,*date.ToString(TEXT("%m-%d %H:%M")),entry.backup?TEXT("   备份"):TEXT(""));
        }else entry.detail=pair.future?TEXT("来自更新版本，已保护"):TEXT("记录受损，无法读取");
        a.records.Add(entry);
    }
    a.records.Sort([](const FIsleRecord& l,const FIsleRecord& r){return l.stamp>r.stamp;});
    const FString fixture=testing?a.directory/TEXT("Legacy"):FString();
    if(LegacyExists(fixture)){
        bool recovered=false;
        FIsleRecord legacy;
        legacy.readable=ReadLegacy(fixture,recovered)!=nullptr;
        legacy.backup=legacy.readable&&recovered;
        legacy.detail=!legacy.readable?TEXT("旧档受损或版本不兼容，已保留"):
            recovered?TEXT("从备份导入，保留原文件"):TEXT("复制为独立旅程，保留原文件");
        a.records.Add(legacy);
    }
}

bool AIsleHUD::WriteArchive(bool manual){
    auto& a=archive;
    if(a.current<1||a.directory.IsEmpty()||!countryside||!countryside->Album)return false;
    if(testing&&!a.directory.StartsWith(FPaths::ProjectSavedDir()/TEXT("QA/Journeys36/")))return false;
    auto& b=*countryside->Album;
    const auto area=countryside->Area;
    b.JourneyVersion=1;b.JourneyId=a.current;b.bManual=manual;
    b.SavedUtc=FMath::Max(FDateTime::UtcNow().GetTicks(),b.SavedUtc+1);
    b.JourneyBits=found+(invited?8:0)+(done?16:0);
    b.EgretBits=heard+(returned?8:0)+(companion?16:0);
    b.GardenState=GardenState();b.RiverState=town.memory.Encode();
    b.MapIndex=int(area);b.Footing=player;
    if(afloat||town.seated||Locate(player)!=area||!valid(player))
        b.Footing=area==ERegion::Town?River::Dock:area==ERegion::Egret?WestPier:area==ERegion::Home?Pier:Landing(area);
    b.WeatherIndex=weather;b.HomeWeather=town.homeWeather;b.bNight=night;b.bHomeNight=town.homeNight;
    b.bGuide=guideActive;b.Facing=direction;b.CameraAngle=angle;b.CameraZoom=zoom;
    if(!StoreJourney(b,a.directory))return false;
    if(!manual){a.lastSave=seconds;a.retryAfter=0.;countryside->bArchiveDirty=false;}
    return true;
}

bool AIsleHUD::OpenArchive(int index){
    auto& a=archive;
    auto& w=*countryside;
    bool backup=false,forked=false;
    UTrailAlbum* book=nullptr;
    if(index<0){
        book=NewObject<UTrailAlbum>();
        book->GardenState=TEXT("1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0");
        book->RiverState=River::FRiverMemory().Encode();
        book->Footing=Landing(ERegion::Home);book->Facing=PI;
    }else{
        if(!a.records.IsValidIndex(index)||!a.records[index].readable)return false;
        const auto& entry=a.records[index];
        if(entry.journey==0){
            const FString fixture=testing?a.directory/TEXT("Legacy"):FString();
            if(!LegacyExists(fixture))return false;
            book=ReadLegacy(fixture,backup);
        }else{
            const auto pair=ReadPair(a.directory,entry.journey,entry.manual);
            if(pair.future)return false;
            book=pair.latest;backup=pair.broken;
            if(book&&entry.manual){
                const auto current=ReadPair(a.directory,entry.journey,false);
                if(current.future||(current.latest&&current.latest->SavedUtc>book->SavedUtc)){
                    // Rewinding a manual save must not rotate over newer autosaves.
                    book->JourneyId=0;book->bManual=false;forked=true;
                }
            }
        }
    }
    if(!book)return false;
    // Stage new journeys before touching the live world. A failed import or
    // full disk leaves the old save and the current play session intact.
    if(!book->JourneyId){
        if(a.next>=100000000)return false;
        book->JourneyId=a.next;book->JourneyVersion=1;book->SavedUtc=FDateTime::UtcNow().GetTicks();
        if(a.records.Num())book->SavedUtc=FMath::Max(book->SavedUtc,a.records[0].stamp+1);
        if(!StoreJourney(*book,a.directory))return false;
        ++a.next;
    }
    a.current=book->JourneyId;
    w.Album=book;w.Event={};w.Visitor={};w.Sky={};w.Elapsed=w.ClockTime=0.;
    w.bSaveFailed=w.bArchiveDirty=false;
    town=River::FVisit();town.memory.Decode(book->RiverState);
    found=book->JourneyBits&7;invited=(book->JourneyBits&8)!=0;done=(book->JourneyBits&16)!=0;
    heard=book->EgretBits&7;returned=(book->EgretBits&8)&&heard==7;companion=returned&&(book->EgretBits&16);
    RestoreGarden(book->GardenState);
    guideRegion=guideArea=-1;guidePath.Reset();guideReplan=0.;guideActive=book->bGuide;
    menu=helpOpen=actionsOpen=journal=chart=view=photo=afloat=nuzzled=savedPhoto=false;
    BookPointer(false);actionChoices.Reset();speech.Empty();pendingFrame.Empty();photoRegion=-1;
    cast=gathering=walkWeight=disturbance=conversationBlend=0.;hook=-1;angling.Reset();pose={};
    flight=ferry=crossingTime=echoTime=ping=0.;chorus=false;activeNote=-1;step=catstep=0.;
    rain=snow=mist=dusk=0.;messageTime=hint=0.;dipped=false;
    moonTimber->SetVisibility(false);moonRoof->SetVisibility(false);
    moonLantern->SetVisibility(false);silverSteps->SetVisibility(false);
    PlaceTownsfolk();ApplyBookLook();MakeGarden();RefreshSouvenir();
    const ERegion region=ERegion(book->MapIndex);
    weather=book->WeatherIndex;night=book->bNight;twilight=night?1.:0.;
    // Force the selected district's dynamic foliage and guardians to rebuild
    // even when two different journeys stopped on the same map.
    scenery->Release();
    player=floorAt(Landing(ERegion::Home));w.Area=ERegion::Home;
    ArriveAt(region,true);
    town.homeNight=book->bHomeNight;town.homeWeather=book->HomeWeather;
    weather=book->WeatherIndex;night=book->bNight;
    if(region==ERegion::Town||Wild(region))FieldWeather();
    if(valid(book->Footing))player=floorAt(book->Footing);
    pet=player;
    for(int i=0;i<12;i++){
        const V p=floorAt(player+R(.4+i*2.4,.91));
        if(valid(p)&&fabs(p.Z-player.Z)<.39){pet=p;break;}
    }
    direction=heroHeading=catDir=book->Facing;angle=book->CameraAngle;zoom=book->CameraZoom;
    focus=player+Z(1.5);trail.Reset();trail.Add(player);catMode=ECatAction::Follow;
    if(index<0){pet=floorAt(V(-1.24,-5.74,0));focus=V(0,-1.2,1.85);}
    onPier=region==ERegion::Home&&gap(player,Pier)<2.;
    PaintTown();Animate(0,0);Camera(1.);Weather(1.);IslandAnimation();
    w.bArchiveDirty=true;a.lastSave=seconds;a.retryAfter=0.;
    Notice(forked?FString::Printf(TEXT("已从%s另开旅程 %02d   ·   原进度保留"),backup?TEXT("备份"):TEXT("手动存档"),a.current):
        backup?TEXT("已从完好的备份恢复旅程。"):index<0?TEXT("新的旅程开始了   ·   F 跟随主线   F1 查看帮助"):
        FString::Printf(TEXT("已读取旅程 %02d   ·   %s"),a.current,*w.Here().Title));
    return true;
}
