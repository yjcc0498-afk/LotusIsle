#include "Isle.h"
#include "Birds.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace Garden {
void BuildWest(Form& soil,Form& stone,Form& wood,Form& leaves,Form& lit,Form& pool,Form& fall,
               TFunctionRef<void(FString,FString,V,V,double,double)> plant){
    FRandomStream rng(7119);
    auto rand=[&](double a=0.,double b=1.){return rng.FRandRange(a,b);};
    auto at=[](double x,double y){return West+V(x,y,terrace(x,y));};
    auto lane=[](V a){
        double x=a.X,y=a.Y;
        return FMath::Min(FMath::Min(fabs(y+3-.37*sin(x)),fabs(x+.46*sin(y))),
            FMath::Min(fabs(x-5.5-.6*sin(y))+.78*FMath::Max(0.,fabs(y)-3.6),
                       fabs(x+4.22-.35*cos(y))+.69*FMath::Max(0.,fabs(y)-3.4)));
    };
    C gold=ink(0xffbe51),lacquer=ink(0x8b3022),ash=ink(0x647479),white=ink(0xf0e8ce),beam=ink(0x63402a);
    for(int j=-58;j<58;j++)for(int i=-70;i<70;i++){
        double x=i*.2,y=j*.2;if(coast(x,y)>1.045)continue;
        int k=soil.points.Num();
        for(V d:{V(0,0,0),V(.2,0,0),V(.2,.2,0),V(0,.2,0)}){
            double u=x+d.X,v=y+d.Y;
            V n(terrace(u-.06,v)-terrace(u+.06,v),terrace(u,v-.06)-terrace(u,v+.06),.12);
            C tinting=FMath::Lerp(ink(0x3b8241),ink(0xd7ad79),float(sat(1.3-lane(V(u,v,0))+.13*sin(2.1*u-v))));
            soil.vert(at(u,v),n,tinting);
        }
        soil.tri(k,k+1,k+2);soil.tri(k,k+2,k+3);
    }
    for(int j=0;j<22;j++){
        V p=West+V(9.125+j*.25,-3,.697);
        wood.box(p,V(.122,1.26,.09),tint(beam,rand(.92,1.62)));
        if(j%5==0)for(int i:{-1,1}){
            V q=p+V(0,1.16*i,0);
            wood.tube(q-Z(.92),q+Z(.52),.104,.104,beam,9);
            wood.tube(q+Z(.32),q+Z(.4),.124,.124,gold);
        }
    }
    // Jade moon opening, bronze rings, pierced wings and curved coping.
    V base=West+V(0,2.75,2.018),center=base+Z(1.82);
    stone.tube(base-Z(.63),base,2.86,2.71,white,52);
    for(int j=0;j<2;j++)stone.tube(base+Z(.003*j),base+Z(.008+.003*j),2.51-.058*j,2.51-.058*j,j?white:gold,56);
    auto ring=[&](double t,double rad,double dep=0.){return center+V(cos(t)*rad,dep,sin(t)*rad);};
    for(int i=0;i<88;i++){
        double a=2*PI*i/88,b=2*PI*(i+1)/88;
        stone.face(ring(a,2.53,-.31),ring(b,2.53,-.31),ring(b,2.53,.31),ring(a,2.53,.31),ash);
        stone.face(ring(a,2.08,-.31),ring(a,2.08,.31),ring(b,2.08,.31),ring(b,2.08,-.31),white);
        for(int side:{-1,1}){
            double d=.31*side;
            stone.face(ring(a,2.08,d),ring(b,2.08,d),ring(b,2.53,d),ring(a,2.53,d),tint(white,1-.045*(i%2)));
            wood.tube(ring(a,2.18,d),ring(b,2.18,d),.038,.038,gold,6);
            wood.tube(ring(a,2.47,d),ring(b,2.47,d),.056,.056,beam);
        }
        if(i%4==0)wood.ball(ring(a,2.33,-.329),V(.048),gold,7);
    }
    for(int j:{-1,1}){
        V end=base+V(4.03*j,0,-.94);
        stone.box(end+Z(1.68),V(.24,.33,1.78),ash);
        for(double h:{.12,.24,3.37})stone.box(end+Z(h),V(.34,.39,.093),white);
        for(int k=0;k<12;k++){
            V a=end+V(-j*k*.136,0,0);
            stone.box(a+Z(.89),V(.072,.16,.94),white);
            wood.tube(a+Z(1.64),a+Z(2.94),.029,.029,lacquer,6);
        }
        wood.box(end+V(-.84*j,0,2.88),V(1.,.26,.086),beam);
        for(int k=0;k<18;k++){
            V a=end+V(-j*(k*.132-.29),0,3.04+.27*sq((k-9)/9.));
            stone.tube(a+V(0,-.56,-.18),a,.078,.078,ash);
            stone.tube(a,a+V(0,.52,-.17),.078,.078,ash);
        }
        V tether=end+V(0,0,3.6);
        wood.tube(tether,tether+Z(.9),.035,.034,beam);
        V t=tether+V(-.52*j,0,.87);
        wood.tube(tether+Z(.89),t,.04,.043,beam);
        wood.tube(t,t-Z(.85),.016,.012,beam);
        lit.ball(t-Z(.54),V(.22,.22,.31),ink(0xff6833),14);
        wood.tube(t-Z(.82),t-Z(1.13),.04,.014,lacquer);
    }
    BuildCascade(pool,fall,leaves,plant);
    // Keep the pre-existing distribution of plants and stepping stones for old saves.
    for(int i=0;i<209;i++)rng.FRand();
    // Wind instruments, each with a distinct height and hue.
    for(int i=0;i<3;i++){
        V p=floorAt(Chimes[i]);
        stone.tube(p-Z(.24),p+Z(.14),.57,.49,ash,12);
        wood.tube(p+Z(.1),p+Z(.49),.22,.29,lacquer);
        wood.tube(p+Z(.45),p+Z(.57),.45,.45,gold,16);
        for(int k=-2;k<=2;k++){
            V a=p+V(.143*k,0,.57);
            wood.tube(a,a+Z(.55+.115*k+i*.13),.056,.057,ink(0xd6a251));
            wood.tube(a+Z(.43+.115*k+i*.13),a+Z(.48+.115*k+i*.13),.062,.062,lacquer);
        }
    }
    for(int i=0;i<112;i++){
        double a=i*2.4;V p=West+V(12.45*cos(a),10.33*sin(a),rand(-.18,.15));
        if(p.X>West.X+9&&fabs(p.Y-West.Y+3)<1.65)continue;
        double s=rand(.34,.89);
        plant(TEXT("Schist")+FString::FromInt(i%4),TEXT("Schist"),p,V(s,s,s*1.37),i*23,rand(-17,17));
    }
    for(int j=0;j<3;j++){
        V p=j==0?at(-7.81,-4.86):j==1?at(5.85,-4.7):at(8.6,1);
        const bool plum=j!=2;
        V size(j==0?.66:j==1?.55:.79);
        plant(plum?TEXT("PlumBole"):TEXT("SongBole"),TEXT("Pine"),p-Z(.19),size,159*j,0);
        plant(plum?TEXT("PlumCrown"):TEXT("SongCrown"),plum?TEXT("Blossom"):TEXT("Needle"),p-Z(.19),size,159*j,0);
    }
    for(int i=0;i<119;i++){
        double a=rand(-.25,2.12),x=10.1*cos(a)+rand(-1.,1.),y=7.51*sin(a)+rand(-.89,1.);
        if(y<.2||coast(x,y)>.899||gap(V(x,y,0),V(5.84,3.1,0))<1.67)continue;
        V p=at(x,y)-Z(.14),d=R(i*2.4,.12)+Z(rand(.51,.95));
        C green=ink(i%2?0x558642:0x5b7b48);
        for(int k=0;k<8;k++){
            V q=p+d;
            wood.tube(p,q,.058,.052,green,7);
            wood.tube(q-Z(.051),q,.073,.071,ink(0xbfb171),7);
            if(k>2)for(int j=0;j<3;j++){
                double t=i+k*1.21+j*2.4;
                V e=q+R(t,rand(.42,.84))+Z(.23);
                wood.tube(q,e,.017,.006,green,4);
                for(int l=0;l<6;l++){
                    double f=t+l*1.72;V u=e+R(f,.275)+Z(rand(-.18,.06)),g=R(f+1.57,.049);
                    leaves.face(e,u-g,u+R(f,.29)-Z(.179),u+g,ink(l%2?0x92b546:0x5b8f42),1.27);
                }
            }
            p=q;
        }
    }
    for(int i=0;i<2150;i++){
        double x=rand(-12.4,12.4),y=rand(-10,10);V q(x,y,0),p=at(x,y);
        if(coast(x,y)>.91||basin(x,y)<1.07||gap(q,V(0,2.75,0))<3.04)continue;
        if(lane(q)<1.16){
            if(i%11==0&&x<8.9)stone.ball(p,V(.48,.33,.073),tint(white,rand(.71,.92)),10,.2,i);
            continue;
        }
        if(i%4==0)Flower(leaves,p,.33,ink(i%3?0xffceb4:0xffedf1));
        FString kind=i%9==0?TEXT("Bush"):i%3?TEXT("Grass"):TEXT("Fern");
        double s=kind==TEXT("Bush")?.68:rand(.81,1.5);
        plant(kind+FString::FromInt(i%3+(i%3==0?i/3%3:0)),kind,p-Z(kind==TEXT("Bush")?.22:.044),V(s),i*31,0);
    }
}
}

