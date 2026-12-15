#include "Isle.h"

// Select one suite before ANY persistent system is initialized. Every QA
// switch goes through the same gate, including release checks without logs.
void AIsleHUD::PrepareChecks(){
    struct FMode { const TCHAR* flag; bool* active; };
    const FMode modes[]={
        {TEXT("WalkTest"),&walkTest},{TEXT("LifeTest"),&lifeTest},
        {TEXT("StudioTest"),&studioTest},{TEXT("VeilTest"),&occlusionTest},
        {TEXT("EgretTest"),&westTest},{TEXT("RiverTest"),&riverTest},
        {TEXT("TrailTest"),&trailTest},{TEXT("LoopTest"),&loopTest},
        {TEXT("PortraitTest"),&portraitTest},{TEXT("LifeStoryTest"),&lifeStoryTest},
        {TEXT("ShoreTest"),&shoreTest},{TEXT("PoseTest"),&poseTest},
        {TEXT("PolishTest"),&polishTest}
    };
    for(auto& mode:modes)if(FParse::Param(FCommandLine::Get(),mode.flag)){
        testing=true;
        *mode.active=true;
        break;
    }
}

void AIsleHUD::RunChecks(){
    if(lifeTest)RunLifeTest();
    if(studioTest)StudioTest();
    if(occlusionTest)OcclusionTest();
    if(westTest)WestTest();
    if(riverTest)TownTest();
    if(trailTest)TrailTest();
    if(loopTest)LoopTest();
    if(lifeStoryTest)LifeStoryTest();
    if(portraitTest)PortraitTest();
    if(shoreTest)ShoreTest();
    if(poseTest)PoseTest();
    if(polishTest)PolishTest();
}
