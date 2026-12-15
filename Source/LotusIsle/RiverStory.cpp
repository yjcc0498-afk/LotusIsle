#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "NPC/Households.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace River {
void FRiverMemory::Rain(bool raining,bool closed){
    if(raining){
        wet=true;
        if(!closed&&cloth==ECloth::Hanging)cloth=ECloth::InRain;
    }else if(cloth==ECloth::InRain)cloth=ECloth::Stored;
}
void FRiverMemory::Advance(bool raining,bool closed){
    hour=EHour((int(hour)+1)%4);
    if(hour==EHour::Morning){
        day=FMath::Min(day+1,999999);
        wet=raining;
    }
    if(cloth==ECloth::Helped&&(Dark()||hour==EHour::Morning))cloth=ECloth::GiftReady;
    if(!raining&&cloth==ECloth::Stored&&(hour==EHour::Morning||hour==EHour::Noon))cloth=ECloth::Delivered;
    Rain(raining,closed);
}
FString FRiverMemory::Encode() const{
    return FString::Printf(TEXT("ZX1 %d %d %d %d %d %d %d %d %d"),int(hour),int(cloth),int(light),seat,umbrella,journal,day,photoDay,int(wet));
}
bool FRiverMemory::Decode(const FString& text){
    TArray<FString> fields;
    if(text.ParseIntoArrayWS(fields)!=10||fields[0]!=TEXT("ZX1"))return false;
    const int limits[]={3,6,3,2,2,7,999999,999999,1};
    int n[9];
    for(int i=0;i<9;i++){
        const FString& f=fields[1+i];
        if(f.Len()>6||!LexTryParseString(n[i],*f)||n[i]<0||n[i]>limits[i]||FString::FromInt(n[i])!=f)return false;
    }
    if(!n[6]||n[7]>n[6]||((n[2]>=2)!=(n[7]>0)))return false;
    hour=EHour(n[0]);cloth=ECloth(n[1]);light=ELight(n[2]);seat=n[3];umbrella=n[4];
    journal=n[5];day=n[6];photoDay=n[7];wet=n[8]!=0;
    return true;
}
namespace {
FString Slot(bool test){return FPaths::ProjectSavedDir()/(test?TEXT("RiverTest.tmp"):TEXT("Zhenxi.txt"));}
const TCHAR* Names[]={TEXT("阿夏   ·   茶铺掌柜"),TEXT("阿砚   ·   染布师傅"),TEXT("陆伯   ·   伞匠"),TEXT("老周   ·   船工")};
V Destination(const FRiverMemory& m,int i,bool rain){
    bool closing=m.hour>=EHour::Sunset;
    switch(i){
    case 0:
        if(rain)return At(11.8,-6.35);
        if(m.hour==EHour::Morning)return At(10.45,-9.25);
        if(closing)return At(10.4,-5.);
        return Tea;
    case 1:
        if(rain||m.cloth==ECloth::InRain)return At(-10.67,-6.13);
        if(closing&&m.Curtain())return At(8.82,-4.68);
        if(m.hour==EHour::Morning)return At(-8.7,-1.94);
        return Dye;
    case 2:
        if(closing||rain)return At(10.1,-2.96);
        if(m.hour==EHour::Morning)return At(-8.32,9.64);
        return Stall;
    default:
        if(m.Dark())return At(8.16,-18.22);
        return m.hour==EHour::Morning?At(9.,-12.29):Boatman;
    }
}
// Navigate along the two clear riverside lanes. A resident crossing a bridge
// finishes that crossing before responding to another change of weather.
void Walk(FWalker& person,V goal,double dt,double crossing){
    V p=person.pos;
    double u=Bank(p),dest=Bank(goal);
    int side=person.bank;
    V next=goal;
    if(person.crossing&&side*u<=-8.05){
        person.crossing=false;
        side=person.bank=-side;
    }
    if(person.crossing||side*dest<0){
        if(!person.crossing&&fabs(u-8.14*side)>.06)next=At(side*8.14,p.Y);
        else if(!person.crossing&&fabs(p.Y-crossing)>.048)next=At(side*8.14,crossing);
        else{person.crossing=true;next=At(-side*8.14,crossing);}
    }else if(fabs(p.Y-goal.Y)>1.){
        if(fabs(u-side*8.4)>.08)next=At(side*8.4,p.Y);
        else next=At(side*8.4,goal.Y);
    }
    V diff=next-p;
    double dist=FMath::Min(2.14*dt,diff.Size2D());
    V d=diff.GetSafeNormal2D()*dist;
    if(fabs(next.Y-p.Y)>.5&&fabs(Bank(next)-u)<.24)d.X=Bend(p.Y+d.Y)-Bend(p.Y);
    person.pos=Garden::floorAt(p+d);
    person.gait+=dist*5.2;
    person.speed=FMath::FInterpTo(person.speed,dist>.0005?.82:0.,dt,11.);
    if(dist>.0005)person.yaw=atan2(d.X,d.Y);
}
}
}

