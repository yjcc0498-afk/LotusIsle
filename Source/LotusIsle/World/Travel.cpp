#include "Isle.h"
#include "NPC/Households.h"
#include "World/IsleWorld.h"
#include "World/Scenery.h"
#include "World/LandscapeArt.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

using namespace Garden;
using namespace Isles;
namespace Isles {
const FPortal* FirstLeg(ERegion start,ERegion goal){
    if(start==goal)return nullptr;
    ERegion parent[Isles::RegionCount]={};
    int seen=Bit(start);TArray<ERegion> fringe{start};
    for(int head=0;head<fringe.Num();head++){
        auto node=fringe[head];
        for(const auto& e:Trails())if(e.from==node&&!(seen&Bit(e.to))){
            parent[int(e.to)]=node;seen|=Bit(e.to);
            if(e.to==goal){
                while(parent[int(goal)]!=start)goal=parent[int(goal)];
                return Road(start,goal);
            }
            fringe.Add(e.to);
        }
    }
    return nullptr;
}
}

void AIsleHUD::InitTrails(){
    countryside=GetWorld()->GetSubsystem<UIsleWorld>();countryside->Start(testing);
    scenery=NewObject<UIsleScenery>(this);scenery->RegisterComponent();
    for(const TCHAR* name:{TEXT("BellLow"),TEXT("BellMid"),TEXT("BellHigh"),TEXT("SouthTide"),TEXT("QuietPines"),TEXT("RillSong"),TEXT("Crickets"),TEXT("WildBough")}){
        auto* wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Garden/%s.%s"),name,name));
        if(wave)sounds.Add(name,wave);
    }
    souvenirs=Make();souvenirLight=Make(TEXT("Bloom"));souvenirLight->SetCastShadow(false);
    ApplyBookLook();RefreshSouvenir();MakePavilion();
    if(countryside->bReadOnly)Notice(TEXT("发现新版山海存档，本次探索只读。"));
    else if(countryside->bRecovered)Notice(TEXT("山海手记有一页受潮，已尝试取回上一份记录。"));
}

