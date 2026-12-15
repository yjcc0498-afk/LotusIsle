#include "World/LandscapeArt.h"
#include "Birds.h"
#include "Animals/FieldForms.h"
#include "Ecology/LakeFish.h"
#include "World/WaterGarden.h"

namespace Isles {
using namespace Garden;
namespace {
void StarTrout(Form& fish,int i,double time){
    const V p=LakeFishAt(i,time);
    const V forward=(LakeFishAt(i,time+.035)-p).GetSafeNormal2D();
    const V side(-forward.Y,forward.X,0);
    const double size=.91-.085*(i%4);
    const double beat=time*(5.2+.37*(i%3))+i*1.84;
    auto spine=[&](double u){
        return p+forward*((.46-u)*size)+side*(size*.195*u*u*sin(beat-3.83*u));
    };
    const C back=ink(i%4==0?0xda8546:i%4==1?0xb7d6d6:0x6b9bd9);
    const C fins=ink(i%4==0?0xbc633b:0x406598);
    const C silver=ink(0xf6edc5);
    // Taper the spine, then let the two lobes of the tail lag behind it.
    const double radii[]={.024,.103,.137,.142,.128,.106,.082,.055,.036,.029};
    const int start=fish.points.Num();
    for(int j=0;j<10;j++){
        const double u=j/11.;
        const V across=(Z(1)^(spine(u-.014)-spine(u+.014))).GetSafeNormal();
        for(int k=0;k<10;k++){
            const double a=k*PI*.2;
            const V n=across*cos(a)+Z(sin(a));
            C skin=sin(a)<-.16?silver:back;
            if(k==0||k==5)skin=tint(silver,.89);
            fish.vert(spine(u)+n*(size*radii[j]),n,tint(skin,.91+.09*sin(a)));
            if(j>0){
                const int b=start+(j-1)*10+k,c=start+(j-1)*10+(k+1)%10;
                fish.tri(b,b+10,c);fish.tri(c,b+10,c+10);
            }
        }
    }
    for(int s:{-1,1}){
        const V wing=side*(size*s);
        fish.ball(spine(.13)+wing*.104+Z(size*.054),V(size*.019),ink(0x142039),5);
        const V root=spine(.31)+wing*.103;
        const V tip=root+wing*.15-forward*(size*(.12+.041*sin(beat)));
        fish.face(root,tip,tip-forward*(size*.089),root-forward*(size*.13),fins);
        const V tail=spine(.8),fork=spine(1.06)+wing*.167;
        fish.face(tail+wing*.029,fork,fork-wing*.039,spine(.943),fins);
        for(int j=2;j<=5;j++){
            const V star=spine(j/11.)+wing*(.031+.014*(j%2))+Z(size*radii[j]*.95);
            fish.ball(star,V(.024,.024,.011)*size,silver,4);
        }
    }
}
}
void FMotion::Animals(){
    const auto& sky=world.Sky;
    if(r==ERegion::Stars)for(int i=0;i<LakeFishCount;i++)StarTrout(school,i,t);
    if(r==ERegion::Bamboo){
        for(int i=0;i<2;i++){
            double f=t*.61+i*4.4;
            V p=P(-6.21-.54*i+.56*cos(f),-4.89+4.6*i+sin(f)*1.31);
            double fear=sat((4.6-gap(p,player))/2.9);
            p=floorAt(p+V(-fear*1.27,.81*fear,0));
            double drink=sky.Dark()?.69:.41+.37*sin(.66*f);
            Deer(p,.11+.09*sin(f),.67+.27*i,.46+.53*fear,false,drink*(1.-fear));
        }
        if(sky.Dawn()&&!sky.rain)for(int i=0;i<5;i++){
            double phase=fmod(t*.67+i*1.547,5.);
            V p=P(-2.95+.47*sin(i*2.94),2.3+i*1.22,.133);
            V d=R(i*2.4);
            if(phase<1.42)p+=d*sin(phase*2.21)*.23+Z(.178*fabs(sin(phase*4.41)));
            bool flying=gap(p,player)<2.75;
            if(flying)p+=Z(2.46)+d*.74;
            AnimalArt::SmallBird(body,p,i*2.4,t,flying,i%2);
        }
        // A wild egret rises from the stream and flies upstream to the old shrine.
        double a=fmod(t*.068,1.);
        V q=At(r,-3.17-5.6*a+1.31*sin(a*5.),-16.+a*30.,3.27+1.23*sin(a*PI));
        if(a>.018&&a<.977)Fly(body,q,1.79,t,.15,.78,.12);
    }
    if(r==ERegion::Flowers&&!sky.rain&&!sky.Dark()){
        for(int j=0;j<16;j++){
            V p=Point(j%3)+R(t*(.41+.021*j)+j*2.4,1.+(j%5)*.85);
            Butterfly(p+Z(1.21+.37*sin(t*2.13+j)),j*2.414+t*.68,.249+.057*(j%4),j%3);
        }
    }
    if((r==ERegion::Bamboo||r==ERegion::Flowers)&&(sky.afterRain||sky.rain)){
        for(int i=0;i<12;i++){
            double y=-14.4+i*2.91;
            V p=r==ERegion::Bamboo?P(Stream(y)+2.57,y):P(1.4+.91*sin(i*2.43),i-.68);
            if(gap(player,p)>20.)continue;
            if(i%3==0){
                double life=fmod(t*.49+i*.388,1.);
                double leap=life<.26?sin(life/.26*PI):0.;
                V at=p+V(.44*leap,0,.13+.43*leap);
                AnimalArt::RainFrog(body,at,t,leap);
            }else if(i%3==1){
                V at=p+V(.58*sin(t*.29+i),0,.051);
                AnimalArt::RainSnail(body,at,t);
            }else for(int j=0;j<5;j++){
                V q=floorAt(p+R(j*2.4,j*.15));
                body.tube(q-Z(.072),q+Z(.165),.047,.039,ink(0xe7cb9c),6);
                body.ball(q+Z(.17),V(.133,.114,.078),ink(j%2?0xce562d:0xb47b3b),9);
            }
        }
    }
    if(r==ERegion::Sea&&!sky.Dark()){
        for(int j=0;j<5;j++){
            double a=.26*t+2.43*j;
            Fly(body,At(r,16.*cos(a),9.9*sin(a),4.12+.61*cos(a*3)),a+1.57,t,j,.52,.08);
        }
        if(sky.LowTide())for(int i=0;i<9;i++){
            V p=floorAt(Point(i%3)+V(1.72*sin(t*.84+i*2.41),.88*cos(2.37*i),0))+Z(.079);
            AnimalArt::TideCrab(body,p,t,i);
        }
    }
    if((sky.Dark()||sky.hour==River::EHour::Sunset)&&!sky.rain&&r!=ERegion::Frost){
        for(int i=0;i<114;i++){
            double phi=t*.86+i*2.413,y=sin(i*3.985)*16.8+.62*cos(phi);
            V p=At(r,r==ERegion::Bamboo?Stream(y)+2.6*sin(i*3.2):14.*sin(i*6.217),y);
            p.Z=FMath::Max(.38,height(p))+.646+.59*sin(phi);
            if(gap(player,p)<32)glow.ball(p,V(.017+.033*sq(cos(phi*.91))),ink(i%3?0xffdd55:0x69f5bb),5);
        }
    }
}
void FMotion::Weather(){
    auto vapor=[&](V p,double scale,C c){
        // Vertex green holds an elliptical, soft perimeter for the fog shader.
        // It decays to zero before the polygon edge, including when viewed above.
        for(int j=0;j<3;j++){
            V d=R(j*PI/3.,scale),z=Z(scale*.269)+R(j*PI/3.+1.57,scale*.38);
            int mid=veil.vert(p,Z(1),C(c.R,.81f,c.B));
            for(int k=0;k<18;k++){
                double a=k*PI/9.;
                veil.vert(p+d*cos(a)+z*sin(a),Z(1),C(c.R,0,c.B));
            }
            for(int k=0;k<18;k++)veil.tri(mid,mid+1+k,mid+1+(k+1)%18);
        }
    };
    if(r==ERegion::Frost){
        const auto spring=Watershed(r);
        const V inlet(spring.R,spring.G,PoolCenter(r).Z);
        for(int i=0;i<21;i++){
            const double life=fmod(i*.413+t*(2.69+.24*(i%5)),1.);
            const V p=inlet+R(i*2.4,.064+life*(.146+.03*(i%6)))+Z(life*(1.-life)*(.47+.11*(i%5)));
            water.ball(p,V(.015,.015,.025)*(.63+.09*(i%6)),ink(0xc5f5f6),5);
        }
        for(int i=0;i<11;i++){
            double a=fmod(.29*i+t*.237,1.);
            V p=At(r,6.14+2.11*cos(i*2.4)+.66*a,10.+1.87*sin(i*2.4),3.21+a*1.66);
            vapor(p,.93+.96*a,tint(ink(0xe5f4fc),.92-.38*a));
        }
    }
    if(world.Sky.Dawn()&&!world.Sky.rain){
        for(int i=0;i<16;i++){
            double y=-20.+2.66*i;
            V q=At(r,(r==ERegion::Bamboo?Stream(y):12.6*sin(i*2.38))+1.3*sin(i+t*.26),y);
            q.Z=FMath::Max(.091,Terrain(r,q-Origin(r)))+.44+.39*sin(i+t*.27);
            vapor(q,2.45+.57*cos(t*.6+i) ,ink(0xabc2be));
            if(r==ERegion::Bamboo||r==ERegion::Flowers)for(int j=0;j<4;j++){
                V d=floorAt(q+R(j*2.4,.65+j*.91))+Z(.27);
                if(d.Z>.52)glow.ball(d,V(.016+.017*sq(sin(t+i+j))),ink(0x97d8dc),5);
            }
        }
    }
    if(r==ERegion::Temple||r==ERegion::Flowers){
        for(int i=0;i<136;i++){
            double a=t*.52+i*8.78,u=fmod(.119*t+.381*i,1.);
            V q=P(15*sin(i*2.421)+cos(a)*1.85,15*sin(i*1.132)+sin(a)*1.27,6.35*(1.-u)+.09);
            V d=R(4*a,.118),w=R(4*a+1.57,.086);
            body.face(q-d,q-w+Z(.079*sin(a)),q+d,q+w,ink(r==ERegion::Temple?0xe6771e:0xf7aeae));
        }
    }
    if(r==ERegion::Temple||r==ERegion::Flowers){
        const bool autumn=r==ERegion::Temple;
        const V center=PoolCenter(r);
        for(int i=0;i<(autumn?16:37);i++){
            const double a=i*2.39996+.074*sin(.25*t+i);
            const V p=center+R(a,.24+.61*fabs(sin(i*3.71)))*(autumn?V(3.82,3.56,1):V(6.4,4.9,1))+Z(.021);
            if(Terrain(r,p-Origin(r))>center.Z-.12)continue;
            const double turn=a+.27*sin(.45*t+i);
            const V d=R(turn,autumn?.133:.084),w=R(turn+PI*.5,autumn?.068:.049);
            const C hue=ink(autumn?(i%2?0xf19b33:0xc84228):0xffbcbc);
            if(!autumn){body.face(p-d,p-w,p+d,p+w+Z(.018),hue);continue;}
            // Five lobes with a slight fold along each vein and a trailing stem.
            const int root=body.vert(p,Z(1),tint(hue,.75));
            for(int j=-5;j<=5;j++){
                const double radius=j%2?.051:.154-.011*fabs(double(j));
                const V tip=p+R(turn+j*.46,radius)+Z(j%2?.001:.013);
                const int k=body.vert(tip,Z(1),tint(hue,j%2?.91:1.24));
                if(j>-5)body.tri(root,k-1,k);
            }
            body.tube(p,p-d*.92,.006,.003,tint(hue,.6),4);
        }
    }
    if(r==ERegion::Bamboo){
        for(int i=0;i<45;i++){
            double y=22-fmod(t*(world.Sky.rain?1.38:.68)+i*1.325,44.);
            V p=At(r,Stream(y)+1.58*sin(4.52*i),y,.074);
            if(Terrain(r,p-Origin(r))>-.23)continue;
            V d=R(t+i,.108);
            body.ball(p,V(.111,.056,.016),ink(i%2?0xcf9334:0x628443),6,0,i+.41*t);
            water.tube(p-d,p+d,.019,.016,ink(0x9edde5),4);
        }
    }
}
}
