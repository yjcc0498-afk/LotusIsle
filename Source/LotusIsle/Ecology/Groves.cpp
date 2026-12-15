#include "World/LandscapeArt.h"

namespace Isles {
using namespace Garden;
void FScene::Bamboo(V root,double scale){
    for(int j=0;j<4;j++){
        double a=j*1.571+Random(-.31,.31),s=scale*Random(.76,1.25);
        V p=root+R(a,.25+.17*j)-Z(.42),tilt=R(a,.06+.049*j);
        C skin=ink(j%2?0x62914b:0x507742);
        V up=(tilt+Z(1.))*s;
        for(int i=0;i<11;i++){
            V q=p+up*(i*.643);
            double u=(.102-.0042*i)*s;
            wall.tube(q,q+up*.653,u,u*.95,tint(skin,.88+i*.025),6);
            wall.tube(q,q+up*.041,u*1.14,u*1.14,ink(0x9aad54),6);
            if(i<3||i%2!=j%2)continue;
            V side=R(i*2.4+j*1.17,s);
            V t=q+side*1.12+up*.65;
            wall.tube(q,t,.026,.009,skin,4);
            for(int k=0;k<14;k++){
                V stem=FMath::Lerp(q,t,.25+.75*(k%7)/6.);
                double b=k*2.41+a;
                V d=R(b,s*Random(.48,.87)),e=R(b+PI/2,s*.086);
                V mid=stem+d*.45+Z(.114*s),tip=stem+d+Z(Random(-.28,.32)*s);
                C c=ink(k%3?0x488647:0x87ae42);
                leaves.face(stem,mid-e,tip,mid+e,tint(c,Random(.74,1.12)),1.37);
            }
        }
    }
}
void FScene::Fir(V root,double s){
    root-=Z(.32);
    timber.tube(root,root+Z(7.42*s),.27*s,.036*s,ink(0x563529),9);
    for(int j=0;j<9;j++){
        double width=(2.04-.182*j)*s;
        V at=root+Z((1.14+j*.687)*s);
        for(int k=0;k<9;k++){
            double a=k*.698+j*2.39;
            V d=R(a,width*Random(.76,1.17)),b=R(a+1.57,width*.417);
            V tip=at+d+Z(Random(-.48,.18)*s);
            V mid=at+d*.6+Z(.26*s);
            if(j%2==0)timber.tube(at,tip,.052*s,.014*s,ink(0x714a3a),4);
            for(int layer=0;layer<2;layer++){
                C c=layer?ink(0xd1e4ef):ink(0x23493c);
                V z=Z(layer*.117*s);
                V crown=at+Z(1.29*s)+z;
                V end=tip+z-d*(.082*layer);
                leaves.face(crown,mid-b+z,end,mid+z,tint(c,.88),1.1);
                leaves.face(crown,mid+z,end,mid+b+z,c,1.1);
            }
        }
    }
}
void FScene::Palm(V root,double s){
    V d=R(Random(0.,6.28),s*1.08);
    auto trunk=[&](double t){return root+d*sin(t*1.65)+Z((t*5.25-.23)*s);};
    for(int j=0;j<17;j++){
        V a=trunk(j/17.),b=trunk((j+1)/17.);
        timber.tube(a,b,.208*s,.177*s,ink(0x9a643a),8);
        timber.tube(a,FMath::Lerp(a,b,.2),.213*s,.224*s,ink(0x74462d),8);
    }
    V top=trunk(1.);
    for(int j=0;j<13;j++){
        double a=j*2.4,len=s*Random(2.17,3.38);
        V u=R(a,len),w=R(a+1.571,len*.184);
        auto spine=[&](double t){return top+u*t+Z(s*(2.92*t-(2.31+(j%4)*.59)*t*t));};
        for(int k=0;k<14;k++){
            double t=k/14.;
            V q=spine(t),n=spine(t+.0714);
            leaves.tube(q,n,.033*s,.027*s,ink(0xb6ab39),4);
            for(int i:{-1,1}){
                V side=w*i*sin(PI*(t+.036))*Random(.79,1.2)+u*.26-Z(.25*s);
                leaves.face(q,n,n+side,q+side*.86,ink(j%2?0x498041:0x648b2f),1.32);
            }
        }
    }
    for(int j=0;j<4;j++)wall.ball(top+R(j*1.57,.251*s)-Z(.16*s),V(.216,.216,.29)*s,ink(0x997439),8);
}
void FScene::Maple(V root,double s){
    V fork=root+V(.27,0,2.76)*s;
    timber.tube(root-Z(.48),fork,s*.31,s*.18,ink(0x4b3427),9);
    for(int j=0;j<9;j++){
        double a=j*2.4;
        V arm=fork+R(a,s*Random(.74,1.6))+Z(s*(j*.265-.18));
        timber.tube(fork-Z(.55*s),arm,.164*s,.085*s,ink(0x653925),7);
        for(int b=0;b<3;b++){
            V twig=arm+R(a+b*.78-.83,s*Random(.61,1.49))+Z(.57*s);
            timber.tube(arm,twig,.079*s,.018*s,ink(0x593b22),5);
            C c=ink((j+b)%4==0?0xe99523:(j+b)%4==1?0xcf4320:(j+b)%4==2?0xad361d:0xe76817);
            for(int k=0;k<71;k++){
                double u=k*2.4;
                V at=twig+R(u,s*Random(.05,1.13))+Z(s*Random(-.32,.41));
                V d=R(u,s*Random(.132,.33)),w=R(u+1.57,s*.112);
                leaves.face(at-d,at-w,at+d-Z(.097*s),at+w,tint(c,Random(.47,1.26)),1.27);
            }
        }
    }
}
}