void AIsleHUD::PlayFieldSound(FName name){
    if(!name.IsNone())Sound(*name.ToString());
}
void AIsleHUD::FieldWeather(){
    auto& w=*countryside;
    const bool wet=weather==1;
    night=town.memory.Dark();
    if(!wet)weather=night?0:town.memory.hour==River::EHour::Sunset?3:
                        town.memory.hour==River::EHour::Morning?2:0;
    const bool wheel=w.Album->bWheel;
    w.Weather(town.memory.hour,town.memory.wet,wet);
    if(!wheel&&w.Album->bWheel){
        Notice(TEXT("山溪涨水了。三道竹槽满了，水车转了起来。"));Sound(TEXT("Chime"));
    }
}
void AIsleHUD::TravelTo(ERegion r,bool fast){
    if(afloat||cast>0||Busy()||view||town.crossing>0||ferry>0||flight>0||chorus||
        town.choosing||town.seated||!speech.IsEmpty()||crossingTime>0||menu)return;
    const ERegion from=Locate(player);
    if(r==from||r>=ERegion::Count)return;
    if(fast?!(countryside->Album->Visits&Bit(r)):!Road(from,r))return;
    targetRegion=r;throughMap=fast;arrived=false;
    crossingDuration=(countryside->Album->Visits&Bit(r))?2.65:4.6;
    chart=journal=false;messageTime=hint=0;crossingTime=.001;
    Sound((r==ERegion::Sea||r==ERegion::Egret||r==ERegion::Home)?TEXT("Splash"):TEXT("ReedNote"));
}
void AIsleHUD::ArriveAt(ERegion r,bool fast){
    auto& w=*countryside;
    ERegion before=Locate(player);
    const bool home=before==ERegion::Home||before==ERegion::Egret;
    const bool back=r==ERegion::Home||r==ERegion::Egret;
    if(home&&!back){town.homeNight=night;town.homeWeather=weather;}
    const FPortal* dest=fast?nullptr:Road(r,before);
    V p=dest?dest->place:Landing(r);
    if(r==ERegion::Town&&!fast&&before!=ERegion::Bamboo)p=River::Dock;
    if(r==ERegion::Egret&&fast)p=WestPier;
    if(guideRegion==int(r))guideRegion=-1;
    w.Visit(r);
    scenery->Rebuild(this,r);
    if(!home&&back){night=town.homeNight;weather=town.homeWeather;}
    if(!back){
        if(home)weather=town.memory.cloth==River::ECloth::InRain?1:0;
        FieldWeather();
    }
    player=floorAt(p);
    auto companionSpot=[&](){
        for(int i=0;i<12;i++){
            V q=floorAt(p+R(.39+i*2.4,.89));
            if(valid(q)&&fabs(q.Z-player.Z)<.39)return q;
        }
        return player;
    };
    pet=companionSpot();
    boatPos=r==ERegion::Egret?WestMoor:r==ERegion::Town?River::Launch:V(-10,-13.75,0);
    boatDir=r==ERegion::Town?0.:PI;boatSpeed=0;trackTime=-1;
    trail.Reset();trail.Add(player);hint=0;catMode=ECatAction::Follow;catTime=sleepClock=0;
    angle=0;direction=heroHeading=catDir=Wild(r)?atan2(-p.X,Isles::Origin(r).Y-p.Y):0.;
    zoom=Wild(r)?28.:36.;focus=player+Z(1.62);
    town.talking=-1;town.spirit=false;town.stillness=town.restOars=0;
    onPier=r==ERegion::Home&&gap(p,Pier)<2.;nearby=wild=plot=-1;
    PaintTown();
    if(Wild(r))scenery->Paint(w,player,.075,twilight);
    Notice(w.Here().Title+TEXT("   ·   ")+w.Here().Landscape+TEXT("    V 看山海图"));
}
void AIsleHUD::TravelUpdate(double dt){
    crossingTime+=dt;
    auto pc=GetOwningPlayerController();
    bool skip=pc->WasInputKeyJustPressed(EKeys::SpaceBar)||pc->WasInputKeyJustPressed(EKeys::Escape);
    if(!arrived&&(skip||crossingTime>=.48)){
        ArriveAt(targetRegion,throughMap);
        arrived=true;Camera(1.);Weather(.8);Animate(0,0);IslandAnimation();
    }
    if(arrived&&!skip){
        seconds+=dt;Camera(dt);Weather(dt);Animate(0,0);IslandAnimation();
        if(Wild(targetRegion))scenery->Paint(*countryside,player,dt,twilight);
        const V normalEye=eye->GetActorLocation();
        const FRotator normalRotation=eye->GetActorRotation();
        double u=sat((crossingTime-.48)/(crossingDuration-.48));
        V look=Wild(targetRegion)?Outlook(targetRegion):targetRegion==ERegion::Town?River::At(2.,0.)+Z(1.5):player+Z(1.2);
        if(targetRegion==ERegion::Sea)look+=Z(2.45);
        const V cinematic=World(look+R(.62-.33*u,42.-7.*u)+Z(28.-5.*u));
        const FRotator rotation=(World(look)-cinematic).Rotation();
        double blend=1.-FMath::SmoothStep(.58,1.,u);
        eye->SetActorLocation(FMath::Lerp(normalEye,cinematic,blend));
        eye->SetActorRotation(FQuat::Slerp(normalRotation.Quaternion(),rotation.Quaternion(),blend));
        // Camera() restores gameplay optics every frame. Follow the landmark
        // during the fly-in, then pull focus back to the player with the rig.
        auto& post=eye->GetCameraComponent()->PostProcessSettings;
        post.DepthOfFieldFocalDistance=FMath::Lerp(double(post.DepthOfFieldFocalDistance),V::Dist(cinematic,World(look)),blend);
        post.DepthOfFieldSensorWidth=FMath::Lerp(double(post.DepthOfFieldSensorWidth),90.,blend);
        post.DepthOfFieldFstop=FMath::Lerp(double(post.DepthOfFieldFstop),4.,blend);
    }
    if(skip||crossingTime>crossingDuration){crossingTime=0;Camera(1.);guideReplan=0;}
}

