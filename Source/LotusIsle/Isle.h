#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Components/PoseableMeshComponent.h"
#include "RiverTown.h"
#include "World/Routes.h"
#include "Characters/TravelPose.h"
#include "Life/Angling.h"
#include "Save/IsleArchive.h"
#include "Isle.generated.h"

UCLASS()
class UHanfuRig : public UPoseableMeshComponent {
    GENERATED_BODY()
public:
    void Dress(const TCHAR* asset);
    void Pose(double time,double step,double speed,double bow,bool rod,double paddle,double gesture=0.,bool seated=false,bool liftHat=false,const FTravelPose* gait=nullptr);
    int JointCount() const {return BoneSpaceTransforms.Num();}
private:
    TArray<FTransform> bindLocal;
    TArray<FQuat> restAxes;
    TMap<FName,int> joints;
    double flutter=0,velocity=0,lastTime=0;
};

enum class ECatAction { Follow, Stroke, Eat, Nuzzle, Sleep, Carry };
struct FBed {
    int state=0;
    double growth=0;
};

UCLASS()
class AIsleMode : public AGameModeBase {
    GENERATED_BODY()
public:
    AIsleMode();
};
class UProceduralMeshComponent;
class ACameraActor;
class UDirectionalLightComponent;
class UPointLightComponent;
class USoundWave;
struct FCompositeFont;
UCLASS()
class AIsleHUD : public AHUD {
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    virtual void Tick(float dt) override;
private:
    using V=FVector;
    FIsleArchive archive;
    void InitArchive();
    void PauseArchive();
    bool ArchiveInput();
    void DrawArchive(float width,float height,float scale);
    void ArchivePage(FIsleArchive::EPage page=FIsleArchive::EPage::Main);
    void RefreshArchive();
    bool OpenArchive(int index);
    bool WriteArchive(bool manual);
    void ArchiveConfirm();
    void ReturnHome();
    void PlaceTownsfolk();
    FString GardenState() const;
    void RestoreGarden(const FString& state);
    void ArchiveTest(int age);
    using Mesh=UProceduralMeshComponent;
    Mesh *cat=nullptr,*roof=nullptr,*glints=nullptr,*swim=nullptr,*lamps=nullptr;
    Mesh *bells[3]={};
    UHanfuRig *hero=nullptr,*folk[2]={};
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> seasonMats;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> water;
    UPROPERTY() TObjectPtr<class UAudioComponent> drops;
    class UExponentialHeightFogComponent* haze=nullptr;
    Mesh *skiff=nullptr,*tool=nullptr,*farm=nullptr,*spray=nullptr,*flakes=nullptr,*pulse=nullptr;
    V boatPos={-10,-13.75,0};
    double boatDir=PI,boatSpeed=0,paddlePhase=0;
    bool afloat=false,journal=false,nuzzled=false;
    int weather=0,fishBag=1,herbs=0,bond=0,rank=0,harvests=0;
    double rain=0,mist=0,dusk=0,snow=0,sleepClock=0,catTime=0,cast=0,bite=0,walkWeight=0;
    ECatAction catMode=ECatAction::Follow;
    V petFrom=V::ZeroVector;
    FTravelPose pose;
    double gathering=0.;
    bool Carrying() const {return catMode==ECatAction::Carry;}
    void PutDown();
    void HoldCat();
    FBed beds[3];
    double respawn[6]={};
    int wild=-1,plot=-1,hook=-1;
    double disturbance=0.;
    Angling::FFight angling;
    void UpdateFishing(double dt);
    void LandFish();
    void CancelFishing(bool escaped=false);
    void DrawFishing(float width,float height,float scale);
    bool helpOpen=false,actionsOpen=false;
    int helpPage=0,actionCursor=0,actionTop=0;
    static constexpr int VisibleChoices=4;
    friend struct FIsleCanvas;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<class UTexture2D>> jade;
    void LoadJade();
    void DrawCornerInfo(float width,float height,float scale);
    void DrawSpeech(float width,float height,float scale);
    void DrawBookFrame(float width,float height,float scale);
    void DrawActionList(float width,float height,float scale);
    void BookPointer(bool show);
    bool BookTabs();
    void BookClick(double px,double py,int sx,int sy);
    TArray<int> actionChoices;
    void OpenActions();
    void ChooseAction(int action);
    bool AuxiliaryInput();
    void DrawAuxiliary(float width,float height,float scale);
    void DrawInventory(float width,float height,float scale);
    void FishDiary(float width,float height,float scale);
    bool onPier=false;
    bool lifeTest=false,walkTest=false,shoreTest=false,poseTest=false;
    void ShoreTest();
    void PoseTest();
    void PrepareChecks();
    void RunChecks();
    int testMask=0;
    void InitLife();
    void UpdateLife(double dt);
    void LifeInput(double dt);
    void UpdateCat(double dt);
    void Weather(double dt);
    void MakeGarden();
    void PaintLife();
    void Sail(V delta,double dt);
    void Board();
    void Tend();
    void Fish();
    void CatAction(ECatAction mode);
    void SaveLife();
    void LoadLife();
    FString LifePrompt() const;
    void RunLifeTest();
    River::FVisit town;
    UHanfuRig* neighbors[4]={};
    Mesh *linen=nullptr,*curtain=nullptr,*wildlife=nullptr,*ghost=nullptr,*tackle=nullptr,*sparkles=nullptr,*matForCat=nullptr;
    Mesh* shopRoof[2][3]={};
    bool riverTest=false,riverPage=false;
    void EnterShop();
    FString ShopAction() const;
    bool InsideShop() const {return InTown()&&River::Rooms::Inside(player)!=0;}
    bool InTown() const {return River::Inside(player);}
    bool TownDock() const {return !afloat&&FVector::DistSquared2D(player,River::Dock)<8.4;}
    void InitTown();
    void TravelTown(bool outward);
    void TownTick(double dt);
    void TownAct();
    void TownWeather();
    void LeaveSeat();
    void PaintTown();
    void SaveTown();
    void LoadTown();
    int TownNearby() const;
    V TownTarget() const;
    FString TownGoal() const;
    void RecordTownPhoto(const FString& path);
    void TownTest();
    bool Busy() const {return catMode==ECatAction::Stroke||catMode==ECatAction::Eat||catMode==ECatAction::Nuzzle;}

