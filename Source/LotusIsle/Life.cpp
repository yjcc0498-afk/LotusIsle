#include "Isle.h"
#include "Garden.h"
#include "World/IsleWorld.h"
#include "Life/Angling.h"
#include "Life/FishingArt.h"
#include "Scene/Courtyard.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

using namespace Garden;
namespace {
const V Dock(-10,-13.75,0);
FString LifeSlot(bool isTest){
    return FPaths::ProjectSavedDir()/(isTest?TEXT("LifeTest.tmp"):TEXT("GardenV2.txt"));
}
void BuildBoat(Form& f){
    const C hull=ink(0x7c4023),gold=ink(0xf3b965),plank=ink(0xb8743a);
    auto rail=[](double t,double sign){
        return V(sign*.86*sqrt(1.-.98*t*t),t*1.95,.43+.43*pow(t,4));
    };
    for(int i=0;i<22;i++){
        double a=i/11.-1,b=(i+1)/11.-1.;
        V l=rail(a,-1),r=rail(a,1),m=rail(b,-1),n=rail(b,1);
        f.face(l-Z(.135),r-Z(.135),n-Z(.135),m-Z(.135),tint(plank,.87+.07*(i%3)));
        for(double j:{-1.,1.}){
            V p=rail(a,j),q=rail(b,j);
            f.tube(p,q,.069,.069,gold,8);
            f.tube(p-Z(.061),q-Z(.061),.081,.081,hull);
            V c=p*V(.62,1,1)-Z(.69),d=q*V(.62,1,1)-Z(.69);
            f.face(c,d,q,p,hull,1.38);
            f.tube(p-Z(.25),q-Z(.25),.046,.046,ink(0x922315),6);
        }
    }
    for(double t:{-1.,1.}){
        V a=rail(t,-1),b=rail(t,1);
        f.face(a*V(.62,1,1)-Z(.69),b*V(.62,1,1)-Z(.69),b,a,hull);
        f.tube(a,b,.071,.071,gold);
        f.tube(a-Z(.061),b-Z(.061),.078,.078,hull);
        V stem=(a+b)*.5;
        f.tube(stem-Z(.66),stem+Z(.124),.079,.105,ink(0x9b4629),8);
        f.ball(stem+Z(.139),V(.096),gold,9);
    }
    for(int i:{-1,1})f.box(V(0,1.18*i,.45),V(.65,.135,.05),plank);
    f.tube(V(0,-1.64,.41),V(0,-1.64,1.53),.038,.03,hull);
    f.ball(V(0,-1.64,1.31),V(.179,.179,.24),ink(0xff4823),14);
    f.tube(V(0,-1.64,1.5),V(0,-1.64,1.58),.11,.069,gold);
}
}
void AIsleHUD::InitLife(){
    Form vessel;BuildBoat(vessel);skiff=Make();vessel.send(skiff);
    tool=Make();farm=Make();pulse=Make(TEXT("Bloom"));pulse->SetCastShadow(false);
    spray=Make(TEXT("Drizzle"));flakes=Make(TEXT("Snowfall"));
    spray->SetTranslucentSortPriority(5);flakes->SetTranslucentSortPriority(5);
    farm->SetMaterial(0,cover);
    spray->SetCastShadow(false);flakes->SetCastShadow(false);
    haze=NewObject<UExponentialHeightFogComponent>(this);
    haze->SetFogHeightFalloff(.21f);haze->SetFogDensity(0);
    haze->SetFogInscatteringColor(C(.66f,.83f,.94f));haze->RegisterComponent();
    if(!muted) drops=UGameplayStatics::SpawnSound2D(this,sounds[TEXT("Rainfall")],.001f,1,0,nullptr,false,false);
    MakeGarden();
}
void AIsleHUD::SaveLife(){
    if(!lifeTest){SaveJourney();return;}
    if(!FFileHelper::SaveStringToFile(GardenState(),*LifeSlot(true)))Notice(TEXT("生活存档未能写入"));
}
FString AIsleHUD::GardenState() const{
    FString s=FString::Printf(TEXT("%d %d %d %d %d"),fishBag,herbs,bond,rank,harvests);
    for(auto b:beds)s+=FString::Printf(TEXT(" %d %.2f"),b.state,b.growth);
    for(double r:respawn)s+=FString::Printf(TEXT(" %.2f"),r);
    return s;
}
void AIsleHUD::LoadLife(){
    FString s;
    if(lifeTest&&FFileHelper::LoadFileToString(s,*LifeSlot(true)))RestoreGarden(s);
}
void AIsleHUD::RestoreGarden(const FString& s){
    TArray<FString> words;
    if(s.ParseIntoArrayWS(words)!=17)return;
    int i=0;auto num=[&](int high){return FMath::Clamp(FCString::Atoi(*words[i++]),0,high);};
    fishBag=num(9999);herbs=num(9999);bond=num(99);rank=num(3);harvests=num(9999);
    for(auto& b:beds){b.state=num(3);b.growth=FMath::Clamp(FCString::Atod(*words[i++]),0.,20.);}
    for(double& r:respawn)r=FMath::Clamp(FCString::Atod(*words[i++]),0.,35.);
}
void AIsleHUD::CatAction(ECatAction action){
    if(afloat||cast>0||Busy())return;
    PutDown();
    if(action==ECatAction::Eat&&!fishBag){Notice(TEXT("鱼篓空了，去西栈桥按 E 选择钓鱼吧。"));return;}
    if(gap(pet,player)>1.65){Notice(TEXT("等栗子跟上来再试试。"));return;}
    catTime=sleepClock=0;petFrom=pet;
    if(action==ECatAction::Sleep){
        catMode=catMode==action?ECatAction::Follow:action;
        Notice(catMode==action?TEXT("栗子蜷起尾巴，睡着了。"):TEXT("栗子伸了个懒腰。"));return;
    }
    if(action==ECatAction::Nuzzle)nuzzled=true;
    catMode=action;trail.Reset();trail.Add(player);
    direction=atan2(pet.X-player.X,pet.Y-player.Y);
    if(action==ECatAction::Eat){
        --fishBag;bond=FMath::Min(99,bond+3);
        Notice(TEXT("栗子埋头吃鱼，尾尖轻轻摇了摇。    亲密 +3"));
    }else if(action==ECatAction::Stroke){
        bond=FMath::Min(99,bond+1);Notice(TEXT("栗子把脑袋往你的掌心拱了拱。    亲密 +1"));
    }else Notice(TEXT("栗子绕过来蹭了蹭你的衣摆。"));
    Sound(action==ECatAction::Nuzzle?TEXT("Mew"):TEXT("Purr"));
    SaveLife();
}
void AIsleHUD::UpdateCat(double dt){
    catTime+=dt;
    if(afloat){
        pet=player+R(PI*.5-boatDir,.98)+Z(.115);catDir=boatDir;return;
    }
    if(Carrying()){
        // The kitten's pivot is at its paws. Its belly rests about 8 cm
        // higher, between the wrists. Follow the traveller's step and lean.
        const V forward=R(PI*.5-heroHeading);
        const double bob=.007*sin(seconds*2)+(.032+.016*pose.Run)*walkWeight*fabs(sin(step));
        const V goal=player+forward*(.356+.036*pose.Run+.006*walkWeight)+Z(.918+pose.Pelvis+bob);
        pet=FMath::Lerp(petFrom,goal,FMath::SmoothStep(0.,.92,pose.Holding));
        catDir=heroHeading+1.38;return;
    }
    if(Busy()){
        V ahead=R(PI*.5-direction);
        double d=catMode==ECatAction::Eat?1.03:catMode==ECatAction::Stroke?.87:.53;
        V goal=player+ahead*d;
        if(catMode==ECatAction::Nuzzle)goal+=R(-direction,.29*sin(4*catTime));
        pet=floorAt(FMath::Lerp(petFrom,goal,sat(catTime*3)));
        catDir=direction+PI+(catMode==ECatAction::Nuzzle?.85*sin(4*catTime):0);
        if(catTime>1.98){
            catMode=ECatAction::Follow;sleepClock=0;
        }
    }else if(walkWeight>.1||cast>0){
        sleepClock=0;catMode=ECatAction::Follow;nuzzled=false;
    }else if(catMode!=ECatAction::Sleep&&speech.IsEmpty()&&!testing&&!chorus&&flight==0&&!view&&!town.seated&&!town.choosing){
        sleepClock+=dt;
        if(sleepClock>14){catMode=ECatAction::Sleep;catTime=0;}
        else if(!nuzzled&&bond>=3&&sleepClock>5&&sleepClock<5+dt&&gap(pet,player)<1.65)CatAction(ECatAction::Nuzzle);
    }
}
void AIsleHUD::Board(){
    if(cast>0||Busy())return;
    PutDown();
    if(InTown()){
        if(!afloat&&!TownDock()){Notice(TEXT("到木桥北边的东岸渡口，按 E 选择泛舟。"));return;}
        afloat=!afloat;boatPos=River::Launch;boatDir=boatSpeed=direction=paddlePhase=0;
        player=afloat?boatPos+Z(.31):floorAt(River::Dock);
        pet=afloat?player+V(0,.98,.115):floorAt(player+V(.42,.74,0));
        trail.Reset();trail.Add(player);catMode=ECatAction::Follow;sleepClock=0;hint=0;
        town.stillness=town.restOars=0.;town.coasting=town.spirit=false;
        Notice(afloat?TEXT("沿河向北划，石桥前松开方向键。"):TEXT("小舟系回枕溪渡。E 可选择返回听荷屿。"));
        Sound(TEXT("Splash"));return;
    }
    if(afloat){
        player=floorAt(Pier);pet=floorAt(Pier+V(.61,.81,0));boatPos=Dock;boatDir=PI;
        direction=0;afloat=false;Notice(TEXT("小舟系回了西栈桥。"));
    }else{
        if(!onPier&&!AtWestPier()){Notice(TEXT("从栈桥尽头上船。"));return;}
        afloat=true;player=boatPos+Z(.315);direction=boatDir;
        Notice(TEXT("WASD 划船   ·   E 选择垂钓或返航"));
    }
    trail.Reset();trail.Add(player);catMode=ECatAction::Follow;boatSpeed=0;sleepClock=0;Sound(TEXT("Splash"));
}
void AIsleHUD::Sail(V delta,double dt){
    if(InTown()&&town.memory.light==River::ELight::Told&&night&&weather==0&&town.memory.wet){
        if(boatPos.Y<9.)town.coasting=false;
        if(boatPos.Y>=13.&&boatPos.Y<16.&&!town.coasting&&delta.Y>0.&&fabs(River::Bank(boatPos))<2.9){
            town.coasting=true;town.restOars=3.8;boatSpeed=0.;Notice(TEXT("老周收住桨。你听，水底有铃声。"));
        }
        if(delta.Y<0.||fabs(delta.X)>.5)town.restOars=0.;
        if(town.restOars>0.){town.restOars-=dt;delta=V::ZeroVector;}
    }
    // In the narrow channel, a straight upstream stroke follows the bend. Left
    // and right remain manual, and letting go is always enough to drift to rest.
    if(InTown()&&fabs(delta.X)<.01&&fabs(delta.Y)>.99){
        const double ahead=4.*delta.Y;
        delta=(River::At(0.,boatPos.Y+ahead)-boatPos).GetSafeNormal2D();
    }
    double mag=delta.Size2D();
    if(mag>.01){
        double target=atan2(delta.X,delta.Y);
        boatDir+=FMath::Clamp(FMath::FindDeltaAngleRadians(boatDir,target),-3.6*dt,3.6*dt);
        mag*=FMath::Max(0.,cos(boatDir-target));
    }
    boatSpeed=FMath::FInterpTo(boatSpeed,mag,dt,3.);
    if(!InTown()||boatSpeed>.09)paddlePhase+=dt*(1.6+boatSpeed*3.9);
    V v=R(PI*.5-boatDir,dt*boatSpeed*5.5);
    auto waterway=[](V q){
        if(River::Inside(q))return River::Waterway(q);
        if(q.X<-61||q.X>44||fabs(q.Y)>23.5)return false;
        if(q.X<-22){
            if(q.X<WestMoor.X&&q.X>West.X+9&&fabs(q.Y-WestMoor.Y)<2.89)return false;
            return coast(q.X-West.X,q.Y-West.Y)>1.23;
        }
        if(q.X>10&&q.X<20&&fabs(q.Y)<3.29)return false;
        if(fabs(q.X+10)<3.11&&q.Y>-13.54&&q.Y<-5.)return false;
        return FMath::Min(sqrt(sq(q.X/14.)+sq(q.Y/10.)),sqrt(sq((q.X-24)/7.6)+sq((q.Y-1)/7.5)))>1.235;
    };
    if(waterway(boatPos+v))boatPos+=v;
    else if(River::Inside(boatPos)&&waterway(boatPos+V(v.X,0,0)))boatPos.X+=v.X;
    else boatSpeed=0;
    player=boatPos+Z(.31+.039*sin(2.1*seconds));direction=boatDir;
}
void AIsleHUD::Tend(){
    if(afloat||onPier||AtWestPier()||cast>0){Fish();return;}
    if(wild>=0&&respawn[wild]<=0){
        respawn[wild]=34;herbs++;
        Notice(TEXT("采下金盏草  +1    ·    带到东岸药圃栽下吧"));
    }else if(plot>=0){
        FBed& b=beds[plot];
        if(b.state==0){
            if(!herbs){Notice(TEXT("缺少药草，到石阶西侧找金黄色花丛。"));return;}
            herbs--;b.state=1;b.growth=0;Notice(TEXT("种好一株金盏草。再按 E 选择浇水，或等一场细雨。"));
        }else if(b.state==1){b.state=2;Sound(TEXT("Splash"));Notice(TEXT("土壤湿润，药草开始生长。"));}
        else if(b.state==2){Notice(FString::Printf(TEXT("药草生长中   %d%%   ·   雨天生长更快"),int(100*b.growth/20)));return;}
        else{herbs+=3;harvests++;b={};Notice(TEXT("收获金盏草  +3    ·    在药圃按 E 选择修缮庭院"));}
    }else{Notice(TEXT("到金色花丛旁采药，或到西栈桥垂钓。"));return;}
    gathering=.97;Sound(TEXT("Harvest"));MakeGarden();SaveLife();
}
FString AIsleHUD::LifePrompt() const{
    if(cast>0)return {};
    double aim=0.;
    if(InField())return Angling::CastFrom(player,aim)?TEXT("E  选择钓鱼"):TEXT("");
    if(InTown()&&afloat)return TEXT("E  选择垂钓或返回镇上渡口");
    if(TownDock())return TEXT("E  选择渡船或泛舟，上船后可钓鱼");
    if(afloat&&gap(boatPos,WestMoor)<4.)return TEXT("E  靠岸栖鹭洲");
    if(afloat)return TEXT("E  选择垂钓或返航");
    if(AtWestPier())return TEXT("E  选择渡船、泛舟或钓鱼");
    if(nearby==1&&!(found&1))return {};
    if(onPier)return TEXT("E  选择渡船、泛舟或钓鱼");
    if(wild>=0)return TEXT("E  采集与照料药草");
    if(plot>=0){
        const TCHAR* actions[]={TEXT("种植"),TEXT("浇水"),TEXT("查看长势"),TEXT("采收")};
        return FString::Printf(TEXT("E   %s / 修缮庭院"),actions[beds[plot].state]);
    }
    return {};
}
void AIsleHUD::LifeInput(double dt){
    auto pc=GetOwningPlayerController();
    auto key=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    if(Busy())return;
    if(cast>0.){
        if(key(EKeys::E)||key(EKeys::R)||key(EKeys::LeftMouseButton))Fish();
        return;
    }
    if(key(EKeys::O)&&!afloat&&cast<=0){HoldCat();return;}
    if(key(EKeys::R))PutDown();
    if(InField()){
        if(key(EKeys::R)){Fish();return;}
        if(cast>0)return;
        if(key(EKeys::G))CatAction(ECatAction::Stroke);
        if(key(EKeys::H))CatAction(ECatAction::Eat);
        if(key(EKeys::J))CatAction(ECatAction::Sleep);
        return;
    }
    if(key(EKeys::R)){Tend();return;}
    if(cast>0)return;
    if(key(EKeys::B)){Board();return;}
    if(afloat){
        if(key(EKeys::E)){
            if(gap(boatPos,WestMoor)<4.){westbound=true;FinishFerry();}
            else OpenActions();
        }
        return;
    }
    if(key(EKeys::G))CatAction(ECatAction::Stroke);
    if(key(EKeys::H))CatAction(ECatAction::Eat);
    if(key(EKeys::J))CatAction(ECatAction::Sleep);
    if(key(EKeys::U)){
        if(plot<0)Notice(TEXT("到东岸药圃旁修缮庭院。"));
        else if(rank>=3)Notice(TEXT("花架、篱笆与风灯都已修好。"));
        else if(herbs<rank+2)Notice(FString::Printf(TEXT("本次修缮需 %d 株药草"),rank+2));
        else{herbs-=rank+2;++rank;Sound(TEXT("Home"));MakeGarden();SaveLife();
            Notice(rank==1?TEXT("修好了庭院的竹篱。"):rank==2?TEXT("花架上绽开一串串紫藤。"):TEXT("药圃的两盏风灯亮了。"));}
    }
}
void AIsleHUD::UpdateLife(double dt){
    onPier=!afloat&&player.Y<-8.75&&fabs(player.X+10)<1.32;
    plot=wild=-1;
    double shortest=1.64;bool changed=false;
    for(int i=0;i<6;i++){
        if(respawn[i]>0){respawn[i]-=dt;if(respawn[i]<=0){respawn[i]=0;changed=true;}}
        if(!afloat&&gap(player,Herbs[i])<shortest&&respawn[i]==0){
            shortest=gap(player,Herbs[i]);wild=i;
        }
    }
    shortest=1.87;
    for(int i=0;i<3;i++){
        FBed& b=beds[i];
        if(b.state==1&&rain>.5){b.state=2;changed=true;}
        if(b.state==2){
            double old=b.growth;b.growth+=dt*(1+rain*1.3+.17*rank);
            if(int(old)!=int(b.growth))changed=true;
            if(b.growth>=20){b.state=3;changed=true;Notice(TEXT("东岸的金盏草开花了，去收获吧。"));}
        }
        if(!afloat&&gap(player,bed(i))<shortest){shortest=gap(player,bed(i));plot=i;}
    }
    if(changed){MakeGarden();SaveLife();}
    UpdateFishing(dt);
    UpdateCat(dt);
}

