#include "Isle.h"
#include "World/LandscapeArt.h"
namespace Isles {
using namespace Garden;
void Souvenir(Form& solid,Form& light,ERegion r,V base,double t,double s){
    auto around=[&](double a,double d,double h){return base+R(a,d*s)+Z(h*s);};
    auto rod=[&](double a,double b,double bottom,double top,C c){
        solid.tube(base+Z(bottom*s),base+Z(top*s),a*s,b*s,c,12);
    };
    C brass=ink(0xe4b654),blue=ink(0x498eb2),jade=ink(0x419d77),cream=ink(0xffe7b0);
    rod(.39,.38,0,.09,ink(0x65392b));rod(.4,.38,.091,.118,brass);
    switch(r){
        case ERegion::Bamboo:
            for(int j=0;j<7;j++){
                double a=j*2.4;
                V d=R(a+1.57,.084*s);
                solid.face(base+Z(.112*s),around(a,.17,.42)-d,around(a,.342,.71+.21*cos(j)),around(a,.17,.42)+d,j%2?jade:ink(0x83d982));
            }
            break;
        case ERegion::Flowers:
            solid.ball(base+Z(.374*s),V(.274,.16,.274)*s,ink(0xb54646),14);
            rod(.21,.15,.53,.629,brass);
            for(int j=0;j<4;j++){
                V p=base+V((j%2?.092:-.092),-.147,(j>1?.47:.32))*s;
                light.ball(p,V(.071,.031,.104)*s,cream,8);
            }
            break;
        case ERegion::Stars:
            rod(.27,.17,.126,.29,blue);
            for(int j=0;j<27;j++)light.ball(around(j*2.4,.046+.21*sq(sin(j*2.8)),.42+.16*cos(j)),V(.041*s),ink(0x98dfff),6);
            break;
        case ERegion::Frost:
            for(int i=0;i<4;i++){
                solid.ball(around(i*1.57,.14,.347),V(.17*s),cream,11,.13);
            }
            rod(.101,.073,.44,.612,blue);break;
        case ERegion::Temple:
            rod(.21,.12,.11,.29,brass);
            for(int j=0;j<10;j++)light.ball(around(j*.628,.197,.385),V(.21,.098,.136)*s,ink(0xf68054),9,0,j*.628);
            light.ball(base+Z(.537*s),V(.071,.071,.15)*s,cream,10);break;
        case ERegion::Sea:
            rod(.031,.024,.11,.83,brass);rod(.294,.04,.71,.816,blue);
            for(int j=0;j<7;j++){
                V top=around(j*.897,.23,.712);
                V low=around(j*.897,.23,.32+.12*cos(j));
                solid.tube(top,low,.013*s,.016*s,brass,4);
                light.ball(low,V(.058,.096,.09)*s,cream,8);
            }break;
        default:break;
    }
    light.ball(base+Z(.72*s),V(.029*s),cream,6);
}
}
void AIsleHUD::RefreshSouvenir(){
    using namespace Garden;
    const auto& b=*countryside->Album;
    souvenirs->SetVisibility(b.Keepsakes!=0);souvenirLight->SetVisibility(b.Display!=0);
    if(!b.Keepsakes)return;
    Form altar,glow;
    V p=floorAt(V(-2.01,-3.57,0));
    C teak=ink(0x804926);
    for(int j:{1,-1})for(int k:{1,-1}){
        V q=p+V(j*.51,k*.28,0);
        altar.box(q+Z(.266),V(.054,.054,.362),teak);
    }
    altar.box(p+Z(.588),V(.64,.4,.067),teak);
    altar.box(p+Z(.663),V(.36,.41,.016),ink(0x25506c));
    if(b.Display)Isles::Souvenir(altar,glow,Isles::ERegion(b.Display),p+Z(.681),seconds,1.12);
    altar.send(souvenirs);
    if(b.Display)glow.send(souvenirLight);
}