    bool WestSide() const {return player.X<-25&&!InField();}
    bool InField() const {return Isles::Wild(Isles::Locate(player));}
    friend class UIsleScenery;
    UPROPERTY(Transient) TObjectPtr<class UIsleWorld> countryside;
    UPROPERTY(Transient) TObjectPtr<class UIsleScenery> scenery;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> limeWash;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> lanternWash;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> landscapeAudio;
    Mesh *souvenirs=nullptr,*souvenirLight=nullptr;
    Mesh *moonTimber=nullptr,*moonRoof=nullptr,*moonLantern=nullptr,*silverSteps=nullptr;
    void MakePavilion();
    void WatchLake(double dt,bool walking);
    FName soundscape;
    bool chart=false,trailTest=false,portraitTest=false,loopTest=false,lifeStoryTest=false;
    int chartAt=0,guideRegion=-1,bookPage=0;
    bool guideActive=false;
    double guideReplan=0.,crossingDuration=4.6;
    TArray<V> guidePath;
    V guideGoal=V::ZeroVector;
    int guideArea=-1;
    int MissionRegion() const;
    V MissionTarget() const;
    FString MissionText() const;
    void UpdateGuide(double dt);
    void DrawGuide(float width,float height,float scale);
    bool ContextAction();
    bool polishTest=false;
    void PolishTest();
    double crossingTime=0.,heroHeading=PI;
    Isles::ERegion targetRegion=Isles::ERegion::Home;
    bool throughMap=false,arrived=false;
    FString pendingFrame;
    int photoRegion=-1;
    void InitTrails();
    void ApplyBookLook();
    void TravelTo(Isles::ERegion r,bool fast);
    void ArriveAt(Isles::ERegion r,bool fast);
    void TravelUpdate(double dt);
    bool TravelInput(double dt);
    void FieldAction();
    void FieldWeather();
    void AdvanceTime(bool manual);
    void PlayFieldSound(FName name);
    void FieldTick(double dt,bool walking);
    void FieldPhoto(const FString& path);
    void RefreshSouvenir();
    void DrawAtlas(float width,float height,float scale);
    V GuideTo() const;
    FString GuideLabel() const;
    FString ExitPrompt() const;
    void LifeStoryTest();
    void TrailTest();
    void LoopTest();
    void InjectKey(FKey key,bool pressed);
    void TestShot(FString name);
    void Expect(FString name,bool ok);
    void PortraitTest();
    struct FRouteChecks {
        int checks=0,passed=0,edges=0,reachable=0,stage=0,age=0,steps=0,leg=0;
        double millis=0,worst=0,previous=0;
        FString failures;
        TArray<V> path;
    } journeyQA;
    bool AtWestPier() const;
    bool FerryReady() const;
    int WestTarget() const;
    int WestNearby() const;
    void StartFerry();
    void FinishFerry();
    void WestInteract();
    void TriggerFlight();
    void IslandInput(double dt);
    void IslandAnimation();
    void SongNote(int note);
    void SaveWest();
    void LoadWest();
    void WestTest();
    bool westTest=false,westbound=false,chorus=false,returned=false,companion=false;
    int heard=0,entered=0,played=0,activeNote=-1;
    double ferry=0,flight=0,echoTime=0,ping=0;
    int savedWeather=0;
    bool wasNight=false;
    TArray<UMaterialInstanceDynamic*> flowMats;
    Mesh *springs=nullptr,*cascade=nullptr,*birds=nullptr,*stars=nullptr;
    UPROPERTY() TObjectPtr<class UAudioComponent> finale;
    bool photo=false,savedPhoto=false,studioTest=false;
    int framePreset=1;
    V subject=V::ZeroVector;
    V conversationCentre=V::ZeroVector;
    double conversationBlend=0.,conversationYaw=0.;
    double cameraHelp=0,focusShift=0,tilt=22,lensWidth=34.5;
    void Preset(int index);
    void PhotoInput(double dt);
    void StudioTest();
    void OcclusionTest();
    bool occlusionTest=false;
    double roofFade=0;
    void Habitat();
    void Lake();
    void Reflect(double dt,double aspect);
    UMaterialInstanceDynamic* Surface(const FString& name);
    UPROPERTY() TMap<FString,TObjectPtr<UMaterialInstanceDynamic>> surfaces;
    UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> reflection;
    class USceneCaptureComponent2D* mirror=nullptr;
    UDirectionalLightComponent* rim=nullptr;
    // World-space impulses carry the time they were emitted; no ripples on fast travel.
    V history[7]={};
    V dips[2]={};
    double trackTime=-1;
    bool dipped=false;
    void WaterMotion();
    double mirrorTime=0,lastYaw=0;
    V lastEye=V::ZeroVector;
    ACameraActor* eye=nullptr;
    UDirectionalLightComponent* sun=nullptr;
    TArray<UPointLightComponent*> lights;
    UPROPERTY() TMap<FString,TObjectPtr<USoundWave>> sounds;
    UPROPERTY() TObjectPtr<class UFont> canvasFont;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> cover;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> foliage;
    TSharedPtr<const FCompositeFont> font;
    Mesh* Make(const TCHAR* name=TEXT("Earth"));
    V player={0,-5.65,0},pet={-1.24,-5.74,0},focus={0,-1.2,1.85};
    TArray<V> trail;
    double seconds=0,step=0,catstep=0,zoom=36,angle=0,direction=PI,catDir=PI,twilight=0;
    float messageTime=0,animTime=0,hint=0;
    bool invited=false,done=false,view=false,menu=false,night=false,testing=false,muted=false;
    int found=0,nearby=-1,frame=0,route=0;
    FString speaker,speech,message;
    void Act();
    void Say(FString who,FString words);
    void Sound(const TCHAR* name);
    void Notice(FString msg);
    void Animate(double stride,double trot);
    void Move(V delta);
    void Camera(double dt);
    void CheckRoute();
    void SaveJourney();
};