void AIsleHUD::MakeGarden(){
    Form timber,greenery,ground,stone,paper;
    for(int i=0;i<6;i++)if(respawn[i]<=0){
        V p=floorAt(Herbs[i]);
        for(int j=0;j<6;j++)Flower(greenery,p+R(j*2.4,.27),.53+.19*sin(j*5),ink(0xffa723));
        Flower(greenery,p,.82,ink(0xffc731));
    }
    C wood=ink(0x994923),bamboo=ink(0xd09742);
    for(int i=0;i<3;i++){
        V p=floorAt(bed(i));
        ground.box(p,V(.78,.84,.106),ink(beds[i].state>=2?0x552c23:0x8c4e2e));
        for(int row=-2;row<=2;row++){
            const V a=p+V(-.71,row*.29,.107);
            ground.tube(a,a+V(1.42,0,0),.026,.026,ink(beds[i].state>=2?0x463026:0x91654a),7);
        }
        for(int j:{-1,1}){
            timber.box(p+V(j*.8,0,.063),V(.052,.92,.144),wood);
            timber.box(p+V(0,j*.865,.064),V(.84,.05,.142),wood);
            for(int k:{-1,1}){
                V corner=p+V(j*.8,k*.86,0);
                timber.tube(corner-Z(.06),corner+Z(.31),.055,.049,bamboo);
                timber.tube(corner+Z(.19),corner+Z(.213),.060,.060,ink(0x967239),8);
            }
        }
        for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){
            V a=p+V(j*.47,k*.48,.103);
            if(beds[i].state==3)Flower(greenery,a,.69+.09*sin(j*2+k),ink(0xffaa1f));
            else if(beds[i].state>0){
                double h=.145+beds[i].growth*.021;
                for(int l=0;l<5;l++){
                    V d=R(l*2.4,h*.59),r=R(l*2.4+1.57,h*.25);
                    greenery.face(a,a+d*.53-r+Z(h*.7),a+d+Z(h),a+d*.53+r+Z(h*.7),ink(0x519a43),1.37);
                }
            }else ground.box(a,V(.070,.047,.022),ink(0x633622),j*.31+k*.62);
        }
    }
    BuildRepairs(timber,greenery,stone,paper,rank);
    farm->SetMaterial(0,cover);farm->SetMaterial(1,foliage);
    farm->SetMaterial(2,Surface(TEXT("Clay")));farm->SetMaterial(3,Surface(TEXT("Stone")));
    farm->SetMaterial(4,lanternWash);
    GardenSection(timber,farm,0,2.37);GardenSection(greenery,farm,1,.7);
    GardenSection(ground,farm,2,3.45);GardenSection(stone,farm,3,2.1);GardenSection(paper,farm,4,.5);
}
void AIsleHUD::PaintLife(){
    Form tools,marks;
    V forward=R(PI*.5-direction),right=R(-direction);
    skiff->SetWorldLocationAndRotation(World(boatPos+Z(.039*sin(seconds*2.1))),FRotator(.93*sin(seconds*1.6),FMath::RadiansToDegrees(boatDir),1.76*sin(seconds*1.91)));
    auto hand=[&](FName bone){
        V w=hero->GetSocketLocation(bone);return V(w.Y,w.X,w.Z)*.01;
    };
    if(cast>0){
        Angling::Tackle(tools,hand("handL"),player,direction,seconds,cast,bite,hook,angling);
    }else if(afloat){
        V start=hand("handR"),grip=hand("handL");
        V end=boatPos+right*1.33+forward*(.94*sin(paddlePhase))+Z(InTown()&&boatSpeed<=.09?.63:.186+.31*cos(paddlePhase));
        tools.tube(start-right*.12,grip,.039,.042,ink(0xb86632));
        tools.tube(grip,end,.043,.055,ink(0xb35b27));
        tools.tube(grip,grip+(end-grip)*.115,.052,.05,ink(0xf1c361));
        V u=(end-grip).GetSafeNormal();
        for(int i=-3;i<=3;i++){
            V blade=forward*(i*.041);
            tools.tube(end-u*.23+blade*.29,end+u*.23+blade,.027,.026,i%2?ink(0xa95c25):ink(0xc77838));
        }
    }
    if(catMode==ECatAction::Eat){
        V p=pet+(player-pet).GetSafeNormal2D()*.52;
        tools.tube(p,p+Z(.096),.14,.19,ink(0x88b9c4),14);
        tools.ball(p+Z(.107),V(.14,.064,.04),ink(0xff9c75),10);
    }
    if(Busy()){
        V p=pet+Z(1.+.21*catTime);
        for(double j:{-1.,1.}){
            marks.ball(p+right*(j*.062),V(.076),ink(0xff3451),10);
            marks.tube(p+right*(j*.059),p-Z(.144),.069,.006,ink(0xff3451));
        }
    }
    if(rank>=3&&twilight>.02)for(int sign:{-1,1}){
        const V p(23.9+3.17*sign,-1.73,2.69);
        const C glow=tint(ink(0xffaf61),.45+.55*twilight);
        marks.face(p+V(-.045,0,0),p+V(.045,0,0),p+Z(.14),p+V(-.025,0,.08),glow);
        marks.face(p+V(0,-.045,0),p+V(0,.045,0),p+Z(.14),p+V(0,-.025,.08),glow);
    }
    for(int i=0;i<6;i++)if(respawn[i]<=0){
        V p=floorAt(Herbs[i])+Z(1.1+.081*cos(i+seconds*2));
        for(int j=0;j<4;j++)marks.tube(p,p+Z(.151*cos(j*PI*.5))+V(.122*sin(j*PI*.5),0,0),.037,.001,ink(0xffd652),4);
    }
    auto upload=[](Form& f,Mesh* m){
        m->SetVisibility(!f.points.IsEmpty());
        // Connectivity changes when the fishing rod, a bowl or petals appear.
        if(!f.points.IsEmpty())f.send(m);
    };
    upload(tools,tool);upload(marks,pulse);
}
void AIsleHUD::Weather(double dt){
    auto blend=[&](double& val,int idx){val=FMath::FInterpTo(val,weather==idx?1.:0.,dt,2.15);};
    const bool highland=Isles::Locate(focus)==Isles::ERegion::Frost;
    if(highland){
        rain=FMath::FInterpTo(rain,0.,dt,3.);
        snow=FMath::FInterpTo(snow,weather==1?1.:.72,dt,3.);
    }else{blend(rain,1);blend(snow,4);}
    blend(mist,2);blend(dusk,3);
    if(IsValid(drops))drops->SetVolumeMultiplier(.001+.51*rain);
    double veil=(InField()?.235:.442)*mist+.136*rain+.19*snow+.06*dusk+.038;
    double distance=V::Distance(eye->GetActorLocation(),World(focus));
    haze->SetStartDistance(FMath::Max(0.,distance-610));
    haze->SetFogDensity(.34*veil);
    haze->SetFogMaxOpacity(veil);
    haze->SetFogInscatteringColor(C(.65f,.81f,.94f));
    double lamp=FMath::Max(twilight,dusk*.6);
    sun->SetWorldRotation(FRotator(-41+25*dusk,-54-70*dusk,0));
    rim->SetIntensity(1.06*(1-.88*twilight-.51*rain-.35*dusk));
    sun->SetIntensity((4.06-3.83*twilight)*(1-.61*rain-.41*mist-.27*snow));
    C day=FMath::Lerp(C(1,.899f,.72f),C(1,.418f,.16f),float(dusk));
    sun->SetLightColor(FMath::Lerp(day,C(.26f,.53f,1),float(sat(twilight+rain*.43+snow*.19))));
    for(auto l:lights){
        bool riverside=l->GetComponentLocation().Y>6400.;
        l->SetIntensity(riverside?float(29*lamp+5*rain+3*snow):float(4400*lamp+790*rain+650*snow));
    }
    for(auto m:seasonMats)if(m)m->SetVectorParameterValue(TEXT("Season"),C(snow,rain,dusk));
    if(water)water->SetVectorParameterValue(TEXT("BoatLoc"),C(boatPos.X,boatPos.Y,boatSpeed));
    auto& pp=eye->GetCameraComponent()->PostProcessSettings;
    pp.bOverride_ColorGain=pp.bOverride_ColorSaturation=true;
    pp.ColorGain=FVector4(1.02-.52*twilight+.11*dusk-.13*rain,1.025-.41*twilight-.13*dusk,1.055-.22*twilight-.22*dusk+.12*snow,1);
    pp.ColorSaturation=FVector4(1,1,1,.89-.24*mist-.19*snow);
    // Particle positions come from a repeatable distribution in world space.
    bool wet=rain>.05,wintry=snow>.05;
    spray->SetVisibility(wet);flakes->SetVisibility(wintry);
    if(!wet&&!wintry)return;
    for(int pass=0;pass<2;pass++){
        if((pass==0&&!wet)||(pass==1&&!wintry))continue;
        Form f;FRandomStream rng(387+pass);
        V axis=R(-FMath::DegreesToRadians(angle));
        for(int i=0;i<(pass?1960:3850);i++){
            double speed=pass?1.3:12.,t=seconds*speed;
            double h=17-fmod(rng.FRand()*17+t,17.);
            double drift=pass?.54*sin(t*.88+i):-.136*h;
            V p(rng.FRand()*72-(focus.X<-25?79:28)+drift,rng.FRand()*46-24,h);
            if(Isles::Wild(Isles::Locate(focus))){p.X+=focus.X-8.;p.Y+=focus.Y;p.Z+=1.47;}
            else if(River::Inside(focus)){p.X+=River::Origin-8.;p.Y=p.Y*1.38+focus.Y;}
            if(River::Inside(focus)&&River::Rooms::Inside(p))continue;
            double r=pass?snow*(.039+.051*rng.FRand()):.017*rain;
            V d=pass?Z(r):V(-.089,0,.32)*rain;
            C c=pass?ink(0xfffcfb):ink(0xc8deea);
            f.face(p-axis*r,p-d,p+axis*r,p+d,c);
        }
        f.send(pass?flakes:spray,true);
    }
}