using namespace Garden;
namespace {
const V HomeMoor(-10,-13.75,0);
const TCHAR* const Notes[]={TEXT("SpringNote"),TEXT("ReedNote"),TEXT("EmberNote")};
const int Tune[]={1,0,2,1,2};
FString WestFile(bool test){return FPaths::ProjectSavedDir()/(test?TEXT("EgretTest.tmp"):TEXT("Egret.txt"));}
}
void AIsleHUD::LoadWest(){
    FString data;
    if(westTest&&FFileHelper::LoadFileToString(data,*WestFile(true))){
        int bits=FCString::Atoi(*data);
        heard=bits&7;returned=(bits&8)&&heard==7;companion=returned&&(bits&16);
    }
}
void AIsleHUD::SaveWest(){
    if(!westTest){SaveJourney();return;}
    if(!FFileHelper::SaveStringToFile(FString::FromInt(heard+(returned?8:0)+(companion?16:0)),*WestFile(true)))
        Notice(TEXT("栖鹭洲的记录未能写入。"));
}
bool AIsleHUD::AtWestPier() const{return !afloat&&player.X>West.X+10.44&&WestSide()&&fabs(player.Y-WestPier.Y)<1.26;}
bool AIsleHUD::FerryReady() const{return onPier||AtWestPier()||(afloat&&(gap(boatPos,HomeMoor)<4.||gap(boatPos,WestMoor)<4.));}
int AIsleHUD::WestTarget() const{
    int dest=3;double nearest=999.;
    for(int i=0;i<3;i++)if(!(heard&(1<<i))&&gap(player,Chimes[i])<nearest){nearest=gap(player,Chimes[i]);dest=i;}
    return dest;
}
int AIsleHUD::WestNearby() const{
    if(!WestSide()||afloat)return -1;
    for(int i=0;i<4;i++)if(gap(player,Chimes[i])<(i==3?2.45:1.97))return i;
    return -1;
}
void AIsleHUD::StartFerry(){
    if(!FerryReady()||cast>0||Busy()||chorus||view||!speech.IsEmpty())return;
    westbound=onPier||(afloat&&gap(boatPos,HomeMoor)<4);
    ferry=.001;afloat=true;boatPos=westbound?HomeMoor:WestMoor;boatSpeed=1;
    trail.Reset();catMode=ECatAction::Follow;sleepClock=0;messageTime=0;hint=0;
    Sound(TEXT("Splash"));
}
void AIsleHUD::FinishFerry(){
    afloat=false;boatSpeed=0;ferry=0;boatDir=westbound?-PI*.5:PI;
    boatPos=westbound?WestMoor:HomeMoor;
    player=floorAt(westbound?WestPier:Pier);pet=floorAt(player+V(.52,.74,0));
    trail.Reset();trail.Add(player);direction=westbound?-PI*.5:0;angle=0;
    if(westbound)Notice(returned?TEXT("栖鹭洲    ·    去月洞门重听归曲"):TEXT("栖鹭洲    ·    按 F 找音台，靠近按 E 聆听"));
    else Notice(TEXT("听荷屿    ·    已靠岸"));
    Sound(TEXT("Call"));
}
void AIsleHUD::SongNote(int n){
    activeNote=n;ping=.59;Sound(Notes[n]);
}
void AIsleHUD::WestInteract(){
    int i=WestNearby();
    if(i<0){Notice(TEXT("按 F 看看栗子发现了什么。"));return;}
    if(i<3){
        const TCHAR* words[]={TEXT("泉  ·  碧潭起涟漪，记下了低音。"),TEXT("竹  ·  风过竹叶，记下了中音。"),TEXT("霞  ·  一线暮色，记下了高音。")};
        heard|=1<<i;SongNote(i);SaveWest();
        Notice(heard==7?TEXT("三音齐了！去月洞门前按 E，听一遍归曲。"):words[i]);
    }else if(returned)TriggerFlight();
    else if(heard!=7)Notice(TEXT("门环缺少回声。按 F 去找余下的音台。"));
    else{chorus=true;entered=played=0;echoTime=.001;messageTime=hint=0;ping=0;}
}
void AIsleHUD::TriggerFlight(){
    chorus=false;returned=companion=true;SaveWest();ping=0;
    savedWeather=weather;wasNight=night;weather=3;night=false;
    direction=0;catDir=-.23;flight=.001;messageTime=hint=0;
    if(!muted)finale=UGameplayStatics::SpawnSound2D(this,sounds[TEXT("EgretTheme")],.84f);
}
void AIsleHUD::IslandInput(double dt){
    auto key=[&](FKey k){return GetOwningPlayerController()->WasInputKeyJustPressed(k);};
    ping-=dt;
    const bool skip=key(EKeys::Escape)||key(EKeys::SpaceBar);
    if(ferry>0){
        ferry+=dt;double t=sat(ferry/6.25);
        if(!westbound)t=1.-t;
        const double k=t*t*(3-2*t);
        boatPos=FMath::Lerp(HomeMoor,WestMoor,k)-V(0,2.33*sin(k*PI),0);
        V dir=WestMoor-HomeMoor-V(0,2.33*PI*cos(k*PI),0);if(!westbound)dir*=-1;
        boatDir=atan2(dir.X,dir.Y);direction=boatDir;paddlePhase+=dt*4.6;
        player=boatPos+Z(.31+.039*sin(2.1*seconds));
        if(skip||ferry>=6.25)FinishFerry();
        return;
    }
    if(flight>0){
        flight+=dt;direction=.92*sin((4.37-flight)*.45);
        if(skip||flight>=10.4){
            if(IsValid(finale))finale->FadeOut(.52f,0);
            flight=0;weather=savedWeather;night=wasNight;
            Notice(TEXT("鹭归    ·    按 E 选择召回或放飞同行白鹭"));
        }
        return;
    }
    if(chorus){
        if(key(EKeys::Escape)){chorus=false;ping=0;return;}
        if(key(EKeys::Z)){entered=played=0;echoTime=.001;ping=0;messageTime=0;}
        echoTime+=dt;
        if(played<5&&echoTime>=.64+played*.83)SongNote(Tune[played++]);
        if(echoTime<4.76)return;
        int n=key(EKeys::One)?0:key(EKeys::Two)?1:key(EKeys::Three)?2:-1;
        if(n<0)return;
        SongNote(n);
        if(Tune[entered]!=n){entered=0;Notice(TEXT("音序有误，从第一音重试。Z 可重听。"));return;}
        messageTime=0;
        if(++entered==5)TriggerFlight();
        return;
    }
    if(key(EKeys::N)){
        if(FerryReady())StartFerry();
        else if(!afloat)Notice(WestSide()?TEXT("去岛东侧的栈桥，按 E 选择返回听荷屿。"):TEXT("去左下方的西栈桥，按 E 选择前往栖鹭洲。"));
        else Notice(TEXT("先将小舟靠岸，再按 E 选择渡船。"));
    }
    if(key(EKeys::L)&&returned){
        companion=!companion;SaveWest();Sound(TEXT("ReedNote"));
        Notice(companion?TEXT("白鹭闻声飞来。"):TEXT("白鹭振翅远去。"));
    }
}
void AIsleHUD::IslandAnimation(){
    Form light,wings,foam;
    if(flight>0||companion){
        const int count=flight>0?7:1;
        wings.points.Reserve(count*4200);wings.normals.Reserve(count*4200);
        wings.colors.Reserve(count*4200);wings.indices.Reserve(count*17400);
    }
    FRotator lens=eye->GetActorRotation();
    for(auto* m:flowMats)m->SetVectorParameterValue(TEXT("FlowTime"),C(seconds,twilight,0));
    if(WestSide()||view||ferry>0)Spray(foam,seconds,FMath::DegreesToRadians(lens.Yaw),-FMath::DegreesToRadians(lens.Pitch));
    const C colors[]={ink(0x61c9fc),ink(0x77e55e),ink(0xff762c)};
    if(WestSide()||view||ferry>0){
        for(int i=0;i<3;i++){
            bool on=(heard&(1<<i))!=0;
            double pulseStrength=(activeNote==i?sat(ping*1.8):0.);
            V p=floorAt(Chimes[i])+Z(1.91+sin(seconds*2+i)*.088);
            light.ball(p,V(.106+.09*pulseStrength),on?colors[i]:ink(0xffcc72),9);
            V token=West+V((i-1)*.77,2.3,5.68+.11*cos(seconds*2+i));
            if(on)light.ball(token,V(.131+.135*pulseStrength),colors[i],12);
        }
        for(int i=0;i<109;i++){
            double a=i*2.41+seconds*.21;
            V p=West+V(9*sin(a),6*cos(a*1.22+i),1.22+sq(sin(i+seconds*.72))*1.62);
            light.ball(p,V(.011+.031*sq(sin(seconds*2+i))),ink(0xffd16d),4);
        }
        if(returned)for(int i=0;i<58;i++){
            double a=i*.10833,s=2.29+.04*sin(2*seconds+a*4);
            light.ball(West+V(s*cos(a),2.39,3.84+s*sin(a)),V(.032+.019*sq(sin(seconds*2+a))),ink(0xffad47),5);
        }
    }
    if(flight>0){
        Flock(wings,flight);
        for(int i=0;i<127;i++){
            double a=i*2.41+flight*.4;
            V p=West+V(5*sin(a),2.+4.8*cos(i*3.13),1.22+fmod(i*.589+flight*.79,7.));
            light.ball(p,V(.029+.026*sin(i)),ink(0xffb956),6);
        }
    }else if(companion){
        double a=seconds*.71;
        Fly(wings,player+R(a,2.54)+Z(2.85+.26*sin(1.5*seconds)),a+PI/2,seconds,0,.78,.21);
    }
    auto emit=[](Mesh* m,Form& f){
        m->SetVisibility(!f.points.IsEmpty());
        if(f.points.Num())f.send(m,true);
    };
    emit(stars,light);emit(birds,wings);emit(springs,foam);
}

