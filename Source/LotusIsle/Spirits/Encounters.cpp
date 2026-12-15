#include "World/IsleWorld.h"
#include "Garden.h"
#include "Puzzles/Waterworks.h"

using namespace Isles;
using namespace Garden;

V UIsleWorld::Subject() const{
    const double life=Event.time;
    V p=Event.location;
    switch(Area){
        case ERegion::Bamboo:return p+Z(1.4);
        case ERegion::Flowers:return p+Z(1.54);
        case ERegion::Stars:return Isles::At(Area,2.*sin(life*.34),7.9+.67*cos(.73*life),.89+.32*sin(1.61*life)-1.38*exp(-life));
        case ERegion::Frost:return p+V(.54,.44,.83);
        case ERegion::Temple:return p+V(3.61*cos(life*.56),-5.34+2.37*sin(life*.56),5.54+.35*sin(life*1.12));
        case ERegion::Sea:return Isles::At(Area,1.45+2.68*sin(life*.48),8.47+.32*cos(life*.57),.32+.09*sin(2*life));
        default:return p+Z(1.);
    }
}

FString UIsleWorld::Prompt(int i) const{
    const auto& b=*Album;
    if(i<0||!Wild(Area))return {};
    if(i==SiteCount(Area)-1){
        if(Event.visible)return Knows(b.Keepsakes)?TEXT("重读传说"):TEXT("拾起")+Here().Keepsake;
        return Area==ERegion::Bamboo?TEXT("辨认山神庙旧碑"):Area==ERegion::Flowers?TEXT("听蜂巢"):
            Area==ERegion::Stars?TEXT("俯看水面"):Area==ERegion::Frost?TEXT("试一试泉温"):
            Area==ERegion::Temple?TEXT("读莲灯上的字"):TEXT("听灯塔里的回声");
    }
    if(Area==ERegion::Bamboo){
        if(i<3)return Sky.Dawn()&&!Sky.rain?TEXT("端详青蹄印"):TEXT("看溪边的浅痕");
        return b.bWheel?TEXT("听竹槽中的水声"):TEXT("转动引水竹槽");
    }
    if(Area==ERegion::Flowers){
        const TCHAR* flowers[]={TEXT("金盏"),TEXT("山丹"),TEXT("桔梗")};
        return FString((b.Blooms&(1<<i))?TEXT("轻嗅"):(b.Seedlings&(1<<i))?TEXT("浇灌"):TEXT("播种"))+flowers[i];
    }
    if(Area==ERegion::Stars)return Ripe()?TEXT("看星图"):TEXT("转动星盘");
    if(Area==ERegion::Frost)return TEXT("看雪里的小爪印");
    if(Area==ERegion::Temple)return FString::Printf(TEXT("鸣钟   ·   %d 瓣莲"),i==2?1:i+2);
    return Sky.LowTide()?TEXT("拾起海螺听潮"):TEXT("看水线");
}

FResponse UIsleWorld::Observe(V p){
    int i=Nearest(p);
    auto& b=*Album;
    if(i<0)return {TEXT("栗子的耳朵动了动。按 F 看它往哪儿瞧。")};
    if(i==SiteCount(Area)-1){
        if(Event.visible){
            if(Knows(b.Keepsakes))return {Here().Memory};
            b.Keepsakes|=Bit(Area);b.Display=int(Area);
            return {TEXT("得到「")+Here().Keepsake+TEXT("」  ·  已放在听荷屿石阶西侧。"),"Harvest",true};
        }
        return {Hint()};
    }
    const int bit=1<<i;
    switch(Area){
    case ERegion::Bamboo:
        if(i<3){
            if(!Sky.Dawn()||Sky.rain)return {TEXT("泥里有半片竹叶。晨雾来的时候，再看看这里。")};
            if(b.Hooves&bit)return {TEXT("蹄印泛着温润的光，旁边还有一点水。")};
            b.Hooves|=bit;
            return {b.Hooves==7?TEXT("三处青痕在雾里连成一线，尽头是水车。"):
                FString::Printf(TEXT("青蹄印   ·   %d / 3   细细的水线指向上游。"),FMath::CountBits(uint32(b.Hooves))),"ReedNote",true};
        }
        if(b.bWheel)return {TEXT("水从叶脉一样的纹路中流过。清晨能听见铃声。"),"SpringNote"};
        Turn(b.Chutes,i-3);
        if(Flow(b.Chutes)==3){
            b.bWheel=Sky.afterRain||Sky.rain;
            return {b.bWheel?TEXT("水车转起来了，树林深处传出一声清响。"):TEXT("三槽已通。这里还缺一场山雨。"),"Chime",true};
        }
        return {(Aligned(b.Chutes,true)&(1<<(i-3)))?TEXT("两道白色刻线对齐了。"):TEXT("竹槽歪着，水会从侧边漏走。"),"Splash",true};
    case ERegion::Flowers:
        if(b.Blooms&bit)return {TEXT("花里藏着细细的嗡鸣。"),"ReedNote"};
        if(b.Seedlings&bit){
            b.Blooms|=bit;
            return {TEXT("井水浇透了土，花瓣一层层舒展开来。"),"Splash",true};
        }
        b.Seedlings|=bit;
        return {TEXT("播好了。再按 E 浇水，也可等一场细雨。"),"Harvest",true};
    case ERegion::Stars:
        if(Ripe())return {TEXT("北辰已明，今夜星河会落进水里。")};
        Turn(b.Dials,i);
        return {Ripe()?TEXT("三道星光汇在湖心。等晴夜，静下来看水。"):
            Aligned(b.Dials,false)&bit?TEXT("针脚指北，星光落在了刻度上。"):TEXT("金针偏离了北边的白点。"),"Chime",true};
    case ERegion::Frost:
        if(b.Prints>i)return {TEXT("暖乎乎的脚印像一朵小梅花。")};
        if(b.Prints<i)return {TEXT("脚印从别处延伸过来。让栗子找找前面的痕迹。")};
        ++b.Prints;
        return {Ripe()?TEXT("石头后面飘起水汽。顺着它去看看。"):TEXT("雪里夹着一点白绒，脚印继续往山上去了。"),"ReedNote",true};
    case ERegion::Temple:{
        Event.bell=i;Event.lastNote=Elapsed;
        const FName notes[]={"BellMid","BellHigh","BellLow"};
        if(Ripe())return {TEXT("钟声一层层回到大殿，檐下的莲灯摇了摇。"),notes[i]};
        int before=b.Bells;
        Strike(b.Bells,i);
        return {Ripe()?TEXT("三声相和，灯火沿石阶次第亮起。"):before<b.Bells?
                TEXT("风接住了余音。找花瓣再多一片的钟。"):TEXT("钟声消散了。山门上画着一、二、三瓣莲。"),notes[i],true};
    }
    case ERegion::Sea:
        if(!Sky.LowTide())return {TEXT("水淹过了沙纹。清晨或薄暮潮水会退下去。")};
        if(b.Shells&bit)return {TEXT("把螺壳放回原处，还能听见浪声。"),"SpringNote"};
        b.Shells|=bit;
        return {Ripe()?TEXT("三处潮音齐了。中岛旧灯塔在回应。"):TEXT("一声潮音   ·   把海螺轻轻放回沙上。"),i==0?FName("ReedNote"):FName("SpringNote"),true};
    default:return {};
    }
}