FString AIsleHUD::ExitPrompt() const{
    if(afloat||Busy()||cast>0||!speech.IsEmpty())return {};
    auto e=Nearby(Locate(player),player);
    if(!e)return {};
    return FString(TEXT("E   "))+e->path+TEXT("   ·   ")+countryside->Row(e->to).Title;
}
V AIsleHUD::GuideTo() const{
    if(guideRegion>=0||guideActive){
        if(auto e=FirstLeg(Locate(player),ERegion(guideRegion>=0?guideRegion:MissionRegion())))return e->place;
        return MissionTarget();
    }
    if(InField())return countryside->Guide();
    if(InTown())return TownTarget();
    if(WestSide())return Chimes[WestTarget()];
    return !invited?Guide:!(found&1)?Pier:!(found&2)?Pine:!(found&4)?Garden::Tea:Hall;
}
FString AIsleHUD::GuideLabel() const{
    if(guideRegion>=0||guideActive){
        if(auto e=FirstLeg(Locate(player),ERegion(guideRegion>=0?guideRegion:MissionRegion()))){
            return TEXT("E  ")+countryside->Row(e->to).Title;
        }
    }
    return TEXT("下一步");
}
bool AIsleHUD::TravelInput(double dt){
    auto pc=GetOwningPlayerController();
    auto key=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    auto& w=*countryside;
    auto& b=*w.Album;
    if((chart||journal)&&BookTabs())return true;
    if(chart){
        if(key(EKeys::V)||key(EKeys::Escape)||key(EKeys::I)){chart=false;BookPointer(false);return true;}
        if(bookPage!=2){
            if(key(EKeys::Left)||key(EKeys::Right)){
                bookPage=(bookPage+(key(EKeys::Left)?4:1))%5;riverPage=bookPage==1;
            }
            return true;
        }
        if(key(EKeys::Left)||key(EKeys::A)||key(EKeys::Up))chartAt=(chartAt+Isles::RegionCount-1)%Isles::RegionCount;
        if(key(EKeys::Right)||key(EKeys::D)||key(EKeys::Down))chartAt=(chartAt+1)%Isles::RegionCount;
        const FKey numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        for(int i=0;i<Isles::RegionCount;i++)if(key(numbers[i]))chartAt=i;
        if(key(EKeys::O)){
            b.bClock=!b.bClock;w.ClockTime=0.;w.Commit();Sound(TEXT("ReedNote"));
        }
        if(key(EKeys::F)||key(EKeys::Enter)){
            chart=false;BookPointer(false);
            if(chartAt==int(w.Area)){
                guideRegion=-1;guideActive=false;guidePath.Reset();hint=guideReplan=0.;
                Notice(TEXT("收起线路，随处走走。"));return true;
            }
            if(key(EKeys::Enter)&&(b.Visits&(1<<chartAt))&&!afloat)TravelTo(ERegion(chartAt),true);
            else{
                guideRegion=chartAt;hint=10.;guideActive=true;guideReplan=0.;
                Notice(afloat?TEXT("先靠岸，再跟着栗子出发。"):TEXT("循途而行   ·   再按 F 可改看眼前的线索。"));
            }
        }
        return true;
    }
    if(menu||view||cast>0||Busy()||!speech.IsEmpty())return false;
    if(key(EKeys::V)){
        if(!journal||bookPage!=2)chartAt=int(w.Area);
        chart=true;bookPage=2;riverPage=false;journal=false;BookPointer(true);return true;
    }
    if(journal)return false;
    if(!afloat&&key(EKeys::K)){
        if(auto e=Nearby(w.Area,player))TravelTo(e->to,false);
        else Notice(TEXT("先靠近渡头或路牌。按 V 选一处地方，F 可指路。"));
        return true;
    }
    if(!afloat&&key(EKeys::X)){
        b.Wardrobe=(b.Wardrobe+1)%3;w.Commit();ApplyBookLook();
        Notice(b.Wardrobe==1?TEXT("换上「霜枫」  ·  红褐窄袖，束发轻装"):b.Wardrobe==2?
            TEXT("换上「月白」  ·  银蓝外衫，玉簪和竹篓"):TEXT("换上「听荷」  ·  青衫斗笠，背篓红绦"));return true;
    }
    if(!afloat&&key(EKeys::Z)&&!InTown()&&!WestSide()&&!InField()&&gap(player,V(-2.01,-3.57,0))<2.67){
        if(!b.Keepsakes)Notice(TEXT("空着的小木几，刚好能放一件远行带回的礼物。"));
        else{
            do{b.Display=(b.Display+1)%Isles::RegionCount;}while(b.Display&&!(b.Keepsakes&(1<<b.Display)));
            RefreshSouvenir();w.Commit();
            Notice(b.Display?TEXT("案头换上「")+w.Row(ERegion(b.Display)).Keepsake+TEXT("」"):TEXT("暂时收好案头的纪念物。"));
        }
        return true;
    }
    if((InField()||InTown())&&returned&&key(EKeys::L)){
        companion=!companion;SaveWest();Sound(TEXT("ReedNote"));
    }
    if(!afloat){
        if(key(EKeys::Y)){
            if(!InTown())AdvanceTime(true);
        }else if(w.AdvanceClock(dt))AdvanceTime(false);
    }
    return false;
}