using namespace Garden;
using namespace River;

void AIsleHUD::SaveTown(){
    if(!riverTest){SaveJourney();return;}
    const FString path=Slot(true),tmp=path+TEXT(".new");
    if(!FFileHelper::SaveStringToFile(town.memory.Encode(),*tmp)||
        !IFileManager::Get().Move(*path,*tmp,true,false,false,true))Notice(TEXT("枕溪镇手记未能写入。"));
}
void AIsleHUD::LoadTown(){
    FString data;
    if(riverTest&&FFileHelper::LoadFileToString(data,*Slot(true))&&!town.memory.Decode(data))
        Notice(TEXT("枕溪镇手记格式异常，暂按初访处理。"));
}
void AIsleHUD::InitTown(){
    const TCHAR* rigs[]={TEXT("Xia34"),TEXT("Yan34"),TEXT("Lu34"),TEXT("Zhou34")};
    for(int i=0;i<4;i++){
        neighbors[i]=NewObject<UHanfuRig>(this);neighbors[i]->Dress(rigs[i]);
    }
    PlaceTownsfolk();
    wildlife=Make();tackle=Make();
    ghost=Make(TEXT("Bloom"));sparkles=Make(TEXT("Bloom"));
    ghost->SetCastShadow(false);sparkles->SetCastShadow(false);
    PaintTown();
}
void AIsleHUD::PlaceTownsfolk(){
    auto& b=*countryside->Album;
    for(int i=0;i<4;i++){
        auto& person=town.people[i];
        person.pos=floorAt(Neighbours::Destination(b,town.memory,i,Destination(town.memory,i,false)));
        person.bank=Bank(person.pos)>0?1:-1;
        person.yaw=-person.bank*1.85;
        neighbors[i]->SetWorldLocation(World(person.pos));
    }
}
void AIsleHUD::TownWeather(){
    night=town.memory.Dark();
    if(weather!=1)weather=night?0:town.memory.hour==EHour::Sunset?3:town.memory.hour==EHour::Morning?2:0;
    town.memory.Rain(weather==1,Neighbours::Resting(*countryside->Album));SaveTown();
}
void AIsleHUD::TravelTown(bool outward){
    if(afloat||(!onPier&&outward)||(!outward&&!TownDock()))return;
    if(outward){town.homeNight=night;town.homeWeather=weather;}
    town.arriving=outward;town.crossing=.001;town.talking=-1;
    afloat=true;boatPos=outward?V(-10,-13.75,0):Launch;
    boatDir=outward?PI:0.;boatSpeed=1.;catMode=ECatAction::Follow;
    trail.Reset();hint=messageTime=sleepClock=0;angle=0.;Sound(TEXT("Splash"));
}
void AIsleHUD::LeaveSeat(){
    town.seated=town.choosing=false;town.talking=-1;
    catMode=ECatAction::Follow;sleepClock=0;trail.Reset();trail.Add(player);
}
int AIsleHUD::TownNearby() const{
    if(!InTown()||afloat||InsideShop())return -1;
    int idx=-1;
    double best=2.43;
    for(int i=0;i<6;i++){
        V q=i<4?town.people[i].pos:i==4?Well:Grove;
        double d=gap(player,q);
        if(d<best){idx=i;best=d;}
    }
    return idx;
}
void AIsleHUD::TownAct(){
    if(InsideShop()){EnterShop();return;}
    int who=TownNearby();
    if(who<0){Notice(TEXT("在街坊、柳下井或竹林石刻旁按 E。F 让栗子带路。"));return;}
    FRiverMemory& m=town.memory;
    town.talking=who;
    V q=who<4?town.people[who].pos:who==4?Well:Grove;
    direction=atan2(q.X-player.X,q.Y-player.Y);
    if(who<4){
        auto& b=*countryside->Album;
        int old=b.Rumors;
        FString reply=Neighbours::Speak(b,m,who);
        if(!reply.IsEmpty()){
            if(b.Rumors!=old)countryside->Commit();
            Say(River::Names[who],reply);return;
        }
    }
    if(who==0){
        town.choosing=true;hint=messageTime=0;Sound(TEXT("Call"));return;
    }
    FString words;
    if(who==1){
        if(m.cloth==ECloth::InRain){
            m.cloth=ECloth::Helped;
            words=TEXT("你接住那头，我就能解绳了。多亏你，今晚茶铺就能挂上这幅蓝帘。");
            Sound(TEXT("Harvest"));
        }else if(m.cloth==ECloth::GiftReady){
            m.cloth=ECloth::Knot;
            words=TEXT("阿夏说蓝帘衬得茶汤更亮了。剩下的布，我编了个同花色的结，系在你背篓上吧。");
            Sound(TEXT("Chime"));
        }else if(m.cloth==ECloth::Helped)words=TEXT("等天黑了，到茶铺瞧瞧。你帮我接下的蓝布，能遮住半扇夕阳。");
        else if(m.cloth==ECloth::Stored)words=TEXT("我把布挪进檐下了。下个晴天，再给阿夏送去吧。");
        else if(m.Curtain())words=TEXT("那帘上的白花，照着旧渡口的灯影印的。听说现在还会亮。");
        else words=TEXT("这蓝要在风里晾透。要是赶上下雨，你过来帮我接一下布角可好？");
    }else if(who==2){
        if(!m.umbrella){
            m.umbrella=1;words=TEXT("借你一把油纸伞。等雨停了再带回来，我替你紧紧线。天晴时，我就在伞摊。");
        }else if(m.umbrella==1&&weather!=1){
            m.umbrella=2;words=TEXT("伞骨还好，线有些松。我缠两圈。下次看见伞底有金光，就去石桥下看看。");
        }else words=weather==1?TEXT("伞慢慢用。有年夜里，我从柳下井打水，桶里捞起了整座旧渡口。"):TEXT("往石桥走，过桥南边有口井。井里有时能听见水底的铃声。");
    }else if(who==3){
        if(m.CanShow()){
            m.light=ELight::Told;Sound(TEXT("Home"));
            words=TEXT("这相片里的三盏鱼灯，是我爹挂的呀。旧渡早拆了，衔灯鲤还记得送人回家。");
        }else if(m.light==ELight::Photo)words=TEXT("你拍到了？等明早光线好些，再让我细看。按 Y 可以歇到下个时辰。");
        else if(m.light==ELight::Told)words=TEXT("下回经过石桥，我先替你收桨。咱们让水里的老朋友走在前面。");
        else if(m.light==ELight::Seen)words=TEXT("水底有鱼灯？再见到时，按 P、9 对准桥洞，按 F 拍一张给我看看。");
        else words=TEXT("下过雨的夜里，从这里按 E 选择泛舟。往北划到石桥前，松开桨，别惊动那道金光。");
    }else if(who==4){
        m.journal|=1;Sound(TEXT("Splash"));
        words=TEXT("井边的青苔还湿着。桶底刻有一尾鱼，鱼鳞间写着「雨歇，灯从水底来」。");
    }else{
        m.journal|=2;Sound(TEXT("ReedNote"));
        words=m.wet?TEXT("雨水沿石纹亮起来，银羽往桥头飞去。「夜半停桨，三灯照旧津。」"):
            TEXT("竹影下刻着一行小字。「若问旧津，待雨洗青石。」");
    }
    Say(who<4?River::Names[who]:who==4?TEXT("柳下井   ·   苔痕"):TEXT("青竹坞口   ·   石刻"),words);
    SaveTown();
}
FString AIsleHUD::TownGoal() const{
    const auto& m=town.memory;
    if(afloat&&m.light==ELight::Photo)return TEXT("旧渡留影  ·  E 选择靠岸返航");
    if(town.spirit)return m.light>=ELight::Photo?TEXT("衔灯鲤  ·  旧渡留影"):TEXT("P → 9 → F  拍下旧渡");
    if(m.CanShow())return TEXT("去给老周看相片");
    if(m.light==ELight::Photo)return TEXT("Y 到次日  ·  找老周");
    if(Neighbours::Resting(*countryside->Album)&&!afloat)return (countryside->Album->Rumors&Neighbours::Parcel)?TEXT("山草在篓里  ·  西岸染坊"):TEXT("西岸的染坊今天歇业");
    if(m.cloth==ECloth::InRain)return TEXT("西岸接布  ·  或留檐下");
    if(m.Dark()&&m.wet&&weather==0&&m.light!=ELight::Told){
        if(!afloat)return TEXT("渡口按 E  ·  北上寻灯");
        if(StillPool(boatPos))return TEXT("松桨等候  ·  水静灯明");
        return boatPos.Y>20.?TEXT("往南划回石桥前"):TEXT("向北划近石桥");
    }
    if(m.cloth==ECloth::GiftReady)return TEXT("去看看阿砚的回礼");
    if(m.light==ELight::Told)return TEXT("灯已归渡  ·  自在闲游");
    if(!m.seat&&!afloat)return TEXT("沿东岸走到茶铺");
    if(!m.wet)return TEXT("柳下井  ·  T 唤一场雨");
    return weather!=0?TEXT("T 转晴  ·  Y 等到入夜"):TEXT("Y 等到夜里  ·  寻旧渡");
}
void AIsleHUD::RecordTownPhoto(const FString& path){
    if(!town.spirit||town.memory.light>=ELight::Photo||!InTown()||weather!=0||!night)return;
    int w=0,h=0;GetOwningPlayerController()->GetViewportSize(w,h);
    if(w<=0||h<=0)return;
    const auto rot=eye->GetActorRotation();
    auto visible=[&](V site,double margin){
        const V delta=World(site)-eye->GetActorLocation();
        double d=delta|rot.Vector();
        double half=d*tan(FMath::DegreesToRadians(eye->GetCameraComponent()->FieldOfView*.5));
        return d>0&&fabs(delta|rot.RotateVector(V::RightVector))<margin*half&&
            fabs(delta|rot.RotateVector(V::UpVector))<margin*half*h/w;
    };
    if(visible(Guardian(town.localTime),.76)&&visible(At(0,21.,.1),.76)&&
        visible(At(-1.73,21.,.1),.96)&&visible(At(1.73,21.,.1),.96))town.pendingPhoto=path;
    else Notice(TEXT("把衔灯鲤和三盏鱼灯一起框进来，按 9 可归位。"));
}