#include "InputKeyEventArgs.h"
#include "Engine/GameViewportClient.h"

// This QA mode injects local controller events only inside a -LifeTest session.
// Use separate save data, and place the traveller beside each activity between checks.
void AIsleHUD::RunLifeTest(){
    static bool fishing=false,reelHeld=false;
    static int fishingFrames=0;
    if(!fishing)++frame;
    auto event=[&](FKey k,bool pressed){
        FInputKeyEventArgs args(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),k,
            pressed?IE_Pressed:IE_Released,pressed?1.f:0.f,false,FPlatformTime::Cycles64());
        GetOwningPlayerController()->InputKey(args);
    };
    auto tap=[&](int at,FKey k){if(frame==at||frame==at+1)event(k,frame==at);};
    auto checkPoint=[&](int bit,bool ok){
        if(ok)testMask|=(1<<bit);
        UE_LOG(LogTemp,Display,TEXT("LIFE check=%d pass=%d position=%s cat=%d fish=%d herbs=%d bed=%d rank=%d sky=%d"),
            bit,int(ok),*player.ToString(),int(catMode),fishBag,herbs,beds[0].state,rank,weather);
    };
    auto snap=[&](const TCHAR* n){
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(FString(n)+TEXT(".png"))),true,false);
    };
    auto place=[&](V q){player=floorAt(q);pet=floorAt(q+V(-.75,.5,0));direction=PI;catDir=2.22;
        trail.Reset();trail.Add(player);catMode=ECatAction::Follow;sleepClock=0;};
    if(fishing){
        ++fishingFrames;
        bool nextHeld=reelHeld;
        if(angling.Phase==Angling::EPhase::Bite)nextHeld=true;
        else if(angling.Phase==Angling::EPhase::Fighting){
            if(angling.Tension<.48)nextHeld=true;
            if(angling.Tension>.68)nextHeld=false;
        }else nextHeld=false;
        if(nextHeld!=reelHeld){event(EKeys::E,nextHeld);reelHeld=nextHeld;}
        // Keep all subsequent life checks at their original route positions.
        // Physical updates continue to drive tension, progress and landing.
        if(cast<=0.||fishingFrames>1200){
            if(reelHeld){event(EKeys::E,false);reelHeld=false;}
            fishing=false;
        }
        return;
    }
    if(frame==100){snap(TEXT("StartV2"));zoom=8.7;}
    if(frame==136){snap(TEXT("Hanfu"));checkPoint(0,hero->JointCount()==22&&folk[1]->JointCount()==22);}
    tap(142,EKeys::G);
    if(frame==172){checkPoint(1,catMode==ECatAction::Stroke&&bond==1);snap(TEXT("Pet"));}
    tap(213,EKeys::H);
    if(frame==246){checkPoint(2,catMode==ECatAction::Eat&&fishBag==0&&bond==4);snap(TEXT("Feed"));}
    tap(280,EKeys::J);
    if(frame==311){checkPoint(3,catMode==ECatAction::Sleep);snap(TEXT("Nap"));}
    if(frame==319)event(EKeys::A,true);
    if(frame==349)event(EKeys::A,false);
    if(frame==352)checkPoint(4,catMode==ECatAction::Follow&&wild==0);
    tap(354,EKeys::R);
    if(frame==370){checkPoint(5,herbs==1);place(Pier);zoom=16;}
    tap(389,EKeys::R);
    if(frame==465){checkPoint(6,cast>=bite&&cast>0);snap(TEXT("Bite"));}
    if(frame==470){fishing=true;fishingFrames=0;event(EKeys::E,true);reelHeld=true;}
    if(frame==471)event(EKeys::E,false);
    tap(479,EKeys::B);
    if(frame==488)event(EKeys::S,true);
    if(frame==518)event(EKeys::S,false);
    if(frame==522){checkPoint(7,fishBag==1&&afloat&&player.Y<-16&&gap(player,pet)<1.25);snap(TEXT("Boating"));}
    tap(534,EKeys::R);tap(542,EKeys::R);
    if(frame==553)checkPoint(8,fishBag==1&&cast==0);
    tap(558,EKeys::B);
    if(frame==564){checkPoint(9,!afloat&&onPier);place(bed(0)+V(0,1.25,0));zoom=17;}
    tap(575,EKeys::R);
    if(frame==586)checkPoint(10,beds[0].state==1&&herbs==0);
    tap(591,EKeys::T);
    if(frame==681){checkPoint(11,rain>.9&&beds[0].state==2);snap(TEXT("Rain"));}
    if(frame==895){checkPoint(12,beds[0].state==3);snap(TEXT("Mature"));}
    tap(898,EKeys::R);tap(910,EKeys::U);
    if(frame==922){
        checkPoint(13,rank==1&&harvests==1&&herbs==1);
        rank=herbs=fishBag=bond=harvests=0;LoadLife();
        checkPoint(14,rank==1&&herbs==1&&fishBag==1&&bond==4&&harvests==1);
        // The first repair was paid for from the harvest. Seed extra materials to exercise tiers 2 and 3.
        herbs=8;
    }
    tap(933,EKeys::U);tap(944,EKeys::U);
    tap(957,EKeys::R);tap(967,EKeys::T);
    if(frame==1034){checkPoint(15,rank==3&&mist>.9);snap(TEXT("Garden"));}
    if(frame==1040){place(V(0,-5.65,0));zoom=38;}
    if(frame==1090)snap(TEXT("Mist"));
    tap(1097,EKeys::T);
    if(frame==1175){checkPoint(16,dusk>.92);snap(TEXT("Sunset"));}
    tap(1179,EKeys::Tab);
    if(frame==1242)snap(TEXT("Lake"));
    tap(1251,EKeys::T);
    if(frame==1320){checkPoint(17,snow>.94&&view);snap(TEXT("Snow"));}
    tap(1328,EKeys::Tab);tap(1331,EKeys::T);
    tap(1337,EKeys::I);tap(1341,EKeys::Right);
    if(frame==1347){checkPoint(18,journal&&bookPage==0);snap(TEXT("Guide"));}
    tap(1351,EKeys::I);
    if(frame==1367){CatAction(ECatAction::Nuzzle);zoom=10;}
    if(frame==1401){checkPoint(19,catMode==ECatAction::Nuzzle);snap(TEXT("Nuzzle"));}
    if(frame==1430){place(bed(1)+V(0,1.2,0));zoom=16;herbs=2;}
    tap(1444,EKeys::R);tap(1456,EKeys::R);
    if(frame==1495){checkPoint(20,beds[1].state==2);snap(TEXT("Courtyard"));}
    if(frame==1502){
        FString result=FString::Printf(TEXT("life_checks=%d/21 mask=%x bones=%d"),FMath::CountBits(uint32(testMask)),testMask,hero->JointCount());
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("LifeResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("%s"),*result);FPlatformMisc::RequestExit(false);
    }
}