void AIsleHUD::FieldAction(){
    auto& w=*countryside;
    int i=w.Nearest(player);
    if(i>=0){
        gathering=.88;
        const V q=Site(w.Area,i)-player;
        direction=atan2(q.X,q.Y);
    }
    const int display=w.Album->Display;
    const auto action=w.Observe(player);
    if(action.bRemember)w.Commit();
    if(display!=w.Album->Display)RefreshSouvenir();
    PlayFieldSound(action.note);
    if(action.words==w.Here().Memory)Say(w.Here().Legend+TEXT("   ·   山海拾遗"),action.words);
    else Notice(action.words);
}
void AIsleHUD::FieldPhoto(const FString& path){
    const auto& w=*countryside;
    if(!InField()||!w.Event.visible||w.Knows(w.Album->Photos)||!Isles::Wild(Locate(subject)))return;
    V at=w.Subject();
    V ray=World(at)-eye->GetActorLocation();
    const FRotator rot=eye->GetActorRotation();
    int sx=0,sy=0;GetOwningPlayerController()->GetViewportSize(sx,sy);
    const double width=(ray|rot.Vector())*tan(FMath::DegreesToRadians(eye->GetCameraComponent()->FieldOfView*.5));
    if(width<=0||width>1350.||sx<=0||sy<=0||fabs(ray|rot.RotateVector(V::RightVector))>width*.86||
        fabs(ray|rot.RotateVector(V::UpVector))>width*sy/sx*.88)return;
    pendingFrame=path;photoRegion=int(w.Area);
}
void AIsleHUD::FieldTick(double dt,bool walking){
    auto& w=*countryside;
    if(!pendingFrame.IsEmpty()&&IFileManager::Get().FileSize(*pendingFrame)>8){
        w.Album->Photos|=1<<photoRegion;pendingFrame.Empty();w.Commit();Sound(TEXT("Chime"));
    }
    if(!afloat&&!ferry&&!town.crossing&&Locate(player)!=w.Area){
        w.Visit(Locate(player));
        if(guideRegion==int(w.Area))guideRegion=-1;
    }
    if(Neighbours::OnCalendar(*w.Album,town.memory))w.Commit();
    WatchLake(dt,walking);
    if(w.bSaveFailed){Notice(TEXT("山海手记暂时无法写入，请检查剩余磁盘空间。"));w.bSaveFailed=false;}
    const auto action=w.Update(dt,player,walking,photo||view||!speech.IsEmpty());
    if(action.bRemember)w.Commit();
    if(!action.words.IsEmpty()){Notice(action.words);PlayFieldSound(action.note);}
    if(InField())scenery->Paint(w,player,dt,FMath::Max(twilight,dusk*.65));
    if(!muted){
        FName desired;
        if(InField())desired=w.Area==ERegion::Sea?"SouthTide":w.Area==ERegion::Frost?"QuietPines":
            w.Area==ERegion::Bamboo?"RillSong":night?"Crickets":"WildBough";
        if(desired!=soundscape){
            if(IsValid(landscapeAudio))landscapeAudio->FadeOut(.64f,0.);
            soundscape=desired;landscapeAudio=nullptr;
            if(auto sound=sounds.Find(desired.ToString())){
                landscapeAudio=UGameplayStatics::SpawnSound2D(this,*sound,.001f);
            }
        }
        if(IsValid(landscapeAudio)&&InField()){
            const double distance=gap(player,Site(w.Area,w.Area==ERegion::Bamboo?5:SiteCount(w.Area)-1));
            landscapeAudio->SetVolumeMultiplier(.14+.42*sat(1.-distance/18.));
        }
    }
}
