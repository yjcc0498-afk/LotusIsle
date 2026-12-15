#include "Isle.h"
#include "Birds.h"
#include "World/IsleWorld.h"
#include "World/WaterGarden.h"
#include "Riverside.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

using namespace Garden;
namespace Garden {
void BuildWest(Form&,Form&,Form&,Form&,Form&,Form&,Form&,TFunctionRef<void(FString,FString,V,V,double,double)>);
}

UMaterialInstanceDynamic* AIsleHUD::Surface(const FString& label){
    if(auto* p=surfaces.Find(label))return p->Get();
    FString path=FString::Printf(TEXT("/Game/Garden/Library/P_%s.P_%s"),*label,*label);
    auto src=LoadObject<UMaterialInterface>(nullptr,*path);
    check(src);
    auto m=UMaterialInstanceDynamic::Create(src,this);
    surfaces.Add(label,m);
    seasonMats.Add(m);
    return m;
}

void AIsleHUD::Habitat(){
    Form stone,field,tiles,lit,soil,wood;
    BuildGarden(stone,field,tiles,lit,soil,wood);
    auto section=[&](Form& data,const TCHAR* flavor,double period){
        auto m=Make();m->SetMaterial(0,Surface(flavor));data.mapped(m,period);return m;
    };
    section(stone,TEXT("Stone"),2.22);
    section(soil,TEXT("Clay"),3.45);
    section(wood,TEXT("Wood"),2.37);
    roof=section(tiles,TEXT("Tile"),2.48);
    cover=Surface(TEXT("Wood"));
    auto grass=Make(TEXT("Leaves"));field.send(grass);foliage=grass->CreateDynamicMaterialInstance(0);
    seasonMats.Add(foliage);
    auto lanterns=Make(TEXT("Lantern"));lit.send(lanterns);
    lanternWash=lanterns->CreateDynamicMaterialInstance(0);seasonMats.Add(lanternWash);
    // Batch each species and rock shape. All placements share a deterministic seed.
    TMap<FString,UInstancedStaticMeshComponent*> groups;
    int placements=0;
    auto plant=[&](FString id,FString mat,V p,V size,double yaw,double lean=0.){
        auto& group=groups.FindOrAdd(id);
        if(!group){
            FString ref=FString::Printf(TEXT("/Game/Garden/Library/SM_%s.SM_%s"),*id,*id);
            auto model=LoadObject<UStaticMesh>(nullptr,*ref);
            check(model);
            group=NewObject<UInstancedStaticMeshComponent>(this);
            group->SetStaticMesh(model);
            group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            group->SetMaterial(0,Surface(mat));
            group->SetCanEverAffectNavigation(false);
            group->RegisterComponent();
        }
        group->AddInstance(FTransform(FRotator(lean,90-yaw,0),World(p),size));
        ++placements;
    };
    auto arbor=[&](V p,double size,double yaw,bool blossom){
        p=floorAt(p)-Z(.105);
        plant(blossom?TEXT("PlumBole"):TEXT("SongBole"),TEXT("Pine"),p,V(size),yaw);
        plant(blossom?TEXT("PlumCrown"):TEXT("SongCrown"),blossom?TEXT("Blossom"):TEXT("Needle"),p,V(size),yaw);
    };
    arbor(V(-5.1,3.5,0),1.105,-14,false);
    arbor(V(-9,1,0),.675,20,true);
    arbor(V(8,4,0),.78,198,false);
    arbor(V(25.3,3,0),1.04,174,true);
    FRandomStream random(92885);
    auto r=[&](double a=0.,double b=1.){return random.FRandRange(a,b);};
    auto rock=[&](V p,double s,double angle,double rise){
        FString kind=r()<.54?TEXT("Crag"):TEXT("Schist");
        if(kind==TEXT("Crag"))s*=.73;
        plant(kind+FString::FromInt(random.RandRange(0,3)),kind,p,V(s,s*r(.79,1.17),s*rise),angle,r(-13,12));
    };
    for(int i=0;i<214;i++){
        double a=i*2.39996,d=r(.894,1.01);
        V p=i<112?V(14*d*cos(a),10*d*sin(a),0):V(24+7.6*d*cos(a),1+7.5*d*sin(a),0);
        if(i>=176)p=Hall+R(a,r(3.14,5.35));
        if(gap(p,Pine)<1.56||gap(p,Hall)<3.25||(fabs(p.X)<2.67&&p.Y>-.26&&p.Y<2.6))continue;
        if((p.X>10&&p.X<20&&fabs(p.Y)<2.)||(fabs(p.X+10)<1.96&&p.Y<0))continue;
        p.Z=FMath::Max(land(p.X,p.Y)-.23,-.075);
        double s=r(.35,1.12);
        rock(p,s,r(-180,180),r(.84,1.46));
        if(s>.84)rock(p+R(a,.58)-Z(.19),s*.54,r(15,135),1.);
    }
    rock(V(-11,3.55,1.14),1.22,33,3.36);
    rock(V(-10.77,3,.75),.77,-53,3.);
    rock(V(4.29,2.,1.57),1.5,61,1.18);
    rock(V(-3.81,1.78,1.75),1.49,37,1.35);
    for(int i=0;i<130;i++){
        V p=Hall+R(i*2.4,r(3.8,5.3));
        if(p.Y<3&&fabs(p.X)<2.32)continue;
        if(gap(p,Pine)<1.51||bank(p.X,p.Y)>.91)continue;
        rock(floorAt(p)-Z(.092),r(.12,.35),r(-180,180),.96);
    }
    for(int j=0;j<8;j++)for(double k:{-1.,1.}){
        V a((2.3+.32*(j%3))*k,-2.65+.68*j,0);
        plant(TEXT("Fern")+FString::FromInt(j%3),TEXT("Fern"),floorAt(a)-Z(.13),V(1.21),j*137);
    }
    auto allow=[](V p){
        if(bank(p.X,p.Y)>.934||gap(p,Hall)<3.28||gap(p,Tea)<1.33||gap(p,Guide)<1.37||gap(p,Pine)<1.05)return false;
        if(fabs(p.X)<2.1&&p.Y>-5.8&&p.Y<3.8)return false;
        if(p.X>20.21&&p.X<27.8&&p.Y<-1.14&&p.Y>-4.73)return false;
        if(fabs(p.Y)<1.11&&p.X>8.2)return false;
        if(fabs(p.Y+5.25+1.05*sin(.72*p.X))<1.03&&p.X>-10.83&&p.X<9.)return false;
        if(fabs(p.X+7.26-.6*cos(p.Y))<.84&&fabs(p.Y)<5.6)return false;
        if(fabs(p.X-9+.6*sin(p.Y))<.96&&fabs(p.Y+2.3)<3.42)return false;
        if(fabs(p.X+10)<1.7&&p.Y<-4)return false;
        for(V b:Herbs)if(gap(p,b)<.91)return false;
        return true;
    };
    for(int i=0;i<6350;++i){
        V p(r(-14,32),r(-10,10),0);
        if(!allow(p))continue;
        double t=r(),s=r(.58,1.41);
        p.Z=land(p.X,p.Y);
        FString kind=t<.15?TEXT("Fern"):t<.231?TEXT("Bush"):t<.28?TEXT("Floret"):TEXT("Grass");
        if(kind==TEXT("Bush")){s*=.79;p.Z-=.26*s;}
        if(kind==TEXT("Grass"))s*=1.51;
        if(kind==TEXT("Floret"))s*=1.3;
        int which=kind==TEXT("Floret")?0:random.RandRange(0,2);
        plant(kind+FString::FromInt(which),kind,p-Z(.034),V(s,s,s*r(.73,1.16)),r(-180,180),r(-9,9));
    }
    Form newSoil,newStone,newWood,reeds,lanternLight,pond,waterfall;
    BuildWest(newSoil,newStone,newWood,reeds,lanternLight,pond,waterfall,plant);
    section(newSoil,TEXT("Clay"),3.45);section(newStone,TEXT("Stone"),2.1);section(newWood,TEXT("Wood"),2.37);
    auto blades=Make();blades->SetMaterial(0,foliage);reeds.send(blades);
    auto gems=Make();gems->SetMaterial(0,lanterns->GetMaterial(0));lanternLight.send(gems);
    auto flowMesh=[&](const TCHAR* name,int order){
        auto m=Make(name);m->SetCastShadow(false);m->SetTranslucentSortPriority(order);
        auto dyn=m->CreateDynamicMaterialInstance(0);
        seasonMats.Add(dyn);flowMats.Add(dyn);
        return m;
    };
    pond.send(flowMesh(TEXT("Basin"),1));
    cascade=flowMesh(TEXT("Rill"),2);waterfall.send(cascade);
    springs=flowMesh(TEXT("Spindrift"),3);
    birds=flowMesh(TEXT("Plume"),0);birds->SetCastShadow(true);
#if WITH_EDITOR
    // Register the vertex factory while the level loads. Keep the bird out of sight
    // until the story calls for it, but allow editor shaders to compile in advance.
    Form sampleBird;Fly(sampleBird,V(0,0,-80),0.,0.,.1,.8,0.);sampleBird.send(birds);
    birds->SetVisibility(false);
#endif
    stars=Make(TEXT("Bloom"));stars->SetCastShadow(false);
    River::FStreet street;
    street.Build(plant);
    section(street.stone,TEXT("Stone"),2.17);
    section(street.wood,TEXT("Wood"),2.35);
    section(street.tiles,TEXT("Tile"),2.29);
    section(street.reed,TEXT("Clay"),3.45);
    auto inkWash=[&](Form& shape,UMaterialInterface* material){
        auto m=Make();m->SetMaterial(0,material);shape.send(m);return m;
    };
    auto plaster=Make(TEXT("Cover"));
    street.walls.send(plaster);
    auto lime=plaster->CreateDynamicMaterialInstance(0);
    seasonMats.Add(lime);limeWash=lime;
    inkWash(street.leaves,foliage);
    inkWash(street.lights,lanterns->GetMaterial(0));
    curtain=inkWash(street.sign,foliage);
    linen=inkWash(street.cloth,foliage);
    matForCat=inkWash(street.mat,lime);
    for(int i=0;i<2;i++){
        shopRoof[i][0]=section(street.ridges[i],TEXT("Tile"),2.29);
        shopRoof[i][1]=section(street.eaves[i],TEXT("Wood"),2.35);
        shopRoof[i][2]=inkWash(street.vines[i],foliage);
    }
    UE_LOG(LogTemp,Display,TEXT("V3 HABITAT variants=%d instances=%d"),groups.Num(),placements);
}

