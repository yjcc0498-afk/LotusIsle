#include "Isle.h"
#include "World/IsleWorld.h"
#include "NPC/Households.h"
#include "Garden.h"

FString AIsleHUD::ShopAction() const{
    if(!InsideShop())return {};
    if(River::Rooms::Side(player)<0&&Neighbours::Resting(*countryside->Album))return TEXT("染坊歇业  ·  看看留条");
    if(!River::Rooms::NearWork(player))return TEXT("细看桌上的旧物");
    return River::Rooms::Side(player)>0?TEXT("温一壶茶"):TEXT("拓印草木纹样");
}

void AIsleHUD::EnterShop(){
    using namespace Neighbours;
    auto& b=*countryside->Album;
    const bool tea=River::Rooms::Side(player)>0;
    const FString room=tea?TEXT("东岸   ·   桂花茶铺"):TEXT("西岸   ·   溪云染坊");
    const int was=b.Rumors;
    if(!tea&&Resting(b)){
        b.Rumors|=News;
        Say(room,TEXT("柜上压着一张歪歪扭扭的字条。「这两日身上发冷，歇业。取布的客人，请到门口唤我一声。」"));
    }else if(!River::Rooms::NearWork(player)){
        Say(room,tea?(b.Rumors&Brewed?TEXT("杯底还沾着两粒桂花。阿夏说，沿河北上，翻过竹岭，漫山花开时连泉水都是甜的。"):
            TEXT("竹简里夹着一张茶方。「先烫盏，再投叶。听见水滚第二声便收火。」北窗边的炉火正旺。")):
            b.Rumors&Dyed?TEXT("蓝布叠得整整齐齐。最下面那块，叶脉间藏着一对小小的鹿角。"):
            TEXT("染谱里夹着一片晒干的叶子。「湿叶捶印，风干见青。」北窗旁的蓝缸还泛着细泡。"));
    }else{
        const auto q=River::Rooms::Work(tea?1:-1)-player;
        direction=atan2(q.X,q.Y);
        b.Rumors|=tea?Brewed:Dyed;
        Sound(tea?TEXT("Splash"):TEXT("Harvest"));
        Say(room,tea?(b.Keepsakes&Isles::Bit(Isles::ERegion::Flowers)?
            TEXT("把百花谷带回的花香也拢进茶里。栗子循着热气，挨到了你的膝边。"):
            TEXT("水响了两声。揭开壶盖，桂花落进青瓷盏，窗外一只燕子飞过。")):
            b.Rumors&Delivered?TEXT("阿砚留下了那片包药的竹叶。轻轻一捶，白布上浮出一道道细密的叶脉。"):
            TEXT("抬起布角，水珠顺着叶脉滑落。好一块清清爽爽的草木蓝。"));
    }
    if(was!=b.Rumors)countryside->Commit();
}
