#include "Isle.h"
#include "World/IsleWorld.h"
#include "NPC/Households.h"

void AIsleHUD::AdvanceTime(bool manual){
    auto& w=*countryside;
    auto& m=town.memory;
    if(manual)w.ClockTime=0.;
    const bool shore=!InTown()&&!InField();
    const bool closed=Neighbours::Resting(*w.Album);
    // The two original islands keep their five sky presets. A time change
    // also advances the river's calendar, preserving an unfinished dye job.
    m.Advance(shore?m.cloth==River::ECloth::InRain:weather==1,closed);
    if(InTown())TownWeather();
    else{
        SaveTown();
        if(shore){
            night=m.Dark();
            weather=night?0:m.hour==River::EHour::Morning?2:m.hour==River::EHour::Sunset?3:0;
        }else FieldWeather();
    }
    if(Neighbours::OnCalendar(*w.Album,m))w.Commit();
    hint=0;
    Sound(TEXT("ReedNote"));
    if(manual){
        if(InTown()&&m.cloth==River::ECloth::GiftReady&&m.Dark()&&!Neighbours::Resting(*w.Album))
            Notice(TEXT("茶铺的蓝帘挂起来了，去见见阿砚吧。"));
        else if(InTown()&&m.Dark())Notice(TEXT("两岸灯火次第亮起。"));
        else{
            const TCHAR* hours[]={TEXT("清晨"),TEXT("午后"),TEXT("薄暮"),TEXT("灯夜")};
            Notice(FString::Printf(TEXT("第 %d 日   ·   %s"),m.day,hours[int(m.hour)]));
        }
    }
}