void AIsleHUD::Lake(){
    Form waterPlane,bed;
    waterPlane.face(V(-220,-220,0),V(220,-220,0),V(220,220,0),V(-220,220,0),C::White);
    for(int n=0;n<Isles::RegionCount;n++){
        auto region=Isles::ERegion(n);
        if(!Isles::Wild(region))continue;
        const auto o=Isles::Origin(region);
        if(o.Y>220)waterPlane.face(o+V(-79,-79,0),o+V(79,-79,0),o+V(79,79,0),o+V(-79,79,0),C::White);
        else waterPlane.face(o+V(-79,60,0),o+V(79,60,0),o+V(79,79,0),o+V(-79,79,0),C::White);
        if(o.Y>228)bed.face(o+V(-80,-80,-5),o+V(80,-80,-5),o+V(80,80,-5),o+V(-80,80,-5),C::White);
    }
    auto m=Make();m->SetCastShadow(false);water=Surface(TEXT("Lake"));m->SetMaterial(0,water);waterPlane.send(m);
    // The sloping shelf is visible under the translucent shallows.
    for(int y=-42;y<42;y++)for(int x=-72;x<74;x++){
        auto shelf=[](double a,double b){return V(a,b,-.28-3.62*sat((bank(a,b)-.986)/.52));};
        bed.face(shelf(x,y),shelf(x+1,y),shelf(x+1,y+1),shelf(x,y+1),C::White);
    }
    for(int j=-39;j<39;j++)for(int i=-7;i<7;i++){
        auto bedPoint=[](int u,int y){return River::At(u,y,-.43-.92*sat((5.-fabs(double(u)))*.28));};
        bed.face(bedPoint(i,j),bedPoint(i+1,j),bedPoint(i+1,j+1),bedPoint(i,j+1),C::White);
    }
    bed.face(V(-228,-228,-7),V(228,-228,-7),V(228,228,-7),V(-228,228,-7),C::White);
    auto bottom=Make();bottom->SetCastShadow(false);bottom->SetMaterial(0,Surface(TEXT("Sand")));bed.mapped(bottom,2.2);
    reflection=NewObject<UTextureRenderTarget2D>(this);
    reflection->ClearColor=C(0,0,0,1);
    reflection->InitCustomFormat(1280,720,PF_FloatRGBA,true);
    reflection->UpdateResourceImmediate(true);
    water->SetTextureParameterValue(TEXT("Mirror"),reflection);
    mirror=NewObject<USceneCaptureComponent2D>(this);
    mirror->TextureTarget=reflection;
    mirror->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
    mirror->bCaptureEveryFrame=false;mirror->bCaptureOnMovement=false;
    mirror->bAlwaysPersistRenderingState=true;
    mirror->ShowFlags.SetFog(false);
    mirror->ShowFlags.SetAtmosphere(false);
    mirror->ShowFlags.SetDynamicShadows(false);
    mirror->ShowFlags.SetPostProcessing(false);
    mirror->ShowFlags.SetMotionBlur(false);
    mirror->ShowFlags.SetTranslucency(false);
    mirror->ShowFlags.SetTemporalAA(false);
    mirror->HideComponent(m);mirror->HideComponent(bottom);mirror->HideComponent(swim);
    mirror->HideComponent(glints);mirror->HideComponent(spray);mirror->HideComponent(flakes);
    mirror->HideComponent(ghost);mirror->HideComponent(sparkles);
    mirror->RegisterComponent();
}
void AIsleHUD::Reflect(double dt,double aspect){
    WaterMotion();
    if(!mirror||(studioTest&&frame>=1170))return;
    V pos=eye->GetActorLocation();
    pos.Z=200.*Isles::PoolCenter(Isles::Locate(focus)).Z-pos.Z;
    FRotator r=eye->GetActorRotation();r.Pitch*=-1;
    if(aspect>0&&fabs(double(reflection->SizeX)/reflection->SizeY-aspect)>.012){
        reflection->ResizeTarget(1280,FMath::Clamp(int(1280/aspect+.5),300,2112));
    }
    mirror->FOVAngle=eye->GetCameraComponent()->FieldOfView;
    mirror->SetWorldLocationAndRotation(pos,r);
    mirrorTime+=dt;
    if(mirrorTime>.033||V::DistSquared(pos,lastEye)>4||fabs(lastYaw-r.Yaw)>.04){
        mirror->CaptureSceneDeferred();mirrorTime=0;lastEye=pos;lastYaw=r.Yaw;
    }
}
void AIsleHUD::WaterMotion(){
    if(!water)return;
    C stamp(seconds,twilight,0);
    water->SetVectorParameterValue(TEXT("Watershed"),Isles::Watershed(Isles::Locate(focus)));
    water->SetVectorParameterValue(TEXT("Clock"),stamp);
    water->SetVectorParameterValue(TEXT("School"),C(player.X,player.Y,disturbance));
    Surface(TEXT("Sand"))->SetVectorParameterValue(TEXT("Clock"),stamp);
    V ahead=R(PI*.5-boatDir),lateral=R(-boatDir);
    water->SetVectorParameterValue(TEXT("Trail"),C(ahead.X,ahead.Y,0));
    V bob=player+R(PI*.5-direction,3.66)+R(-direction,.76);
    water->SetVectorParameterValue(TEXT("Bob"),C(bob.X,bob.Y,cast>0?1.f:0.f));
    static const FName Keys[]={TEXT("Wake0"),TEXT("Wake1"),TEXT("Wake2"),TEXT("Wake3"),TEXT("Wake4"),TEXT("Wake5"),TEXT("Wake6")};
    const bool reset=trackTime<0||gap(history[0],boatPos)>3.35;
    if(reset){
        for(auto& q:history)q=V(boatPos.X,boatPos.Y,-10.);
        for(auto& q:dips)q=V(boatPos.X,boatPos.Y,-10.);
        dipped=false;
    }
    if(reset||seconds-trackTime>=.268){
        for(int i=6;i>0;i--)history[i]=history[i-1];
        history[0]=V(boatPos.X,boatPos.Y,seconds);
        trackTime=seconds;
        for(int i=0;i<7;i++){
            V v=history[i];water->SetVectorParameterValue(Keys[i],C(v.X,v.Y,v.Z));
        }
    }
    const bool oarWet=afloat&&cast<=0&&(!InTown()||boatSpeed>.09)&&.186+.31*cos(paddlePhase)<=.124;
    if(oarWet&&!dipped){
        dips[1]=dips[0];
        dips[0]=boatPos+lateral*1.33+ahead*(.94*sin(paddlePhase));
        dips[0].Z=seconds;
    }
    if(reset||(oarWet&&!dipped)){
        water->SetVectorParameterValue(TEXT("Oar0"),C(dips[0].X,dips[0].Y,dips[0].Z));
        water->SetVectorParameterValue(TEXT("Oar1"),C(dips[1].X,dips[1].Y,dips[1].Z));
    }
    dipped=oarWet;
}
void AIsleHUD::Preset(int index){
    photo=true;view=true;cameraHelp=4.2;focusShift=0;framePreset=index;
    switch(index){
        case 0: {
            const auto area=Isles::Locate(player);
            if(countryside->Visitor.IsLit()&&afloat&&area==Isles::ERegion::Home){
                subject=Isles::FNightVisitor::Lantern()+V(.28,1.51,2.24);
                lensWidth=16.73;tilt=21.;angle=153.;break;
            }
            if(InsideShop()){
                const int side=River::Rooms::Side(player);
                subject=River::Rooms::Point(side,2.86,0,.82);lensWidth=12.2;tilt=51.;angle=side*76.;
                break;
            }
            if(!Isles::Wild(area)){Preset(InTown()?8:WestSide()?6:1);return;}
            subject=Isles::Outlook(area);lensWidth=area==Isles::ERegion::Sea?49.:area==Isles::ERegion::Bamboo?24.:34.;
            tilt=area==Isles::ERegion::Stars?36.:30.;angle=area==Isles::ERegion::Stars?-16.:12.;
            if(countryside->Event.visible){
                subject=countryside->Subject();
                lensWidth=8.37;angle=48.;tilt=29.;
                if(area==Isles::ERegion::Stars){lensWidth=17.69;angle=8.;tilt=24.;}
                if(area==Isles::ERegion::Temple){lensWidth=12.24;angle=4.;tilt=12.9;}
                if(area==Isles::ERegion::Sea){lensWidth=11.34;angle=-48.;tilt=30.;}
                if(area==Isles::ERegion::Flowers){lensWidth=7.12;angle=24.;}
                if(area==Isles::ERegion::Frost){lensWidth=6.21;angle=34.;tilt=34.;}
            }
            break;
        }
        case 1: subject=V(-1.69,.02,2.34);lensWidth=40.5;tilt=21;angle=9;focusShift=-1.43;break;
        case 2: subject=V(-7.3,-9.14,.81);lensWidth=17.85;tilt=24;angle=-30;focusShift=-.63;break;
        case 3: subject=V(14.37,.49,1.53);lensWidth=22;tilt=19;angle=32;break;
        case 6: subject=West+V(0,.17,2.15);lensWidth=34.6;tilt=23;angle=-8;break;
        case 7: subject=West+V(-6.72,3.05,2.28);lensWidth=14.85;tilt=27;angle=-34;break;
        case 8: subject=River::At(2.,-5.,2.18);lensWidth=40.;tilt=32;angle=28;break;
        case 9: subject=River::At(-.45,19.65,1.37);lensWidth=13.95;tilt=34;angle=14;break;
        case 5: subject=V(-.86,2.98,2.84);lensWidth=30;tilt=16;angle=-29;break;
        default:subject=player+Z(1.05);lensWidth=6.6;tilt=16;angle=0;break;
    }
    focus=subject;
}
void AIsleHUD::PhotoInput(double dt){
    auto pc=GetOwningPlayerController();
    auto down=[&](FKey k){return int(pc->IsInputKeyDown(k));};
    auto key=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    if(key(EKeys::Zero))Preset(0);
    if(key(EKeys::One))Preset(1);
    if(key(EKeys::Two))Preset(2);
    if(key(EKeys::Three))Preset(3);
    if(key(EKeys::Four))Preset(4);
    if(key(EKeys::Five))Preset(5);
    if(key(EKeys::Six))Preset(6);
    if(key(EKeys::Seven))Preset(7);
    if(key(EKeys::Eight))Preset(8);
    if(key(EKeys::Nine))Preset(9);
    if(key(EKeys::H))cameraHelp=cameraHelp>0?0:8;
    double a=-FMath::DegreesToRadians(angle);
    V v=R(a)*(down(EKeys::D)-down(EKeys::A))+R(a+PI/2)*(down(EKeys::W)-down(EKeys::S));
    subject+=v*dt*lensWidth*.39;
    bool riverFrame=River::Inside(subject);
    if(Isles::Wild(Isles::Locate(subject))){
        const V o=Isles::Origin(Isles::Locate(subject));
        subject.X=FMath::Clamp(subject.X,-27.,27.);
        subject.Y=FMath::Clamp(subject.Y,o.Y-28.,o.Y+28.);
    }else{
    subject.X=riverFrame?FMath::Clamp(subject.X,River::Origin-29.,River::Origin+29.):FMath::Clamp(subject.X,-60.,36.);
    subject.Y=riverFrame?FMath::Clamp(subject.Y,-31.,31.):FMath::Clamp(subject.Y,-25.,16.);
    }
    tilt=FMath::Clamp(tilt+dt*24*(down(EKeys::Up)-down(EKeys::Down)),12.,64.);
    focusShift=FMath::Clamp(focusShift+dt*lensWidth*.19*(down(EKeys::Right)-down(EKeys::Left)),-lensWidth*.43,lensWidth*.43);
    if(key(EKeys::MouseScrollUp)||key(EKeys::Equals))lensWidth=FMath::Max(4.,lensWidth*.91);
    if(key(EKeys::MouseScrollDown)||key(EKeys::Hyphen))lensWidth=FMath::Min(62.,lensWidth/.91);
    if(key(EKeys::Home))Preset(framePreset);
    if(key(EKeys::F)||key(EKeys::Enter)){
        cameraHelp=0;
        FString folder=FPaths::ProjectSavedDir()/(testing?TEXT("QA/Photos"):TEXT("Photos"));
        IFileManager::Get().MakeDirectory(*folder,true);
        FString leaf=FDateTime::Now().ToString(TEXT("Lotus_%Y%m%d_%H%M%S_"))+FGuid::NewGuid().ToString().Left(6)+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(folder/leaf),true,false);
        RecordTownPhoto(FPaths::ConvertRelativePathToFull(folder/leaf));
        FieldPhoto(FPaths::ConvertRelativePathToFull(folder/leaf));
        savedPhoto=true;
    }
    cameraHelp-=dt;
}
void AIsleHUD::Camera(double dt){
    double wide=sat((zoom-9)/21.);
    V goal=photo?subject:view?(WestSide()?West+Z(1.83):V(7,-.6,1.68)):player+R(PI*.5-FMath::DegreesToRadians(angle),afloat||cast>0?0.:3.48*wide)+Z(.97+.82*wide);
    double room=0.;
    if(InTown()&&!afloat&&!view){
        room=River::Rooms::Blend(player);
        goal=FMath::Lerp(goal,player+Z(.94),room);
    }
    for(int i=0;i<2;i++){
        const int side=i?-1:1;
        bool reveal=room>.19&&side==River::Rooms::Side(player);
        if(photo)reveal=River::Rooms::Inside(subject)==side;
        for(auto* part:shopRoof[i])if(part&&part->IsVisible()==reveal)part->SetVisibility(!reveal);
    }
    if(view&&!photo&&InTown())goal=River::At(0,0,1.8);
    if(view&&!photo&&InField())goal=Isles::Origin(Isles::Locate(player))+Z(2.15);
    if(town.crossing>0)goal=player+Z(1.19);
    if(cast>0){
        // Keep the float and the diving fish above the tension panel even
        // when the angler stands on an elevated jetty.
        goal=player+R(PI*.5-direction,2.12)+R(-direction,.44);
        goal.Z=.24+FMath::Max(0.,player.Z-.9)*.5;
    }
    if(ferry>0)goal=player+Z(1.23);
    // Frame both faces over the dialogue box. Choose the nearer of the two
    // perpendicular views, so a player who has orbited keeps their bearings.
    const bool resident=InTown()?town.talking>=0&&town.talking<4:nearby==0||nearby==3;
    const bool talking=!speech.IsEmpty()&&resident&&!InsideShop()&&!InField()&&!WestSide();
    if(view||afloat||crossingTime>0||ferry>0||flight>0||gap(player,conversationCentre)>5.)conversationBlend=0.;
    if(talking&&!view&&!afloat&&crossingTime<=0){
        const V other=InTown()?town.people[town.talking].pos:floorAt(nearby==0?Guide:Tea);
        if(conversationBlend<.001){
            const V span=other-player;
            const double side=FMath::RadiansToDegrees(atan2(span.X,span.Y))-90.;
            double delta=FMath::FindDeltaAngleDegrees(angle,side);
            if(fabs(delta)>90.)delta+=delta>0.?-180.:180.;
            conversationYaw=angle+delta;
            if(InTown()){
                // Shoot from the open quay. Looking through a dye-shop wall or
                // an umbrella at close range can obscure both speakers.
                const double inland=River::Bank(other)>0.?90.:-90.;
                double offset=FMath::FindDeltaAngleDegrees(inland,conversationYaw);
                if(fabs(offset)>123.)offset+=offset>0.?-180.:180.;
                conversationYaw=inland+FMath::Clamp(offset,-64.,64.);
            }
        }
        conversationCentre=(player+other)*.5+Z(.6);
        conversationBlend=FMath::Min(1.,conversationBlend+dt*1.45);
    }else conversationBlend=FMath::Max(0.,conversationBlend-dt*2.25);
    const double dialogue=FMath::SmoothStep(0.,1.,conversationBlend);
    goal=FMath::Lerp(goal,conversationCentre,dialogue);
    if(River::Inside(focus)!=River::Inside(goal)||fabs(focus.Y-goal.Y)>70.)focus=goal;
    else focus=FMath::Lerp(focus,goal,1.-exp(-dt*(photo?10.:5.)));
    double pitch=photo?tilt:view?29.:25.+7.*wide;
    double yaw=angle;
    double width=photo?lensWidth:view?61:cast>0?FMath::Clamp(zoom,13.,19.):afloat?FMath::Max(16.,zoom*.83):zoom;
    if(room>0.){
        pitch=FMath::Lerp(pitch,52.,room);
        width=FMath::Lerp(width,FMath::Min(11.6,zoom),room);
    }
    if(view&&!photo&&WestSide())width=40;
    if(view&&!photo&&InField()){
        width=Isles::Locate(player)==Isles::ERegion::Bamboo?93.:Isles::Locate(player)==Isles::ERegion::Sea?65.:80.;
        pitch=55.;yaw=0.;
    }
    if(view&&!photo&&InTown()){width=83.;pitch=49.;yaw=0.;}
    if(dialogue>0.){
        width=FMath::Lerp(width,5.85,dialogue);
        pitch=FMath::Lerp(pitch,InTown()?24.:18.,dialogue);
        yaw+=FMath::FindDeltaAngleDegrees(yaw,conversationYaw)*dialogue;
    }
    if(InTown()&&!view&&!afloat&&River::Bank(player)>13.&&player.Y>19.4){
        const double trailView=FMath::SmoothStep(13.,16.5,River::Bank(player));
        pitch=FMath::Lerp(pitch,46.,trailView);
    }
    if(town.crossing>0){width=22.;pitch=23.;yaw=16.;}
    if(ferry>0){
        double z=sat(ferry/6.25);
        width=23.+6.*sin(z*PI);pitch=26.-7.*sin(z*PI);
        yaw=21*sin(z*PI)*(westbound?1.:-1.);
    }
    if(flight>0){
        const double a=sat((flight-1.85)/4.05),b=sat((flight-4.35)/6.05);
        const double dissolve=a*a*(3-2*a),wideShot=b*b*(3-2*b);
        const V lead=Route(flight,0);
        V wideCentre=West+V(-.18,1.16,3.9-.87*wideShot);
        focus=FMath::Lerp(lead+V(-.39,0,-.04),wideCentre,dissolve);
        width=6.05+10.12*dissolve+19.63*wideShot;
        pitch=11.8+4.9*dissolve+9.29*wideShot;
        yaw=27.2-24.16*dissolve-21.84*wideShot;
    }
    FRotator rot(-pitch,yaw,0);
    double aspect=1.78;
    if(auto viewport=GetWorld()->GetGameViewport()){
        FVector2D s;viewport->GetViewportSize(s);if(s.Y>0)aspect=s.X/s.Y;
    }
    auto cam=eye->GetCameraComponent();
    double fov=photo?19.6:view?24.:29.;
    cam->SetFieldOfView(fov);
    double dist=width*FMath::Max(1.,aspect/1.78)/(2.*tan(FMath::DegreesToRadians(fov*.5)));
    eye->SetActorLocationAndRotation(World(focus)-rot.Vector()*dist*100,rot);
    // Keep the garden within a full cascade when the telephoto rig moves back.
    // Quantise distance so walking and focus adjustments do not recreate the light.
    const float reach=dist>139.?24200.f:dist>88.?18200.f:dist>52.?12200.f:8100.f;
    sun->SetDynamicShadowDistanceMovableLight(reach);
    auto& post=cam->PostProcessSettings;
    post.bOverride_DepthOfFieldEnabled=post.bOverride_DepthOfFieldFstop=post.bOverride_DepthOfFieldFocalDistance=true;
    post.bOverride_DepthOfFieldSensorWidth=post.bOverride_DepthOfFieldMinFstop=true;
    post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;post.AutoExposureApplyPhysicalCameraExposure=false;
    post.DepthOfFieldEnabled=true;
    post.DepthOfFieldMinFstop=.6f;
    post.DepthOfFieldSensorWidth=photo?FMath::Clamp(width*9.4,70.,530.):view?780.:FMath::Clamp(width*6.,62.,260.);
    post.DepthOfFieldFstop=photo?1.05f:view?1.4f:1.65f;
    if(flight>0)post.DepthOfFieldFstop=1.38f;
    double fd=photo?(dist+focusShift):(view||flight>0)?dist:dist+((player+Z(1.08)-focus)|rot.Vector());
    post.DepthOfFieldFocalDistance=FMath::Max(200.,fd*100.);
    bool clearFrame=view||ferry>0||flight>0||town.crossing>0||town.seated;
    for(UMaterialInstanceDynamic* mat:seasonMats){
        if(!mat)continue;
        auto param=[&](FName key,V p){mat->SetVectorParameterValue(key,C(p.X,p.Y,p.Z));};
        param(TEXT("PlayerLoc"),clearFrame?Z(50000):World(player+Z(1.04)));
        param(TEXT("CatLoc"),clearFrame?Z(50000):World(pet+Z(.48)));
        param(TEXT("EyeLoc"),eye->GetActorLocation());
    }
    // Feather the approach to the hexagonal eaves and ease the transition over time.
    double d=gap(player,Hall);
    double t=sat((3.95-d)/1.53);
    double wanted=t*t*(3.-2.*t);
    roofFade=view?0.:FMath::Lerp(roofFade,wanted,1.-exp(-dt*10.));
    Surface(TEXT("Tile"))->SetVectorParameterValue(TEXT("Veil"),C(roofFade,0,0));
    Reflect(dt,aspect);
}
#include "InputKeyEventArgs.h"
void AIsleHUD::StudioTest(){
    ++frame;
    auto snap=[](const TCHAR* name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(FString(name)+TEXT(".png"))),true,false);};
    if(frame==165)snap(TEXT("GardenV3"));
    for(int i=1;i<=4;i++){
        if(frame==128+i*50){Preset(i);cameraHelp=0;}
        if(frame==166+i*50)snap(*FString::Printf(TEXT("Still%d"),i));
    }
    if(frame==373){Preset(1);cameraHelp=0;weather=3;}
    if(frame==460)snap(TEXT("Glow"));
    if(frame==465){Preset(3);cameraHelp=0;weather=1;}
    if(frame==555)snap(TEXT("Shower"));
    if(frame==562){Preset(1);cameraHelp=0;weather=2;}
    if(frame==641)snap(TEXT("Dawn"));
    if(frame==654){Preset(1);cameraHelp=0;weather=4;}
    if(frame==731)snap(TEXT("Winter"));
    if(frame==744){Preset(5);weather=0;cameraHelp=0;}
    if(frame==842)snap(TEXT("Pond"));
    if(frame==854){photo=false;view=false;angle=0;zoom=36;}
    auto tap=[&](int at,FKey key,int hold=1){
        if(frame!=at&&frame!=at+hold)return;
        bool press=frame==at;
        GetOwningPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),key,press?IE_Pressed:IE_Released,press?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    tap(870,EKeys::P);tap(882,EKeys::Two);tap(893,EKeys::Up,8);tap(904,EKeys::Left,6);
    if(frame==916&&photo&&framePreset==2&&tilt>24&&focusShift<-.69)testMask|=1;
    tap(922,EKeys::F);tap(956,EKeys::P);
    if(frame==954&&savedPhoto)testMask|=2;
    if(frame==978&&!photo&&!view)testMask|=4;
    static double t0=0,withMirror=0;
    if(frame==1010)t0=FPlatformTime::Seconds();
    if(frame==1170){withMirror=FPlatformTime::Seconds()-t0;}
    if(frame==1200)t0=FPlatformTime::Seconds();
    if(frame==1360){
        double base=FPlatformTime::Seconds()-t0;
        FString result=FString::Printf(TEXT("camera_mask=%d materials=%d reflected_ms=%.2f paused_ms=%.2f"),testMask,surfaces.Num(),withMirror*1000./160,base*1000./160);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("StudioResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("STUDIO %s"),*result);
        FPlatformMisc::RequestExit(false);
    }
}

