#include "Isle.h"
#include "UI/CanvasTools.h"
#include "Garden.h"
#include "Scene/Courtyard.h"
#include "World/IsleWorld.h"
#include "Life/Angling.h"
#include "World/Scenery.h"
#include "NPC/Households.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "CanvasItem.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"

using namespace Garden;
namespace {
const V Stops[]={Guide,Pier,Pine,Tea,Hall};
const TCHAR* const Names[]={TEXT("与阿棠交谈"),TEXT("拾取水铃"),TEXT("拾取松铃"),TEXT("与紫苏交谈"),TEXT("悬挂风铃")};
}
AIsleMode::AIsleMode(){
    HUDClass=AIsleHUD::StaticClass();
    DefaultPawnClass=nullptr;
}
AIsleHUD::Mesh* AIsleHUD::Make(const TCHAR* name){
    Mesh* m=NewObject<Mesh>(this);
    m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Garden/%s.%s"),name,name)));
    m->RegisterComponent();return m;
}
void AIsleHUD::BeginPlay(){
    Super::BeginPlay();
    SetActorHiddenInGame(false);
    PrimaryActorTick.bCanEverTick=true;
    SetActorTickEnabled(true);
    auto pc=GetOwningPlayerController();
    pc->bAutoManageActiveCameraTarget=false;
    eye=GetWorld()->SpawnActor<ACameraActor>();
    eye->GetCameraComponent()->bConstrainAspectRatio=false;
    eye->GetCameraComponent()->SetFieldOfView(32);
    auto& post=eye->GetCameraComponent()->PostProcessSettings;
    post.bOverride_AutoExposureBias=post.bOverride_VignetteIntensity=post.bOverride_BloomIntensity=true;
    post.AutoExposureBias=0;post.VignetteIntensity=.31f;post.BloomIntensity=.36f;
    pc->SetViewTarget(eye);
    pc->SetInputMode(FInputModeGameOnly());
    canvasFont=NewObject<UFont>(this);
    LoadJade();
    canvasFont->FontCacheType=EFontCacheType::Runtime;
    font=MakeShared<FStandaloneCompositeFont>(TEXT("GardenScript"),FPaths::ProjectContentDir()/TEXT("Fonts/LXGWWenKai-Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    for(const TCHAR* name:{TEXT("Chime"),TEXT("Home"),TEXT("Mew"),TEXT("Call"),TEXT("Lake"),TEXT("Splash"),TEXT("Harvest"),TEXT("Purr"),TEXT("Rainfall"),TEXT("SpringNote"),TEXT("ReedNote"),TEXT("EmberNote"),TEXT("EgretTheme")}){
        sounds.Add(name,LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Garden/%s.%s"),name,name)));
    }
    PrepareChecks();
    muted=testing;
    Sound(TEXT("Lake"));
    sun=NewObject<UDirectionalLightComponent>(this);
    sun->SetWorldRotation(FRotator(-49,46,0));
    sun->SetLightColor(C(1,.872f,.66f));
    sun->DynamicShadowDistanceMovableLight=12200;
    sun->DynamicShadowCascades=4;
    sun->LightSourceAngle=3;
    sun->SetIntensity(4.15f);
    sun->RegisterComponent();
    for(V p:{Hall+Z(5.89),V(2,-3.2,2),V(-6,-5,2),V(6,-5.8,2),V(10,1.65,2),V(18.8,1.64,2),V(23,1,3),V(-10,-9,2),West+V(3.8,2.2,5),West+V(-3.8,2.2,5),West+V(0,1,4.7)}){
        auto l=NewObject<UPointLightComponent>(this);l->SetWorldLocation(World(p));
        l->SetLightColor(C(1,.357f,.072f));l->SetCastShadows(false);l->SetAttenuationRadius(510);
        l->SetIntensity(0);l->RegisterComponent();lights.Add(l);
    }
    rim=NewObject<UDirectionalLightComponent>(this);
    rim->SetWorldRotation(FRotator(-24,-137,0));rim->SetCastShadows(false);
    rim->SetLightColor(C(.55f,.76f,1));rim->SetIntensity(.64f);rim->RegisterComponent();
    Habitat();
    for(int side:{-1,1})for(int row=-3;row<=4;row++){
        auto lamp=NewObject<UPointLightComponent>(this);
        lamp->SetWorldLocation(World(row==4?(side==1?River::At(17.5,25.,4.):River::At(0.,19.8,2.6)):River::At(side*8.3,row*7.+1.,3.54)));
        lamp->SetLightColor(C(1,.51f,.22f));lamp->SetCastShadows(false);lamp->SetAttenuationRadius(830);
        lamp->IntensityUnits=ELightUnits::Candelas;
        lamp->SetIntensity(0);lamp->RegisterComponent();lights.Add(lamp);
    }
    for(int i=0;i<2;i++){
        folk[i]=NewObject<UHanfuRig>(this);folk[i]->Dress(i?TEXT("Zisu34"):TEXT("Tang34"));
        folk[i]->SetWorldLocation(World(floorAt(i?Tea:Guide)));
        folk[i]->SetWorldRotation(FRotator(0,119,0));
    }
    for(int i=0;i<3;i++){
        Form f;
        f.tube(Z(.3),Z(.62),.19,.095,ink(0xffbf4c),14);
        f.ball(Z(.29),V(.061),ink(0xffd481));
        f.tube(Z(.075),Z(.29),.034,.012,ink(0xd52715));
        f.ball(Z(.68),V(.07),ink(0xff663a));
        bells[i]=Make(TEXT("Bloom"));f.send(bells[i]);
    }
    hero=NewObject<UHanfuRig>(this);cat=Make();glints=Make(TEXT("Bloom"));swim=Make();lamps=Make(TEXT("Bloom"));
    glints->SetCastShadow(false);
    player=floorAt(player);pet=floorAt(pet);trail.Add(player);
    InitLife();InitTrails();InitTown();Lake();
    // Slot 0 retains Bloom from Make. The flame shares it, while the broken
    // water highlights need Drizzle's translucent, vertex-coloured emission.
    lamps->SetMaterial(1,lamps->GetMaterial(0));
    lamps->SetMaterial(2,spray->GetMaterial(0));
    lamps->SetCastShadow(false);lamps->SetTranslucentSortPriority(1);
    Animate(0,0);Camera(1);
    if(!testing)InitArchive();
    UE_LOG(LogTemp,Display,TEXT("GARDEN_READY"));
}
void AIsleHUD::Sound(const TCHAR* name){
    if(!muted&&sounds.Contains(name))UGameplayStatics::PlaySound2D(this,sounds[name],.72f);
}
void AIsleHUD::SaveJourney(){
    if(archive.current>0)countryside->bArchiveDirty=true;
}
void AIsleHUD::Say(FString who,FString words){
    speaker=who;speech=words;
    Sound(TEXT("Call"));
}
void AIsleHUD::Notice(FString msg){message=msg;messageTime=3.1f;}
void AIsleHUD::Act(){
    if(!speech.IsEmpty()){speech.Empty();return;}
    if(nearby==0||nearby==3){
        const V d=(nearby==0?Guide:Tea)-player;
        direction=atan2(d.X,d.Y);
    }
    if(nearby==0){
        Say(TEXT("阿棠   ·   守灯人"),done?TEXT("今晚的第一盏灯，留给你和栗子。想去枕溪镇喝茶，就去西栈桥按 E 选择目的地吧。"):
        found==7?TEXT("三枚铃都找齐了！走上正中的长阶，去亭中挂起来吧。"):
        TEXT("风把三枚铃吹散了。西边栈桥、老松背后、东岸紫苏那里，帮我找找吧。按 F，栗子会给你指路。"));
        invited=true;
    }else if(nearby>=1&&nearby<=3){
        int mask=1<<(nearby-1);
        if(found&mask){
            if(nearby==3){
                auto& b=*countryside->Album;
                int before=b.Rumors;
                FString response=Neighbours::Herbalist(b);
                if(before!=b.Rumors){countryside->Commit();Sound(TEXT("Harvest"));}
                Say(TEXT("紫苏   ·   采茶人"),response.IsEmpty()?FString(TEXT("再走一趟红桥吧，桥头的石灯下，能看见锦鲤浮出水面。")):response);
            }
            else Notice(nearby==1?TEXT("水声潺潺，几尾锦鲤正绕着木桩打转。"):TEXT("松间落下细碎的阳光，栗子打了个哈欠。"));
            return;
        }
        invited=true;found|=mask;
        if(nearby==3)Say(TEXT("紫苏   ·   采茶人"),TEXT("这枚花铃挂在枝头，响了一整夜。替我把它带回亭子，等花开时我也去听。"));
        Notice(nearby==1?TEXT("拾得「水铃」"):nearby==2?TEXT("拾得「松铃」"):TEXT("紫苏赠予「花铃」"));
        Sound(TEXT("Chime"));
    }else if(nearby==4){
        if(found!=7){Notice(TEXT("亭柱上还留着三个挂钩，先找齐风铃吧。"));return;}
        if(!done){
            weather=0;done=night=true;Sound(TEXT("Home"));
            Say(TEXT("听荷亭   ·   灯会"),TEXT("水、松、花，三声相和。湖灯顺流而下，今夜的风也有了归处。去西栈桥吧，枕溪镇还有一段旧渡往事。"));
        }else {weather=0;night=!night;Sound(TEXT("Chime"));Notice(night?TEXT("入夜   ·   放灯"):TEXT("天明   ·   听荷"));}
    }else{Notice(TEXT("靠近岛民、风铃或亭子，按 E 互动"));return;}
    SaveJourney();
}
void AIsleHUD::Move(V delta){
    V before=player;
    int n=FMath::Max(1,FMath::CeilToInt(delta.Size()/.075));
    for(int j=0;j<n;j++){
        V d=delta/n;
        auto take=[&](V q){
            V p=floorAt(player+q);
            if(!valid(p)||fabs(p.Z-player.Z)>.4||gap(p,Tea)<.59||gap(p,Guide)<.59)return false;
            if(River::Inside(p))for(const auto& walker:town.people)
                if(gap(p,walker.pos)<.51&&gap(p,walker.pos)<gap(player,walker.pos))return false;
            player=p;return true;
        };
        if(!take(d)){take(V(d.X,0,0));take(V(0,d.Y,0));}
        if(!Carrying()&&(!trail.Num()||gap(player,trail.Last())>.085))trail.Add(player);
    }
    double dist=gap(player,before);step+=dist*(4.69-.97*pose.Run);
    if(dist>.001)direction=atan2(player.X-before.X,player.Y-before.Y);
}
void AIsleHUD::Animate(double stride,double trot){
    Form g,fish,spark;
    double bow=Busy()?sat(catTime*2.)*sat((1.96-catTime)*3):
        Carrying()?.58*sin(sat(catTime*1.78)*PI):.48*pose.Reach;
    const bool bridge=(player.X>11.5&&player.X<18.5&&fabs(player.Y)<1.32)||
        (InTown()&&fabs(River::Bank(player))<5.3);
    hero->Pose(seconds,step,walkWeight,bow,cast>0||afloat,afloat?boatSpeed*sin(paddlePhase):0.,
        town.seated?.91+.17*sin(seconds*1.82):0.,town.seated,bridge&&!afloat&&!Busy()&&cast<=0&&!Carrying()&&countryside->Album->Wardrobe==0,&pose);
    for(int i=0;i<2;i++){
        V at=i?Tea:Guide;
        double greet=gap(at,player)<3.8?.41+.23*sin(seconds*3.2):.13+.11*cos(seconds*1.7+i);
        folk[i]->Pose(seconds+i*1.94,0,0,i==1?.08*sq(sin(seconds*.96)):0.,false,0,greet);
        double look=gap(at,player)<3.8?FMath::RadiansToDegrees(atan2(player.X-at.X,player.Y-at.Y))-90:113.;
        folk[i]->SetWorldRotation(FRotator(0,look,0));
    }
    Kitten(g,seconds,Carrying()?0.:trot,catMode==ECatAction::Sleep?sat(catTime*2.1):0.,
        catMode==ECatAction::Stroke||catMode==ECatAction::Nuzzle?bow:0.,catMode==ECatAction::Eat?bow:0.);
    g.send(cat,true);
    hero->SetWorldLocationAndRotation(World(player+Z(.007*sin(seconds*2)+(.032+.016*pose.Run)*fabs(stride)-.091*bow+pose.Pelvis-(town.seated?.342:0.))),FRotator(0,FMath::RadiansToDegrees(heroHeading)-90,0));
    cat->SetWorldLocationAndRotation(World(pet+Z(Carrying()?0.:.027*fabs(trot))),FRotator(0,FMath::RadiansToDegrees(catDir),Carrying()?-9.*pose.Holding:0.));
    if(afloat||cast>0)hero->RefreshBoneTransforms();
    PaintLife();
    if(!InTown()&&!River::Inside(focus)&&(town.memory.cloth==River::ECloth::Knot||town.memory.umbrella==1))PaintTown();
    for(int i=0;i<3;i++){
        bool visible=done||(!(found&(1<<i))&&i!=2);
        bells[i]->SetVisibility(visible);
        V p=done?Hall+V(i-1,-1.89,5.5):floorAt(Stops[i+1])+Z(.49);
        bells[i]->SetWorldLocation(World(p+Z(.115*sin(seconds*2+i))));
    }
    for(int i=0;i<19;i++){
        const V p=Angling::School(i,seconds,player,disturbance,rain);
        V d=(Angling::School(i,seconds+.037,player,disturbance,rain)-p).GetSafeNormal2D();
        // Koi bend from the mid-body; the tip lags behind the spine.
        V lateral(-d.Y,d.X,0);
        double beat=seconds*4.9+i*2.82;
        auto spine=[&](double r){
            return p+d*(.44-r*1.08)+lateral*(.21*r*r*sin(beat-r*3.13));
        };
        const double widths[]={.021,.088,.128,.146,.147,.131,.106,.066,.033,.044,.101,.151};
        int start=fish.points.Num();
        for(int j=0;j<12;j++){
            double r=j/11.;double w=widths[j];
            for(int k=0;k<12;k++){
                double u=k*PI/6;
                V n=lateral*cos(u)+Z(.81*sin(u));
                bool mark=cos(j*2.4+i)+sin(u*1.9+i)>.04;
                C tone=ink(mark?(i%4?0xf44a18:0xe7a927):(i%4==2?0x33394a:0xfff3cd));
                if(j>8)tone=ink(0xffd2a3);
                double fan=j<9?.97:.15;
                V pos=spine(r)+lateral*(w*cos(u))+Z(w*fan*sin(u));
                fish.vert(pos,n,tint(tone,.87+.16*sin(u)));
                if(j){
                    int a0=start+(j-1)*12+k,b0=start+(j-1)*12+(k+1)%12;
                    fish.tri(a0,a0+12,b0);fish.tri(b0,a0+12,b0+12);
                }
            }
        }
        for(int sign:{-1,1}){
            V side=lateral*sign;
            fish.ball(spine(.145)+side*.089+Z(.066),V(.021),ink(0x19151a),6);
            V at=spine(.28)+side*.097;
            fish.face(at,at+side*.155-d*.056,at+side*.159-d*.164,at-d*.144,ink(0xffc6a2));
        }
    }
    fish.send(swim,true);
    for(int i=0;i<148;i++){
        double t=seconds*.53+i*6.13;
        V p(8+21*sin(i*23.15)+.8*cos(t),9*cos(i*42.1)+sin(t),1.5+3.4*sq(sin(i*3.68))+.71*cos(t));
        spark.ball(p,V(.011+.032*sq(cos(t))),ink(i%3?0xffdb6b:0xfffedd),4);
    }
    spark.send(glints,true);
    const bool floatingLights=done&&twilight>.025&&weather==0;
    lamps->SetVisibility(floatingLights);
    if(floatingLights){
        Form petals,flame,ripples;
        const V viewPos=eye->GetActorLocation();
        const V camera(viewPos.Y*.01,viewPos.X*.01,0);
        const V bob=player+R(PI*.5-direction,3.66)+R(-direction,.76);
        for(int i=0;i<LotusCount;i++){
            const V p=FloatingLanternPosition(i,seconds);
            // Keep the hull and fighting fish clear without changing navigation.
            const double boatClear=FMath::SmoothStep(2.45,3.52,gap(p,boatPos));
            const double lineClear=cast>0?FMath::SmoothStep(3.05,4.15,gap(p,bob)):1.;
            const double brightness=twilight*FMath::Min(boatClear,lineClear);
            if(brightness<.02)continue;
            FloatingLantern(petals,flame,ripples,p,(camera-p).GetSafeNormal2D(),i,seconds,brightness);
        }
        auto update=[&](const Form& data,int slot){
            const FProcMeshSection* section=lamps->GetProcMeshSection(slot);
            if(section&&!data.points.IsEmpty()&&section->ProcVertexBuffer.Num()==data.points.Num())
                lamps->UpdateMeshSection(slot,data.points,data.normals,{},data.colors,{});
            else GardenSection(data,lamps,slot);
        };
        update(petals,0);update(flame,1);update(ripples,2);
    }
}
void AIsleHUD::Tick(float dt){
    Super::Tick(dt);if(!eye)return;
    auto pc=GetOwningPlayerController();
    auto tap=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    auto hold=[&](FKey k){return int(pc->IsInputKeyDown(k));};
    dt=FMath::Min(dt,.06f);
    if(testing)dt=1.f/30.f;
    if(testing)RunChecks();
    if(ArchiveInput())return;
    if(crossingTime>0){TravelUpdate(dt);return;}
    const bool riverLock=town.crossing>0||town.choosing||town.seated;
    const bool locked=ferry>0||flight>0||chorus||riverLock;
    if(!locked&&AuxiliaryInput())return;
    if(!locked&&TravelInput(dt))return;
    if(!locked&&tap(EKeys::Escape)){
        if(journal){journal=false;BookPointer(false);return;}
        if(cast>0){CancelFishing();Notice(TEXT("收起钓竿。"));return;}
        if(view){view=photo=false;angle=0;}
        else if(!speech.IsEmpty())speech.Empty();
        else {PauseArchive();return;}
    }
    if(!locked&&tap(EKeys::I)&&!view&&!Busy()&&speech.IsEmpty()&&cast<=0){
        journal=!journal;BookPointer(journal);if(journal){bookPage=4;riverPage=false;chartAt=int(countryside->Area);}
    }
    if(journal){
        if(tap(EKeys::Left)||tap(EKeys::Right)){
            bookPage=(bookPage+(tap(EKeys::Left)?4:1))%5;riverPage=bookPage==1;
        }
        if(bookPage==2&&(tap(EKeys::Up)||tap(EKeys::Down)))chartAt=(chartAt+(tap(EKeys::Up)?8:1))%9;
        return;
    }
    seconds+=dt;messageTime-=dt;hint-=dt;
    if(!ferry&&!flight&&!chorus)TownTick(dt);
    if(!InTown()&&!InField()&&!riverLock&&!town.crossing&&(locked||(!view&&speech.IsEmpty()&&cast<=0&&!Busy())))IslandInput(dt);
    bool blocked=locked||ferry>0||flight>0||chorus||town.crossing>0;
    if((!blocked||town.seated)&&tap(EKeys::T)){
        if(InField()){
            weather=weather==1?0:1;
            town.memory.Rain(weather==1,Neighbours::Resting(*countryside->Album));SaveTown();
            Notice(countryside->Area==Isles::ERegion::Frost?(weather==1?TEXT("山间飘起细雪。"):TEXT("雪停了。")):
                   weather==1?TEXT("雨落山林，溪水渐满。"):TEXT("雨收了，草间还留着水珠。"));
            FieldWeather();
        }else if(InTown()){
            weather=weather==1?0:1;
            TownWeather();hint=0;
            if(weather==1){town.spirit=false;town.stillness=0.;}
            Notice(weather==1?(town.memory.cloth==River::ECloth::InRain?TEXT("雨落枕溪  ·  木桥那头响起了竹竿声。"):TEXT("雨落枕溪   ·   柳梢沾满水珠。")):
                night?TEXT("雨歇了。河面上有什么在发亮。"):TEXT("雨收云开  ·  Y 可等到入夜。"));
        }else{weather=(weather+1)%5;if(weather==3||weather==2)night=false;}
    }
    if(!blocked){
    if(tap(EKeys::P)&&speech.IsEmpty()&&cast<=0){
        if(!photo)Preset(InField()||InsideShop()||(afloat&&countryside->Visitor.IsLit())?0:InTown()?(afloat?9:8):WestSide()?6:1);else {view=photo=false;angle=0;}
    }
    if(tap(EKeys::Tab)&&speech.IsEmpty()&&cast<=0){view=!view;photo=false;angle=0;}
    if(!photo&&savedPhoto){
        savedPhoto=false;
        if(InTown()&&town.memory.light==River::ELight::Photo)Notice(afloat?TEXT("已拍下旧渡，按 E 选择靠岸返航，次日给老周看相片。"):TEXT("旧渡留影  ·  次日给老周看看。"));
        else if(InTown()&&town.spirit&&town.memory.light==River::ELight::Seen)Notice(TEXT("相片已存。再按 P、9 拍下灵兽和三盏灯吧。"));
        else Notice(TEXT("相片已存入 Saved / Photos"));
    }
    if(photo)PhotoInput(dt);
    if(!view&&(tap(EKeys::MouseScrollUp)||tap(EKeys::Equals)))zoom=FMath::Max(7.,zoom-2);
    if(!view&&(tap(EKeys::MouseScrollDown)||tap(EKeys::Hyphen)))zoom=FMath::Min(45.,zoom+2);
    if(hold(EKeys::Q)||hold(EKeys::C))angle+=(hold(EKeys::C)-hold(EKeys::Q))*dt*64.;
    if(!photo&&tap(EKeys::Home))angle=0;
    }
    V prev=player;
    const bool wasCasting=cast>0.;
    if(walkTest)CheckRoute();
    if(!blocked&&!view&&!(walkTest||studioTest||occlusionTest)){
        if(speech.IsEmpty()){
            double a=-FMath::DegreesToRadians(angle);
            V v=R(a)*(hold(EKeys::D)-hold(EKeys::A))+R(a+PI/2)*(hold(EKeys::W)-hold(EKeys::S));
            bool wasAfloat=afloat;
            LifeInput(dt);
            if(!Busy()&&cast<=0&&wasAfloat==afloat){
                if(afloat)Sail(v.GetSafeNormal(),dt);
                else Move(v.GetSafeNormal()*(hold(EKeys::LeftShift)?5.4:3.15)*dt);
            }
            if(tap(EKeys::F)&&cast<=0&&!Busy()){
                if(catMode==ECatAction::Sleep)catMode=ECatAction::Follow;
                sleepClock=0;hint=7;guideActive=true;guideRegion=-1;guideReplan=0.;
                Sound(TEXT("Mew"));Notice(MissionText());
            }
        }
        if(!afloat&&!Busy()&&cast<=0&&!wasCasting&&(tap(EKeys::E)||tap(EKeys::SpaceBar))){
            if(!speech.IsEmpty())speech.Empty();
            else if(ContextAction()){}
            else if(InField()){PutDown();FieldAction();}
            else if(InTown()){PutDown();TownAct();}
            else if(WestSide()&&!AtWestPier())WestInteract();
            else if(!WestSide())Act();
        }
    }
    nearby=-1;double closest=2.13;
    for(int i=0;i<5;i++){
        double d=gap(player,Stops[i]);
        if(d<closest&&fabs(player.Z-height(Stops[i]))<1.35){nearby=i;closest=d;}
    }
    V old=pet;
    double travel=dt*6.4;
    while(!afloat&&!Busy()&&!Carrying()&&trail.Num()&&travel>0){
        if(trail.Num()<13&&gap(player,pet)<1.13)break;
        V diff=trail[0]-pet;double d=diff.Size2D();
        if(d<=travel){pet=trail[0];trail.RemoveAt(0);travel-=d;}
        else{pet=floorAt(pet+diff*(travel/d));travel=0;}
    }
    const double turn=FMath::FindDeltaAngleRadians(heroHeading,direction);
    const bool planted=!afloat&&cast<=0&&!town.seated&&!flight&&!chorus;
    if(!planted)heroHeading=direction;
    else heroHeading+=FMath::Clamp(turn*(1.-exp(-dt*18.)),-11.*dt,11.*dt);
    if(gathering>0.)gathering=FMath::Max(0.,gathering-dt);
    const bool looking=!Busy()&&!Carrying()&&walkWeight<.05&&gap(player,pet)<1.52
        &&(R(PI*.5-heroHeading)|(pet-player).GetSafeNormal2D())>.35;
    pose.Advance(dt,step,walkWeight,player,heroHeading,turn,planted,hold(EKeys::LeftShift)>0,
        Carrying(),planted&&looking,sin(gathering*PI)*(1.-walkWeight));
    UpdateLife(dt);
    if(!Busy()&&!Carrying()&&!afloat&&gap(old,pet)>.002){catDir=atan2(pet.X-old.X,pet.Y-old.Y);catstep+=gap(old,pet)*9;}
    if(!Busy()&&!Carrying()&&!afloat&&(guideActive||hint>0||guideRegion>=0)&&gap(old,pet)<.003){
        V dest=GuideTo();
        catDir=atan2(dest.X-pet.X,dest.Y-pet.Y);
    }
    walkWeight=FMath::FInterpTo(walkWeight,gap(player,prev)>.001&&!afloat?1.:0.,double(dt),13.);
    const double noise=afloat?boatSpeed:(hold(EKeys::LeftShift)?.93:.56)*walkWeight;
    disturbance=FMath::FInterpTo(disturbance,noise,double(dt),noise>disturbance?8.:1.83);
    animTime+=dt;
    if(animTime>=.033f){
        Animate(!afloat&&gap(player,prev)>.001?sin(step):0,!Busy()&&!afloat&&gap(old,pet)>.001?sin(catstep):0);animTime=0;
    }
    twilight=FMath::FInterpTo(twilight,night?1.:0.,double(dt),1.6);
    Camera(dt);Weather(dt);IslandAnimation();
    FieldTick(dt,gap(player,prev)>.001);
    UpdateGuide(dt);
}
void AIsleHUD::CheckRoute(){
    ++frame;
    auto shot=[](FString name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(name+TEXT(".png"))),true,false);};
    if(frame==420)shot(TEXT("Pines"));
    if(frame==85)shot(TEXT("Arrival"));
    if(frame==88){player=floorAt(Guide+V(-1.63,-.36,0));pet=floorAt(player+V(-.64,-.15,0));trail.Reset();trail.Add(player);}
    if(frame==91)Act();
    if(frame==125)shot(TEXT("Dialogue"));
    if(frame==127){speech.Empty();view=true;}
    if(frame==148)shot(TEXT("Panorama"));
    if(frame==154)view=false;
    if(frame==330)zoom=17;
    if(frame==432)zoom=33;
    if(frame<157)return;
    struct Target{V p;int id;};
    const Target waypoints[]={
        {{1.5,-5,0},0},{{-1,-4,0},-1},{{-10,-4,0},-1},{Pier,1},
        {{-10,-4,0},-1},{{-7,-3,0},-1},{Pine,2},{{-7,-3,0},-1},
        {{0,-4,0},-1},{{9,-3,0},-1},{{10.9,0,0},-1},{{19.2,0,0},-1},{{21.2,.76,0},3},
        {{19.2,0,0},-1},{{10.9,0,0},-1},{{9,-3,0},-1},{{0,-3.5,0},-1},{Hall,4}};
    if(route<UE_ARRAY_COUNT(waypoints)){
        Target q=waypoints[route];
        if(gap(player,q.p)>.147)Move((q.p-player).GetSafeNormal2D()*.14);
        else{
            UE_LOG(LogTemp,Display,TEXT("ROUTE %d actual=%d expected=%d pet=%.2f"),route,nearby,q.id,gap(player,pet));
            if(q.id>=0){Act();speech.Empty();}
            route++;
        }
        if(frame==655)shot(TEXT("Bridge"));
        if(frame%160==0)UE_LOG(LogTemp,Display,TEXT("Walking %s"),*player.ToString());
        if(frame>1520){shot(TEXT("Blocked"));route=99;}
    }else{
        route++;
        if(route==19||route==100)view=true;
        if(route==92)shot(TEXT("Lanterns"));
        if(route==98||route>107){
            UE_LOG(LogTemp,Display,TEXT("ROUTE_END found=%d done=%d"),found,int(done));
            FFileHelper::SaveStringToFile(FString::Printf(TEXT("bells=%d complete=%d audio=%d"),found,int(done),sounds.Num()),*(FPaths::ProjectSavedDir()/TEXT("WalkResult.txt")));
            FPlatformMisc::RequestExit(false);
        }
    }
}
void AIsleHUD::DrawHUD(){
    Super::DrawHUD();
    // The filmed test uses the same cameras as gameplay with controls suppressed.
    if(westTest&&FParse::Param(FCommandLine::Get(),TEXT("EgretFilm")))return;
    if(!Canvas||!eye)return;
    float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1440.f,H/810.f);
    W/=S;H/=S;
    if(menu){DrawArchive(W,H,S);return;}
    C paper=ink(0xfff6d6),gold=ink(0xffc56a),deep(.008f,.031f,.037f,.84f);
    // A sparse foreground layer stays readable in distant view and drifts with the wind.
    if((snow>.02||rain>.02)&&!(InsideShop()&&(!view||River::Rooms::Inside(focus)))){
        FRandomStream dropsRng(38712);
        for(int i=0;i<235;i++){
            double u=dropsRng.FRand(),v=dropsRng.FRand(),near=dropsRng.FRand();
            if(snow>.02){
                double x=fmod(W*(1+u)+sin(i+seconds*.94)*19+seconds*12,W);
                double y=fmod(H*v+seconds*(31+42*near),H);
                double r=(.65+near*1.69)*S;
                DrawLine(x*S-r*.55,y*S,x*S+r*.55,y*S,C(.9f,.96f,1,snow*(.32+near*.62)),1.5*r);
            }
            if(rain>.02){
                double x=fmod(W*u+seconds*97,W),y=fmod(H*v+seconds*(690+near*316),H);
                double h=9+near*26;
                DrawLine(x*S,y*S,(x+h*.132)*S,(y+h)*S,C(.67f,.84f,1,rain*(.12+near*.21)),S*(.57+near*.64));
            }
        }
    }
    if(view&&(!photo||cameraHelp<=0))return;
    auto text=[&](FString txt,double x,double y,int size,C hue,bool center=false){
        FSlateFontInfo info(font,FMath::Max(9,FMath::RoundToInt(size*S*.77)));
        FCanvasTextItem item(FVector2D(x*S,y*S),FText::FromString(txt),info,hue);
        item.Font=canvasFont;item.bCentreX=center;item.EnableShadow(C(.003f,.011f,.014f,.84f),FVector2D(S,S*1.7));
        Canvas->DrawItem(item);
    };
    FIsleCanvas ui{*this,*Canvas,font,canvasFont,S};
    auto panel=[&](double x,double y,double w,double h,C color){
        if(h>=35&&h<=52){ui.Art("Toast",x,y,w,h);return;}
        for(int i=0;i<6;i++)DrawRect(color,(x+6-i)*S,(y+i)*S,(w-12+i*2)*S,S);
        DrawRect(color,x*S,(y+6)*S,w*S,(h-12)*S);
        for(int i=0;i<6;i++)DrawRect(color,(x+i)*S,(y+h-6+i)*S,(w-2*i)*S,S);
    };
    auto rule=[&](double x,double y,double w){DrawLine(x*S,y*S,(x+w)*S,y*S,C(.85f,.59f,.27f,.66f),S);};
    const auto& memory=town.memory;
    if(helpOpen){DrawAuxiliary(W,H,S);return;}
    if(journal||chart){
        DrawBookFrame(W,H,S);
        if(bookPage==4){DrawInventory(W,H,S);return;}
        if(bookPage==2){DrawAtlas(W,H,S);return;}
        if(bookPage==3){FishDiary(W,H,S);return;}
    }
    if(crossingTime>0){
        float a=crossingTime<.48?sat(crossingTime/.3):1.-sat((crossingTime-.48)/.42);
        DrawRect(C(.007f,.038f,.046f,a),0,0,W*S,H*S);
        DrawRect(C(.002f,.009f,.012f,.96f),0,0,W*S,58*S);
        DrawRect(C(.002f,.009f,.012f,.96f),0,(H-104)*S,W*S,104*S);
        text(countryside->Row(targetRegion).Title,W*.5,H-95,34,gold,true);
        text(countryside->Row(targetRegion).Landscape,W*.5,H-49,19,paper,true);
        text(TEXT("空格 / Esc 跳过"),W-208,22,18,paper);
        return;
    }
    const TCHAR* hours[]={TEXT("清晨"),TEXT("午后"),TEXT("薄暮"),TEXT("灯夜")};
    if(town.crossing>0){
        float fade=sat((.62-fabs(town.crossing-2.4))/.39);
        DrawRect(C(.005f,.021f,.028f,fade),0,0,W*S,H*S);
        DrawRect(deep,0,(H-62)*S,W*S,62*S);
        text(town.arriving?TEXT("入 镇   ·   枕 溪 渡"):TEXT("归 舟   ·   听 荷 屿"),W*.5,H-48,23,gold,true);
        text(TEXT("空格  跳过"),W-138,H-43,17,paper);return;
    }
    if(town.choosing){
        float x=W*.5-350,y=H-221;
        panel(x,y,700,184,deep);
        text(TEXT("阿夏  ·  茶铺掌柜"),x+36,y+16,24,gold);
        rule(x+36,y+56,628);
        FString hello=memory.seat==1?TEXT("还是靠河那张？瞧，栗子比你先认出老位子了。"):
            memory.seat==2?TEXT("你惯坐的炉边还空着，刚换过一壶水。"):TEXT("来碗桂花茶吧。河边有风，炉边暖和，你想坐哪儿？");
        if(memory.cloth>=River::ECloth::GiftReady)hello=TEXT("阿砚送帘时说，你帮他接过布角。今天这碗茶算我的。");
        text(hello,x+36,y+73,21,paper);
        text(TEXT("1   靠河听水         2   靠炉暖手         Esc   再逛逛"),x+36,y+132,21,gold);return;
    }
    if(town.seated){
        panel(W*.5-358,H-125,716,89,deep);
        text(memory.cloth==River::ECloth::InRain?TEXT("檐下听雨   ·   要帮阿砚接布，可起身过木桥"):TEXT("桂花茶   ·   河水推着一片落花，慢慢过了桥"),W*.5,H-113,20,paper,true);
        text(TEXT("T   晴雨         Y   等到下一时辰         E   起身"),W*.5,H-75,18,gold,true);
        return;
    }
    if(ferry>0||flight>0){
        double t=ferry>0?ferry:flight;
        double band=54*sat(t*2.)*sat(((ferry>0?6.25:10.4)-t)*2.);
        DrawRect(C(.002f,.005f,.012f,.96f),0,0,W*S,band*S);
        DrawRect(C(.002f,.005f,.012f,.96f),0,(H-band)*S,W*S,band*S);
        if(band>50){
            text(flight>0?TEXT("鹭 归   ·   三声入晚风"):westbound?TEXT("渡 湖   ·   栖 鹭 洲"):TEXT("归 舟   ·   听 荷 屿"),W*.5,H-43,22,gold,true);
            text(TEXT("空格  跳过"),W-138,H-39,16,paper);
        }
        return;
    }
    if(chorus){
        float x=W*.5-331,y=H-237;
        panel(x,y,662,205,C(.006f,.024f,.03f,.94f));
        bool listen=echoTime<4.76;
        text(listen?TEXT("听一遍，记住亮起的顺序"):TEXT("按 1、2、3 复奏这五个音"),W*.5,y+14,22,paper,true);
        const TCHAR* keys[]={TEXT("1   泉"),TEXT("2   竹"),TEXT("3   霞")};
        for(int i=0;i<3;i++){
            bool hit=activeNote==i&&ping>0;
            panel(x+54+i*190,y+57,168,57,hit?gold:C(.035f,.092f,.105f));
            text(keys[i],x+138+i*190,y+69,25,hit?deep:paper,true);
        }
        for(int i=0;i<5;i++)DrawRect(i<(listen?played:entered)?gold:C(.18f,.28f,.31f),(x+184+i*61)*S,(y+132)*S,48*S,4*S);
        text(messageTime>0?message:TEXT("Z  重听      ·      Esc  离开"),W*.5,y+157,18,gold,true);
        return;
    }
    if(photo){
        panel(W*.5-474,H-101,948,72,deep);
        text(TEXT("0 此地   1 松亭   2 荷岸   3 红桥   4 旅人   5 浮光   6 栖鹭洲   7 碧潭   8 河街   9 石桥"),W*.5,H-94,19,paper,true);
        text(TEXT("WASD 平移    Q C 环绕    上下俯角    左右移焦    T 天候    F 拍照    H 提示    P 返回"),W*.5,H-63,18,gold,true);
        return;
    }
    if(journal||chart){
        const double x=W*.5-460,y=H*.5-251;
        text(TEXT("← →  翻阅手记"),x-100,y+537,18,paper);
        rule(x+46,y+85,828);
        for(int i=0;i<6;i++)ui.Gem(x+24,y+122+i*55,6);

        if(riverPage){
            const TCHAR* cloths[]={TEXT("晾布"),TEXT("等人接布"),TEXT("已帮收布"),TEXT("檐下避雨"),TEXT("蓝帘已挂"),TEXT("待领布结"),TEXT("背篓系结")};
            const TCHAR* seats[]={TEXT("未入座"),TEXT("靠河"),TEXT("靠炉")};
            const TCHAR* parasols[]={TEXT("未借"),TEXT("随身"),TEXT("已还")};
            text(FString::Printf(TEXT("第 %d 日   %s     茶座 · %s     染坊 · %s     伞 · %s"),memory.day,hours[int(memory.hour)],seats[memory.seat],Neighbours::Resting(*countryside->Album)?TEXT("歇业"):cloths[int(memory.cloth)],parasols[memory.umbrella]),x+46,y+40,22,gold);
            const TCHAR* rows[][2]={
                {TEXT("河街"),TEXT("东岸由南向北是渡口、茶铺、伞摊。北石桥，南木桥。")},
                {TEXT("街坊"),Neighbours::Record(*countryside->Album)},
                {TEXT("柳下井"),(memory.journal&1)?TEXT("井沿鱼纹  ·  雨歇，灯从水底来。"):TEXT("石桥西头朝南走，柳下的井沿刻着什么？")},
                {TEXT("青竹坞口"),(memory.journal&2)?TEXT("溪边石刻  ·  夜半停桨，三灯照旧津。"):TEXT("石桥东头绕过老树，沿上坡小径去看石刻。")},
                {TEXT("旧渡"),(memory.journal&4)?TEXT("衔灯鲤守在旧渡。P、9 对准桥下，F 拍照。"):TEXT("在镇上渡口按 E 选择泛舟，沿河向北，找到水中灯影。")},
                {TEXT("老周"),memory.light==River::ELight::Told?TEXT("他认得旧渡的鱼灯。下次经过，船会替你先收桨。"):memory.light==River::ELight::Photo?TEXT("已留影。次日和老周说话，给他看照片。"):TEXT("船工记得旧渡，和他聊聊吧。")}
            };
            for(int i=0;i<6;i++){
                text(rows[i][0],x+47,y+108+i*55,22,gold);text(rows[i][1],x+194,y+108+i*55,21,paper);
            }
            rule(x+46,y+456,828);
            text(TEXT("竹林石刻旁  E  进青竹坞     ·     V  山海图     ·     F  指路"),W*.5,y+472,18,paper,true);
            return;
        }
        text(FString::Printf(TEXT("鱼篓  %d    金盏草  %d    亲密  %d    收成  %d    庭院  %d / 3"),fishBag,herbs,bond,harvests,rank),x+46,y+40,22,gold);
        const TCHAR* notes[][2]={
            {TEXT("栗子"),TEXT("E  选择摸头、喂鱼、休息或抱起     ·     F  指路")},
            {TEXT("西栈桥"),TEXT("E 选择钓鱼，咬钩后 E 提竿，按住与松开控线。")},
            {TEXT("泛舟"),TEXT("E  选择泛舟或返航，WASD 划船。船上也能垂钓。")},
            {TEXT("药圃"),TEXT("E  采金色花草，到东岸按 E 种植、浇水、收获。")},
            {TEXT("修缮"),TEXT("药圃边按 E 选择修缮，竹篱、花架、风灯需 2、3、4 株。")},
            {TEXT("天候"),TEXT("T  切换晴、雨、雾、落日和雪。细雨会浇灌药圃。")}
        };
        for(int i=0;i<6;i++){
            text(notes[i][0],x+47,y+108+i*55,22,gold);text(notes[i][1],x+194,y+108+i*55,21,paper);
        }
        rule(x+46,y+456,828);text(TEXT("西栈桥   E 选择目的地   ·   F 寻音   ·   归曲完成后 E 唤白鹭"),W*.5,y+472,18,paper,true);
        return;
    }
    const bool quietHUD=countryside->Album->bQuietHUD;
    const bool west=WestSide()&&!afloat;
    const bool river=InTown();
    const bool field=InField();
    if(!quietHUD)DrawCornerInfo(W,H,S);
    if(actionsOpen){DrawActionList(W,H,S);return;}
    auto mark=[&](V p,FString label,C hue){
        if(quietHUD)return;
        V pos=Project(World(p));double x=pos.X/S,y=pos.Y/S;
        if(x>45&&x<W-45&&y>64&&y<H-25){
            text(label,x,y-35,19,hue,true);
            DrawLine((x-5)*S,y*S,x*S,(y+5)*S,hue,2*S);
            DrawLine((x+5)*S,y*S,x*S,(y+5)*S,hue,2*S);
        }
    };
    if(speech.IsEmpty()){
        int localSite=TownNearby();
        FString travelHint=ExitPrompt();
        const float promptOffset=(guideActive||guideRegion>=0)&&!cast?37.f:0.f;
        if(field){
            int i=countryside->Nearest(player);
            if(i>=0&&!Busy()&&!cast){
                panel(W*.5-158,H-140-promptOffset,316,47,deep);text(TEXT("E   ")+countryside->Prompt(i),W*.5,H-132-promptOffset,20,paper,true);
            }
            for(const auto& g:Isles::Trails())if(g.from==countryside->Area&&gap(g.place,player)<10.4&&gap(g.place,player)>2.6){
                mark(floorAt(g.place)+Z(2.53),countryside->Row(g.to).Title,gold);
            }
        }else if(!river&&!west&&!afloat&&countryside->Album->Keepsakes&&gap(player,V(-2.01,-3.57,0))<2.67){
            panel(W*.5-144,H-191,288,39,deep);text(TEXT("E   选择案头纪念物"),W*.5,H-185,18,paper,true);
        }
        if(!travelHint.IsEmpty()&&!cast){
            const double yy=H-(field?196:248)-promptOffset;
            panel(W*.5-184,yy,368,43,deep);text(travelHint,W*.5,yy+7,20,gold,true);
        }
        if(river){
            if(InsideShop()&&!Busy()){
                const int side=River::Rooms::Side(player);
                if(!River::Rooms::NearWork(player))mark(River::Rooms::Work(side)+Z(1.36),side>0?TEXT("茶炉"):TEXT("蓝缸"),gold);
                panel(W*.5-178,H-143-promptOffset,356,47,deep);text(TEXT("E   ")+ShopAction(),W*.5,H-134-promptOffset,20,paper,true);
            }else if(!afloat){
                for(int s:{-1,1}){
                    const V entry=River::Rooms::Point(s,0.,3.,1.01);
                    if(gap(entry,player)<7.86)mark(entry,s==1?TEXT("茶铺  ·  入内"):
                        Neighbours::Resting(*countryside->Album)?TEXT("染坊  ·  歇业"):TEXT("染坊  ·  入内"),gold);
                }
            }
            const TCHAR* labels[]={TEXT("阿夏"),TEXT("阿砚"),TEXT("陆伯"),TEXT("老周"),TEXT("柳下井"),TEXT("石刻")};
            for(int i=0;i<6;i++){
                V p=i<4?town.people[i].pos:floorAt(i==4?River::Well:River::Grove);
                if(gap(player,p)<10.3&&!afloat&&!InsideShop())mark(p+Z(2.21),labels[i],gold);
            }
            if(localSite>=0&&!Busy()&&!cast){
                FString verb=localSite==1&&Neighbours::Resting(*countryside->Album)?
                    (countryside->Album->Rumors&Neighbours::Parcel?TEXT("把山草捎给阿砚"):TEXT("探望阿砚")):
                    localSite==1&&memory.cloth==River::ECloth::InRain?TEXT("接住布角"):
                    localSite==3&&memory.CanShow()?TEXT("出示照片"):FString(localSite<4?TEXT("与"):TEXT("查看"))+labels[localSite]+(localSite<4?TEXT("交谈"):TEXT(""));
                panel(W*.5-126,H-143-promptOffset,252,47,deep);text(TEXT("E   ")+verb,W*.5,H-134-promptOffset,20,paper,true);
            }
            if(afloat&&town.stillness>.01&&!town.spirit){
                panel(W*.5-88,H-200,176,36,deep);
                DrawRect(gold,(W*.5-76)*S,(H-183)*S,152*S*sat(town.stillness/2.55),3*S);
            }
        }
        if(gap(player,Guide)<9)mark(floorAt(Guide)+Z(2.22),TEXT("阿棠"),gold);
        if(gap(player,Tea)<10)mark(floorAt(Tea)+Z(2.22),TEXT("紫苏"),gold);
        if(west){
            const TCHAR* sites[]={TEXT("泉"),TEXT("竹"),TEXT("霞"),TEXT("月洞门")};
            for(int i=0;i<4;i++)if(gap(player,Chimes[i])<12.7)mark(floorAt(Chimes[i])+Z(i==3?4.64:2.25),sites[i],i<3&&(heard&(1<<i))?paper:gold);
            int site=WestNearby();
            if(site>=0){
                panel(W*.5-115,H-140-promptOffset,230,44,deep);
                FString action=site==3?(returned?TEXT("重看鹭归"):TEXT("复奏归曲")):FString(TEXT("听"))+sites[site];
                text(TEXT("E    ")+action,W*.5,H-132-promptOffset,20,gold,true);
            }
        }
        FString prompt=LifePrompt();
        if(!prompt.IsEmpty()){
            float y=H-((nearby>=0||localSite>=0||field)&&!afloat&&!cast?(field?245:193):139)-promptOffset;
            panel(W*.5-173,y,346,44,deep);text(prompt,W*.5,y+7,20,cast>=bite&&cast>0?gold:paper,true);
        }
        if(catMode==ECatAction::Sleep)mark(pet+Z(.66),TEXT("z  Z"),paper);
        if(nearby>=0&&!afloat&&!cast&&!(nearby==1&&(found&1))){
            FString label=Names[nearby];
            if(nearby==4&&done)label=TEXT("切换昼夜");
            if((nearby==1||nearby==2)&&(found&(1<<(nearby-1))))label=TEXT("驻足聆听");
            panel(W*.5-103,H-143-promptOffset,206,47,deep);
            text(TEXT("E    ")+label,W*.5,H-134-promptOffset,20,paper,true);
        }
        if(messageTime>0){
            double half=FMath::Clamp(message.Len()*10.2+27.,245.,360.);
            ui.Art("Toast",W*.5-half,41,half*2,50);text(message,W*.5,53,19,gold,true);
        }
        if(cast>0){DrawFishing(W,H,S);return;}
        DrawGuide(W,H,S);
    }else{
        DrawSpeech(W,H,S);
    }
}
