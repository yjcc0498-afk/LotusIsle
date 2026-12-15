#pragma once
#include "World/Routes.h"
#include "RiverTown.h"

namespace Angling {
enum class EPhase : uint8 { Idle, Casting, Waiting, Bite, Fighting, Landing, Escaped };
// All timing and rewards use elapsed seconds. Input controls line tension.
struct FFight {
    EPhase Phase=EPhase::Idle;
    double Time=0.,Tension=.35,Progress=0.,Risk=0.,Surge=0.,ResultTime=0.;
    void Begin(){*this=FFight();Phase=EPhase::Casting;}
    void Reset(){*this=FFight();}
    bool Strike(){if(Phase!=EPhase::Bite)return false;Phase=EPhase::Fighting;Time=0.;return true;}
    void Step(double dt,bool reeling){
        if(Phase!=EPhase::Fighting)return;
        Time+=dt;
        Surge=.5+.5*sin(Time*2.7+.65*sin(Time*.83));
        Tension=FMath::Clamp(Tension+dt*(reeling?.24+.33*Surge:-.34+.12*Surge),0.,1.);
        const bool safe=Tension>.2&&Tension<.8;
        Progress=FMath::Clamp(Progress+dt*(safe?(reeling?.165:.026):-.035),0.,1.);
        Risk=FMath::Clamp(Risk+dt*(Tension>=.88||Tension<=.07?1.:-.85),0.,2.);
        if(Progress>=1.){Phase=EPhase::Landing;ResultTime=1.3;}
        else if(Risk>=1.65||Time>35.){Phase=EPhase::Escaped;ResultTime=1.2;}
    }
};
struct FWater {
    const TCHAR* Fish;
    const TCHAR* Habitat;
    const TCHAR* Observation;
    int Color;
};
inline constexpr FWater Diary[]={
    {TEXT("小银鱼"),TEXT("听荷屿 · 晴昼"),TEXT("迎光转身时，鱼群像一把碎银。"),0xbad9db},
    {TEXT("荷花鲫"),TEXT("听荷屿 · 雨中"),TEXT("下雨时游到浮叶下，追落水的小虫。"),0xe99069},
    {TEXT("月鳞鲤"),TEXT("听荷屿 · 灯夜"),TEXT("灯影过处，长须间闪出一弯月。"),0xf8c04c},
    {TEXT("桃花鳜"),TEXT("栖鹭洲 · 东栈桥"),TEXT("在落花下潜伏，背上有树影般的斑纹。"),0xacca71},
    {TEXT("柳叶鳊"),TEXT("枕溪镇 · 船上"),TEXT("贴着石岸伴舟，船歇才肯近前。"),0x78a6bd},
    {TEXT("竹节鱼"),TEXT("青竹坞 · 溪边"),TEXT("逆着竹叶漂去的方向，一寸寸上溯。"),0x76c2a5},
    {TEXT("胭脂鳑鲏"),TEXT("百花谷 · 池畔"),TEXT("花房侧的浅水里，鳞色随日影转红。"),0xd9788f},
    {TEXT("星点鳟"),TEXT("星落湖 · 长栈桥"),TEXT("尾鳍深蓝，星光落在脊背上。"),0x749ddd},
    {TEXT("金线鲷"),TEXT("南海群岛 · 沙岸"),TEXT("潮水一动，金线便在礁间穿梭。"),0xe9aa55}
};
inline constexpr int Count=UE_ARRAY_COUNT(Diary);
inline constexpr int AllFish=(1<<Count)-1;
int Species(Isles::ERegion region,bool rainy,bool dark);
bool CastFrom(FVector p,double& heading);
FVector School(int index,double t,FVector source,double disturbance,double wet);
}