void AIsleHUD::OcclusionTest(){
    ++frame;
    auto shot=[](const TCHAR* name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(FString(name)+TEXT(".png"))),true,false);};
    auto place=[this](V pos,double yaw,double width){
        player=floorAt(pos);pet=floorAt(pos+V(.95,-.34,0));angle=yaw;zoom=width;direction=0.;catDir=0.;
        trail.Reset();trail.Add(player);
    };
    if(frame==1)place(V(0,-1.22,0),36,15.5);
    if(frame==210)shot(TEXT("Steps"));
    if(frame>212&&frame<=273)Move(V(0,.086,0));
    if(frame==248)shot(TEXT("Threshold"));
    if(frame==336){shot(TEXT("Pavilion"));if(roofFade>.97&&gap(player,Hall)<.2)testMask|=1;}
    if(frame==342){angle=-143;zoom=13;}
    if(frame==401)shot(TEXT("Reverse"));
    if(frame==412){angle=0;zoom=29;}
    if(frame==467)shot(TEXT("Distant"));
    if(frame==475)view=true;
    if(frame==545){shot(TEXT("Overview"));if(roofFade<.001)testMask|=2;}
    if(frame==552){view=false;place(V(-6.7,4.52,0),0,15);}
    if(frame==621)shot(TEXT("Branches"));
    if(frame==626)place(V(-5.3,6.08,0),-6,14);
    if(frame==704)shot(TEXT("Trunk"));
    if(frame==711)place(Hall,36,15.5);
    if(frame>760&&frame<=822)Move(V(0,-.086,0));
    if(frame==880){shot(TEXT("Exit"));if(roofFade<.01)testMask|=4;}
    if(frame==885){
        FString result=FString::Printf(TEXT("transition_mask=%d"),testMask);
        FFileHelper::SaveStringToFile(result,*(FPaths::ProjectSavedDir()/TEXT("VeilResult.txt")));
        UE_LOG(LogTemp,Display,TEXT("VEIL %s"),*result);
        FPlatformMisc::RequestExit(false);
    }
}