void AIsleHUD::TownTick(double dt){
    auto key=[&](FKey k){return GetOwningPlayerController()->WasInputKeyJustPressed(k);};
    auto& m=town.memory;
    if(!town.pendingPhoto.IsEmpty()&&IFileManager::Get().FileSize(*town.pendingPhoto)>8){
        m.light=ELight::Photo;m.photoDay=m.day;town.pendingPhoto.Empty();SaveTown();Sound(TEXT("Chime"));
    }
    if(town.crossing>0){
        town.crossing+=dt;
        double t=town.crossing/4.8;
        const bool second=t>=.5,atTown=second==town.arriving;
        double y=(second?2*t-2:2*t)*7.6;
        boatPos=atTown?At(2.78,-16.+y*(town.arriving?1.:-1.)):V(-10,-13.75-y*(town.arriving?1.:-1.),0);
        boatDir=town.arriving==atTown?0.:PI;direction=boatDir;paddlePhase+=dt*4.5;
        player=boatPos+Z(.31+.039*sin(2.1*seconds));
        if(t>=1||key(EKeys::Escape)||key(EKeys::SpaceBar)){
            afloat=false;boatSpeed=0;town.crossing=0;
            bool arrive=town.arriving;
            player=floorAt(arrive?River::Dock:Pier);boatPos=arrive?Launch:V(-10,-13.75,0);
            boatDir=arrive?0.:PI;direction=angle=0;pet=floorAt(player+V(.49,.64,0));
            trail.Reset();trail.Add(player);catMode=ECatAction::Follow;sleepClock=0;
            if(arrive){
                if(m.cloth==ECloth::InRain)weather=1;
                TownWeather();
                Notice(m.seat?TEXT("枕溪镇   ·   阿夏还记得你的座位。"):TEXT("枕溪镇   ·   沿右岸逛茶铺，按 I 看河街手记。"));
            }else{night=town.homeNight;weather=town.homeWeather;PaintTown();Notice(TEXT("听荷屿    ·    已靠岸")); }
            Sound(TEXT("Call"));
        }
        if(River::Inside(focus)!=InTown())focus=player+Z(1.);
        return;
    }
    if(!InField()&&!view&&speech.IsEmpty()&&!Busy()&&cast<=0&&!town.choosing&&!town.seated&&!afloat&&key(EKeys::M)&&!WestSide()){
        if(onPier||TownDock())TravelTown(!InTown());
        else Notice(InTown()?TEXT("到东岸渡口按 E 选择返回听荷屿。"):TEXT("去左下方西栈桥，按 E 选择前往枕溪镇。"));
        if(town.crossing>0)return;
    }
    if(!InTown()&&!River::Inside(focus))return;
    if(InTown()&&speech.IsEmpty()&&!Busy()&&!view&&cast<=0){
        if(town.choosing){
            int seat=key(EKeys::One)?1:key(EKeys::Two)?2:0;
            if(key(EKeys::Escape))LeaveSeat();
            else if(seat){
                bool known=seat==m.seat;
                m.seat=seat;town.choosing=false;town.seated=true;town.talking=-1;
                player=floorAt(Seats[seat-1]);direction=PI;trail.Reset();
                pet=floorAt(player+V(-.64,0,0));catMode=ECatAction::Sleep;catTime=0;SaveTown();
                Notice(known?TEXT("阿夏把热茶放回你惯坐的位置。"):TEXT("茶香正好，按 T 听雨，按 Y 等一等。"));Sound(TEXT("Call"));
            }
        }else if(town.seated&&(key(EKeys::Escape)||key(EKeys::E)||key(EKeys::SpaceBar))){
            LeaveSeat();
        }else if(key(EKeys::Y)){
            AdvanceTime(true);
        }
    }
    if(speech.IsEmpty()&&!town.choosing)town.talking=-1;
    // Keep time while taking a picture, but do not disturb an encounter when framing.
    town.localTime+=dt;
    if(!photo){
        bool calm=InTown()&&afloat&&cast<=0&&m.wet&&m.Dark()&&weather==0&&StillPool(boatPos)&&boatSpeed<.045;
        town.stillness=calm?town.stillness+dt:0.;
        if(town.stillness>=2.55&&!town.spirit){
            town.spirit=true;Sound(TEXT("Home"));hint=0;
            if(m.light==ELight::Unknown)m.light=ELight::Seen;
            m.journal|=4;SaveTown();
            Notice(TEXT("衔灯鲤   ·   水下有一座渡口。按 P、9、F 留影。"));
        }
        if(!calm)town.spirit=false;
    }
    for(int i=0;i<4;i++){
        auto& person=town.people[i];
        if(i!=town.talking){
            const V dest=Neighbours::Destination(*countryside->Album,m,i,Destination(m,i,weather==1));
            Walk(person,dest,dt,i<2?Timber:Arch);
        }
        else person.speed=0;
        if(gap(player,person.pos)<3.75&&person.speed<.1)person.yaw=atan2(player.X-person.pos.X,player.Y-person.pos.Y);
        else if(person.speed<.05)person.yaw=person.bank>0?-1.96:1.98;
    }
    town.frameTime+=dt;
    if(town.frameTime>=.033){town.frameTime=0;PaintTown();}
}