void AIsleHUD::WestTest(){
    ++frame;
    auto button=[&](FKey key,bool press){
        GetOwningPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
          FInputDeviceId::CreateFromInternalId(0),key,press?IE_Pressed:IE_Released,press?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto tap=[&](int n,FKey k){if(frame==n||frame==n+1)button(k,frame==n);};
    auto snap=[](const TCHAR* name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(FString(name)+TEXT(".png"))),true,false);};
    if(frame==1){
        player=floorAt(Pier);pet=floorAt(Pier+V(.7,.4,0));trail.Reset();trail.Add(player);
    }
    tap(70,EKeys::N);
    // The optional reel records three passages from one deterministic route.
    const bool reel=FParse::Param(FCommandLine::Get(),TEXT("EgretFilm"));
    auto record=[&](const TCHAR* prefix,int number){
        const FString folder=FPaths::ProjectSavedDir()/TEXT("EgretFilm32");
        if(number==0)IFileManager::Get().MakeDirectory(*folder,true);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(folder/FString::Printf(TEXT("%s%04d.png"),prefix,number)),true,false);
    };
    if(reel&&photo)cameraHelp=0;
    if(reel&&frame>=85&&frame<235)record(TEXT("Boat"),frame-85);
    if(reel&&frame>=466&&frame<586)record(TEXT("Mist"),frame-466);
    if(!reel&&frame==139)snap(TEXT("Stern"));
    if(frame==163){if(!reel)snap(TEXT("Crossing"));if(afloat&&ferry>2)testMask|=1;}
    if(frame==297){if(AtWestPier())testMask|=2;snap(TEXT("ArrivalWest"));}
    tap(300,EKeys::P);
    if(frame==446)snap(TEXT("EgretIsle"));
    tap(450,EKeys::Seven);
    if(!reel&&frame==528)snap(TEXT("Spray"));
    if(frame==591)snap(TEXT("Cascade"));
    tap(595,EKeys::P);
    if(frame==602)zoom=23;
    struct Stop{V at;int target;};
    const Stop path[]={
        {West+V(6,-3,0),-1},{West+V(5.85,2.1,0),1},{West+V(5.7,-3,0),-1},
        {West+V(0,-3,0),-1},{West+V(-.46,-5.4,0),2},{West+V(0,-3,0),-1},
        {West+V(-4,-3,0),-1},{West+V(-4.33,.77,0),0},{West+V(-2.86,-.29,0),-1},
        {West+V(0,.41,0),3}};
    if(frame>=610&&frame<1160&&route<UE_ARRAY_COUNT(path)){
        auto goal=path[route];
        if(gap(player,goal.at)>.14)Move((goal.at-player).GetSafeNormal2D()*.137);
        else{
            UE_LOG(LogTemp,Display,TEXT("WEST route=%d site=%d expected=%d"),route,WestNearby(),goal.target);
            if(goal.target>=0&&WestNearby()==goal.target)WestInteract();
            route++;
        }
    }
    if(frame==1165){
        if(chorus&&heard==7)testMask|=4;
        snap(TEXT("Melody"));
    }
    tap(1235,EKeys::One);
    if(frame==1244&&entered==0&&messageTime>0)testMask|=8;
    tap(1250,EKeys::Z);
    if(frame==1310)snap(TEXT("Listening"));
    for(int i=0;i<5;i++)tap(1420+13*i,Tune[i]==0?EKeys::One:Tune[i]==1?EKeys::Two:EKeys::Three);
    if(reel&&frame>=1476&&frame<1782)record(TEXT("Fly"),frame-1476);
    if(frame==1498&&!reel)snap(TEXT("Leader"));
    if(frame==1540&&!reel)snap(TEXT("Sweep"));
    if(frame==1519&&!reel)snap(TEXT("Wing"));
    if(frame==1625&&!reel)snap(TEXT("Passing"));
    if(frame==1560){if(flight>1&&returned)testMask|=16;if(!reel)snap(TEXT("Flight"));}
    if(frame==1679&&!reel)snap(TEXT("Return"));
    if(frame==1800){
        if(flight==0&&companion)testMask|=32;
        heard=0;returned=companion=false;LoadWest();
        if(heard==7&&returned&&companion)testMask|=64;
    }
    tap(1808,EKeys::L);
    if(frame==1818&&!companion)testMask|=128;
    tap(1826,EKeys::L);
    if(frame==1850)snap(TEXT("Companion"));
    if(frame>=1851&&route>=UE_ARRAY_COUNT(path)&&route<UE_ARRAY_COUNT(path)+2){
        V target=route==UE_ARRAY_COUNT(path)?West+V(0,-3,0):WestPier;
        if(gap(player,target)>.147)Move((target-player).GetSafeNormal2D()*.14);
        else route++;
    }
    tap(2014,EKeys::N);tap(2038,EKeys::SpaceBar);
    if(frame==2066){
        if(onPier&&!afloat&&companion)testMask|=256;
        FString out=FString::Printf(TEXT("egret_mask=%d route=%d tones=%d position=%s"),testMask,route,heard,*player.ToString());
        UE_LOG(LogTemp,Display,TEXT("EGRET %s"),*out);
        FFileHelper::SaveStringToFile(out,*(FPaths::ProjectSavedDir()/TEXT("EgretResult.txt")));
        FPlatformMisc::RequestExit(false);
    }
}