bool UIsleWorld::CanMeet() const{
    if(!Wild(Area)||!Ripe())return false;
    switch(Area){
    case ERegion::Bamboo:return Sky.Dawn()&&!Sky.rain;
    case ERegion::Flowers:return !Sky.Dark()&&!Sky.rain;
    case ERegion::Stars:return Sky.Dark()&&!Sky.rain;
    case ERegion::Sea:return Sky.LowTide();
    default:return true;
    }
}
FResponse UIsleWorld::Update(double dt,V p,bool walking,bool freeze){
    Elapsed+=dt;
    if(!Wild(Area)||freeze)return {};
    FResponse out;
    auto& b=*Album;
    if(Area==ERegion::Bamboo&&b.bWheel)Event.wheel+=dt*(Sky.rain?1.16:.71);
    if(Area==ERegion::Flowers&&Sky.rain){
        for(int i=0;i<3;i++)if((b.Seedlings&~b.Blooms)&(1<<i)){
            Event.plantTime[i]+=dt;
            if(Event.plantTime[i]>3.6){
                b.Blooms|=1<<i;
                out={TEXT("雨滴落进花坛，一朵小花开了。"),"Harvest",true};
            }
        }
    }
    const V seat=Site(Area,SiteCount(Area)-1);
    const bool calm=!walking&&gap(p,seat)<3.8;
    Event.quiet=calm?Event.quiet+dt:0.;
    if(!CanMeet()){
        Event.visible=false;Event.time=Event.quiet=Event.motion=0.;
        return out;
    }
    if(!Event.visible){
        const bool near=Area==ERegion::Bamboo?gap(p,Site(Area,5))<6.15||gap(p,seat)<3.7:
            Area==ERegion::Stars?Event.quiet>=3.:gap(p,seat)<5.35;
        if(!near)return out;
        Event.visible=true;Event.time=.001;
        b.Encounters|=Bit(Area);
        out={Here().Legend+TEXT("   ·   ")+
            (Area==ERegion::Bamboo?TEXT("它回头看了你一眼，慢慢走向北桥。"):TEXT("风静了。靠近，或按 P 留一张相片。")),"Home",true};
    }
    Event.time+=dt;
    if(Area==ERegion::Bamboo){
        // The deer waits for the traveller, even if they turn back or take a photo.
        static const V path[]={{2.79,2.58,0},{4.72,5,0},{4.95,10,0},{-.6,10,0},{-5.1,10,0},{-8.65,13.71,0}};
        if(Event.time>1.52&&Event.motion<5.){
            V at=Event.location;
            if(gap(p,at)<7.8){
                int k=int(Event.motion);
                Event.motion=FMath::Min(5.,Event.motion+dt*1.72/gap(path[k],path[k+1]));
            }
        }
        int j=FMath::Min(4,int(Event.motion));
        Event.location=floorAt(Isles::Origin(Area)+FMath::Lerp(path[j],path[j+1],Event.motion-j));
        if(gap(p,seat)<2.5&&gap(p,Event.location)>7.){Event.motion=5.;Event.location=floorAt(seat);}
    }else Event.location=floorAt(seat);
    return out;
}
