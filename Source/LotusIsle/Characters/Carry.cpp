#include "Isle.h"
#include "Garden.h"

void AIsleHUD::PutDown(){
    using namespace Garden;
    if(!Carrying())return;
    catMode=ECatAction::Follow;catTime=sleepClock=0.;
    pet=player;
    for(int k=0;k<14;k++){
        const V q=floorAt(player+R(-heroHeading+k*2.4,.93));
        if(!valid(q)||fabs(q.Z-player.Z)>.31)continue;
        pet=q;break;
    }
    trail.Reset();trail.Add(player);catDir=heroHeading;
}
void AIsleHUD::HoldCat(){
    using namespace Garden;
    if(afloat||Busy()||cast>0||town.seated)return;
    if(Carrying()){
        PutDown();Notice(TEXT("栗子轻轻跳回地上。"));return;
    }
    if(gap(pet,player)>1.71){Notice(TEXT("等栗子走近再抱它吧。"));return;}
    catMode=ECatAction::Carry;catTime=0.;sleepClock=0.;petFrom=pet;
    trail.Reset();hint=0.;gathering=0.;
    Sound(TEXT("Purr"));Notice(TEXT("栗子窝在你臂弯里。再按 E 选择放下它。"));
}
