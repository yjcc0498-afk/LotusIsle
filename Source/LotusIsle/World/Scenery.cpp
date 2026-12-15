#include "World/Scenery.h"
#include "World/LandscapeArt.h"
#include "Isle.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"

using namespace Isles;
using namespace Garden;
namespace {
// Adjacent vertices on a steep bank must use one UV frame. Switching
// projection at the waterline stretches a single texel across the slope.
void BankSurface(const Form& shape,Mesh* mesh,V origin,double repeat){
    TArray<FVector2D> uv;
    TArray<FProcMeshTangent> tangent;
    uv.Reserve(shape.points.Num());tangent.Reserve(shape.points.Num());
    const V east(0.,1.,0.),south(-1.,0.,0.);
    for(int i=0;i<shape.points.Num();++i){
        const V p=(shape.points[i]-World(origin))/(100.*repeat);
        const V n=shape.normals[i];
        V u=(east-n*(east|n)).GetSafeNormal();
        if(u.IsNearlyZero())u=south;
        uv.Emplace(p.Y,-p.X);
        tangent.Emplace(u,((n^u)|south)<0.);
    }
    mesh->CreateMeshSection(0,shape.points,shape.indices,shape.normals,uv,shape.colors,tangent,false);
}
}
void UIsleScenery::Release(){
    for(auto& c:ElementsOwned)if(IsValid(c))c->DestroyComponent();
    ElementsOwned.Reset();Beacons.Reset();body=glow=mist=flow=school=nullptr;
    Loaded=ERegion::Home;
}
void UIsleScenery::Rebuild(AIsleHUD* host,ERegion r){
    if(r==Loaded)return;
    Release();Loaded=r;
    if(!Wild(r))return;
    const double start=FPlatformTime::Seconds();
    TMap<FString,UInstancedStaticMeshComponent*> meshes;
    int32 count=0;
    auto scatter=[&](FString id,FString surface,V p,V scale,double yaw,double lean){
        auto*& group=meshes.FindOrAdd(id);
        if(!group){
            const FString path=FString::Printf(TEXT("/Game/Garden/Library/SM_%s.SM_%s"),*id,*id);
            auto* model=LoadObject<UStaticMesh>(nullptr,*path);
            if(!model){UE_LOG(LogTemp,Error,TEXT("Unknown plant %s"),*id);return;}
            group=NewObject<UInstancedStaticMeshComponent>(host);ElementsOwned.Add(group);
            group->SetStaticMesh(model);group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            group->SetMaterial(0,host->Surface(surface));
            group->SetCanEverAffectNavigation(false);
        }
        group->AddInstance(FTransform(FRotator(lean,90.-yaw,0.),World(p),scale));++count;
    };
    Isles::FScene scene(r,scatter);
    scene.Build();
    for(auto& it:meshes)if(it.Value)it.Value->RegisterComponent();
    auto make=[&](const TCHAR* label){
        Mesh* m=host->Make(label);ElementsOwned.Add(m);return m;
    };
    auto mapped=[&](Form& form,const TCHAR* label,double size){
        if(!form.points.Num())return;
        auto m=make(TEXT("Earth"));m->SetMaterial(0,host->Surface(label));form.mapped(m,size);
    };
    mapped(scene.stone,TEXT("Stone"),2.15);
    mapped(scene.timber,TEXT("Wood"),2.32);
    mapped(scene.tile,TEXT("Tile"),2.28);
    auto* hill=make(r==ERegion::Sea?TEXT("BeachSand"):TEXT("Earth"));
    if(r==ERegion::Sea)scene.soil.send(hill);
    else{
        hill->SetMaterial(0,host->Surface(TEXT("Clay")));
        if(scene.bed.points.IsEmpty())scene.soil.mapped(hill,3.59);
        else BankSurface(scene.soil,hill,Origin(r),3.59);
    }
    // A camera below the waterline sees the underside of the entire terrain
    // mesh. Keep only rocks, plants and buildings in the reflected silhouette.
    if(host->mirror){
        host->mirror->HiddenComponents.RemoveAll([](const auto& item){return !item.IsValid();});
        host->mirror->HideComponent(hill);
    }
    if(!scene.shallow.points.IsEmpty()){
        auto* sand=make(TEXT("Earth"));
        sand->SetCastShadow(false);
        sand->SetMaterial(0,host->Surface(TEXT("Sand")));
        BankSurface(scene.shallow,sand,Origin(r),2.16);
        if(host->mirror)host->mirror->HideComponent(sand);
    }
    auto fill=[&](Form& form,const TCHAR* material,UMaterialInterface* custom=nullptr){
        if(!form.points.Num())return;
        auto* m=make(material);
        if(custom)m->SetMaterial(0,custom);
        form.send(m);
    };
    fill(scene.wall,TEXT("Earth"),host->limeWash);
    fill(scene.earth,TEXT("Earth"));
    fill(scene.leaves,TEXT("Earth"),host->foliage);
    fill(scene.lamps,TEXT("Earth"),host->lanternWash);
    fill(scene.water,TEXT("SpringWater"));
    if(!scene.pool.points.IsEmpty()){
        auto* pool=make(TEXT("Earth"));
        pool->SetCastShadow(false);
        pool->SetMaterial(0,host->water);
        scene.pool.send(pool);
    }
    if(!scene.bed.points.IsEmpty()){
        auto* rocks=make(TEXT("Earth"));
        rocks->SetMaterial(0,host->Surface(TEXT("Stone")));
        BankSurface(scene.bed,rocks,Origin(r),1.38);
        if(host->mirror)host->mirror->HideComponent(rocks);
    }
    if(r==ERegion::Stars){
        school=make(TEXT("Earth"));
        school->SetCastShadow(false);
        if(host->mirror)host->mirror->HideComponent(school);
    }
    for(const V& p:scene.lightPoints){
        auto* lamp=NewObject<UPointLightComponent>(host);ElementsOwned.Add(lamp);Beacons.Add(lamp);
        lamp->SetWorldLocation(World(p));lamp->SetCastShadows(false);
        lamp->SetAttenuationRadius(630);lamp->SetLightColor(C(1,.44f,.135f));
        lamp->IntensityUnits=ELightUnits::Candelas;
        lamp->SetIntensity(0);lamp->RegisterComponent();
    }
    body=make(TEXT("Earth"));glow=make(TEXT("Bloom"));mist=make(TEXT("GroundMist"));flow=make(TEXT("SpringWater"));
    glow->SetCastShadow(false);mist->SetCastShadow(false);flow->SetCastShadow(false);
    mist->SetTranslucentSortPriority(2);flow->SetTranslucentSortPriority(1);
    until=0.;
    UE_LOG(LogTemp,Display,TEXT("TRAIL BUILT region=%d instances=%d components=%d elapsed_ms=%.1f"),int(r),count,ElementsOwned.Num(),1000*(FPlatformTime::Seconds()-start));
}

void UIsleScenery::Paint(const UIsleWorld& world,V p,double dt,double dusk){
    if(!Isles::Wild(Loaded)||Loaded!=world.Area||!body)return;
    until-=dt;
    if(until>0.)return;
    until=1./32.;
    for(auto* lamp:Beacons){
        const double near=sat((39.-V::Dist2D(World(p),lamp->GetComponentLocation())*.01)/12.);
        lamp->SetIntensity(float((28.*dusk+4.5)*near));
    }
    FMotion frame(world,p);
    frame.Events();frame.Animals();frame.Weather();
    auto apply=[](Form& form,Mesh* mesh){
        const bool show=!form.points.IsEmpty();
        mesh->SetVisibility(show);
        if(show)form.send(mesh);
    };
    apply(frame.body,body);apply(frame.glow,glow);apply(frame.veil,mist);apply(frame.water,flow);
    if(school)frame.school.send(school,true);
}
