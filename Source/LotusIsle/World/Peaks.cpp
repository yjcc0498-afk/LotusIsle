#include "World/LandscapeArt.h"

namespace Isles {
using namespace Garden;
void FScene::Summit(){
    for(int j=0;j<90;j++){
        V q(Random(-22.,22.),Random(-21.,21.),0);
        V p=Origin(region)+q;
        if(Rim(region,q)>.98||PathDistance(region,q)<3.76||gap(q,V(6.,10.,0))<6.4||!Walkable(p))continue;
        if(q.X>-6.1&&q.X<9.73&&q.Y>-3.6&&q.Y<12.5)continue;
        if(q.X<-7&&q.X>-16.2&&q.Y>2&&q.Y<11)continue;
        Fir(floorAt(p),Random(.63,1.29));
    }
    House(P(-11.8,6.4),2.89,2.08,2.54,ink(0xcca882),0);
    for(int i=-1;i<=1;i++){
        V p=P(-10.83+.5*i,3.24);
        for(int j=0;j<3;j++)timber.tube(p+V(0,-.61,j*.227),p+V(0,.68,j*.227),.123,.124,ink(0x814c32));
    }
    for(auto q:{V(-6,-4,0),V(5,-10,0),V(-11,12.82,0),V(1.21,11.7,0),V(11.4,10.2,0)})PillarLamp(P(q.X,q.Y),.91);
    for(int j=0;j<24;j++){
        double a=Random(-.73,2.09);
        V p=P(6.1+4.01*cos(a),10.+3.42*sin(a));
        Rock(p-Z(.22),Random(.43,1.44),Random(.82,1.92));
    }
    // A split bamboo flume tips into the mineral pool.
    V p=At(region,8.79,12.31,4.73);
    timber.tube(p-Z(1.56),p+Z(.21),.09,.088,ink(0xa77538));
    timber.tube(p+V(.42,.36,.22),p-V(1.24,1.05,.26),.14,.14,ink(0xa99344));
    for(int j=0;j<2;j++){
        V a=p-V(1.24,1.05,.26)+V(j*.064,0,0);
        for(int k=0;k<11;k++){
            auto drop=[&](double t){return a-V(t*.39,t*.34,t*t*1.34);};
            const double radius=(j?.049:.071)*sqrt(1.-.063*k);
            water.tube(drop(k/11.),drop((k+1)/11.),radius,radius*.963,ink(j?0x9adce6:0x7ebfc9),7);
        }
    }
    for(int i=0;i<11;i++){
        V q=P(11.94+.72*sin(i*.54),7.+.61*i);
        timber.tube(q-Z(.53),q+Z(1.22),.078,.072,ink(0x986636));
        if(i<10)for(double z:{.33,.72,1.07})timber.tube(q+Z(z),P(11.94+.72*sin((i+1)*.54),7.+.61*(i+1))+Z(z),.069,.061,ink(0x865334));
    }
    for(int j=0;j<8;j++){
        V q=P(1.42-.5*j,8.91);
        if(j%2==0)stone.box(q-Z(.044),V(.246,.62,.053),ink(0xa19482),-.23);
    }
}
void FScene::Abbey(){
    House(P(0,14.46),5.61,3.12,3.96,ink(0xad482a),2);
    for(int j:{-1,1}){
        V pagoda=P(15.62*j,5.87);
        stone.tube(pagoda-Z(1.45),pagoda+Z(.56),2.81,2.25,ink(0x9c9989),8);
        for(int k=0;k<4;k++){
            double s=1.-k*.124;
            V base=pagoda+Z(.46+k*2.23);
            timber.box(base+Z(.78),V(1.46*s,1.46*s,.852),ink(0xa83b22));
            for(int i=-1;i<=1;i++)lamps.box(base+V(i*.71*s,-1.468*s,.79),V(.19*s,.043,.364),ink(0xffac46));
            Roof(base+Z(1.45),s*2.19,s*2.19,1.1,true);
        }
        tile.tube(pagoda+Z(9.43),pagoda+Z(11.48),.168,.046,ink(0xd89738),8);
        for(int k=0;k<5;k++)tile.ball(pagoda+Z(9.86+k*.243),V(.32-.045*k,.32-.045*k,.138),ink(0xd7912f),10);
        Maple(P(j*7.83,11),1.21);Maple(P(j*12.74,-8.92),1.);
        Maple(P(j*6.74,-12.48),.85);
        for(int k=0;k<10;k++){
            V p=P(j*3.02,-14.+k*2.25);
            if(k%2==0)PillarLamp(p,.89);
            else{
                timber.tube(p-Z(.11),p+Z(2.96),.074,.047,ink(0x653629));
                Lamp(p+Z(2.09),1.22);
            }
        }
    }
    for(int k=0;k<57;k++){
        double y=-16.+k*.47;
        V p=P(0,y);
        for(int j=-2;j<=2;j++){
            stone.box(p+V(j*1.03,0,-.116),V(.513,.239,.115),tint(ink(0xbdb8a5),.85+.139*sin(4.51*k+j*.87)));
        }
    }
    // Three distinct roofed bronze bells and a blossom count to read in silence.
    for(int k=0;k<3;k++){
        V p=Point(k);
        double s=k==2?1.02:k==0?.91:.79;
        for(int i:{1,-1}){
            V pillar=p+V(i*1.24,0,0);
            stone.tube(pillar-Z(.27),pillar+Z(.28),.25,.24,ink(0xd2c3ae));
            timber.tube(pillar+Z(.26),pillar+Z(3.42),.14,.14,ink(0xb34221),9);
        }
        timber.box(p+Z(3.29),V(1.51,.221,.15),ink(0x773924));
        Roof(p+Z(3.43),1.86,1.23,.87,true);
        V top=p+Z(2.89);
        earth.tube(top,top+Z(.41),.074,.074,ink(0xecbd71));
        auto bell=[&](double low,double high,double a,double b,C c){
            earth.tube(top-Z(s*low),top-Z(s*high),s*a,s*b,c,22);
        };
        C bronze=ink(0x566651),rim=ink(0xd7a852);
        bell(.0,.2,.29,.54,bronze);bell(.2,1.24,.54,.67,bronze);bell(1.23,1.49,.67,.89,bronze);
        for(double h:{.28,.42,1.18,1.42}){
            double r=h>1.3?.87:.532+.136*h;
            bell(h,h+.054,r,r+.018,rim);
        }
        int petals=k==2?1:k+2;
        for(int j=0;j<petals;j++){
            double u=(j-(petals-1)*.5)*.276;
            earth.ball(top+V(u,-.61+.17*fabs(u),-.805)*s,V(.109,.105,.192)*s,ink(0xffc957),10);
        }
    }
    // The lotus sconce sits just below the central doors.
    V p=Point(3)+V(0,.46,0);
    stone.tube(p-Z(.187),p+Z(.68),.41,.24,ink(0xc7bea4),10);
    for(int j=0;j<11;j++){
        V a=R(j*.571,.34);
        lamps.ball(p+a+Z(.83),V(.245,.145,.21),ink(0xff8045),8,0,j*.571);
    }
    for(int k=0;k<3;k++){
        V a=P((k-1)*1.13,-10.45,.042);
        for(int j=0;j<=k;j++)earth.ball(a+V((j-k*.5)*.269,0,.063),V(.109,.24,.036),ink(0xe6ae4e),8);
    }
    for(int j=0;j<9;j++){
        V a=P(5.54,8.-j*.87);
        timber.tube(a-Z(.24),a+Z(3.53),.058,.056,ink(0x8b4827));
        if(j<8){
            V b=P(5.54,8.-(j+1)*.87);
            for(int k=0;k<3;k++){
                timber.tube(a+Z(1.36+.92*k),b+Z(1.36+.92*k),.014,.014,ink(0x814122),4);
                Lamp((a+b)*.5+Z(.95+.92*k),.71,k==1?ink(0xffb03c):ink(0xf14b29));
            }
        }
    }
}
void FScene::Islands(){
    Bridge(2.29,false);Bridge(-1.75,false);
    Beacon(P(-1.7,2.9),1.39,5.17);
    for(V q:{V(-19.8,5.62,0),V(-18.64,.95,0),V(-14,7.44,0),V(-11.93,5.19,0),V(4.81,1.79,0),V(-3.96,-2.15,0),V(18.58,-.72,0),V(19.23,-5.73,0),V(12.96,-5.72,0)})
        Palm(P(q.X,q.Y),Random(.76,1.04));
    for(int k=0;k<3;k++){
        V q=Point(k);
        for(int i=0;i<53;i++){
            V a=q+R(i*2.39996,Random(.69,2.68));
            if(!Walkable(a))continue;
            V p=floorAt(a)-Z(.053);
            if(i%8==0){
                for(int h=0;h<5;h++)earth.tube(p,p+R(h*1.257,.212)+Z(.023),.062,.012,ink(0xdc5e3b),5);
            }else earth.ball(p,V(.085,.059,.045)*Random(.71,1.32),ink(i%3?0xddc09a:0xffece1),6,.117,i);
        }
    }
    for(int k:{-1,1}){
        V p=At(region,k*17,-k*4.+9.,.26);
        double size=k==1?.86:.72;
        for(int j=-12;j<12;j++){
            auto side=[&](int n,int sign){
                return p+V(n*.31,sign*(1.08-.82*sq(n/12.)),.71*sq(n/12.))*size;
            };
            for(int i:{-1,1}){
                V a=side(j,i),b=side(j+1,i);
                timber.face(a,b,b-Z(.64),a-Z(.64),ink(0x9d4d2e));
                timber.tube(a,b,.068,.067,ink(0xe1a34e),7);
            }
            timber.face(side(j,-1),side(j+1,-1),side(j+1,1),side(j,1),ink(0x925230));
        }
        timber.tube(p,p+Z(6.49*size),.106,.078,ink(0x864523),8);
        for(int side:{-1,1}){
            auto cloth=[&](int i,int j){
                double t=i/10.,v=j/10.;
                return p+V(side*(.12+t*((side>0?2.72:1.83)-.51*v)),.56*sin(t*PI),.73+v*(side>0?4.93:3.41)+.316*t)*size;
            };
            for(int j=0;j<10;j++)for(int i=0;i<10;i++){
                leaves.face(cloth(i,j),cloth(i+1,j),cloth(i+1,j+1),cloth(i,j+1),ink(j==2?0xc5532e:0xffe4b7));
                if(j%2==0)timber.tube(cloth(i,j),cloth(i+1,j),.017,.018,ink(0xb57430),4);
            }
        }
    }
}
}
