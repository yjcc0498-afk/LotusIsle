#include "World/LandscapeArt.h"

namespace Isles {
using namespace Garden;
void FScene::Valley(){
    // The crossing and the visible edge follow the same bent stream.
    Bridge(-9,true);Bridge(10,true);
    for(int k=0;k<72;k++){
        double x=Random(-21.,21.),y=Random(-23.,24.);
        if(fabs(x-Stream(y))<3.05||Rim(region,{x,y,0})>.996||PathDistance(region,{x,y,0})<2.65)continue;
        if(x>0&&x<15.7&&y>-6&&y<12.5)continue;
        if(x>-8.2&&x<10.37&&y>-11.75&&y<1.)continue;
        if(x>-2.11&&x<8.8&&y<-10.5&&y>-20.)continue;
        if(x<0&&x>-11.5&&y>8.7&&y<19.5)continue;
        Bamboo(Ground(x,y),Random(.62,1.36));
    }
    for(V q:{V(15.,11.,0),V(12.8,12.,0),V(10.4,10.,0),V(-4.1,15.2,0),V(-13.1,16.,0),V(-12.,-4.,0),V(12.5,-11.,0),V(9.8,-16.,0)})Bamboo(Ground(q.X,q.Y),1.);
    for(int i=0;i<128;i++){
        double y=Random(-22.9,23.);
        if(fabs(y+9.)<1.92||fabs(y-10.)<1.92)continue;
        double x=Stream(y)+((i%2)?1:-1)*Random(1.94,2.49);
        V p=Ground(x,y);
        if(p.Z<-.47)continue;
        if(i%3==0)Rock(p-Z(.09),Random(.35,.93),1.29);
        else Green(p,TEXT("Fern"),Random(.82,1.54));
    }
    House(P(12.1,5.32),3.29,2.54,3.08,ink(0xc6af82),1);
    House(P(-8.65,16.4),2.13,1.87,2.72,ink(0xbaa27c),0);
    for(int k:{-1,1}){
        PillarLamp(P(-8.65+k*1.83,13.52),.8);
        for(int j=0;j<9;j++){
            V p=P(-8.65+k*2.21,14.55)+Z(.39*j);
            for(int l=0;l<7;l++){
                V a=R(l*2.4,.25);
                leaves.ball(p+a,V(.17,.066,.076),ink(0x477838),6,0,l*2.4);
            }
        }
    }
    V tablet=P(-10.25,13.95);
    stone.box(tablet+Z(.65),V(.46,.138,.691),ink(0x898a74));
    stone.tube(tablet+Z(1.29),tablet+Z(1.42),.53,.46,ink(0x676a57),6);
    for(int j=0;j<5;j++)for(int k=-1;k<=1;k++)
        wall.box(tablet+V(k*.191,-.149,1.13-.172*j),V(.036,.009,.054),ink(0x514a36),k*.16);
    // Source spring, three trestles, outlet and axle. Moving parts are separate.
    for(int j=0;j<7;j++)Rock(P(6.83+Random(-1.,1.),11.74+Random(-.25,1.41)),Random(.73,1.42),Random(1.4,3.6));
    for(int k=0;k<3;k++){
        V p=Point(k+3);
        for(int side:{-1,1}){
            V a=p+V(side*.32,0,0);
            timber.tube(a-Z(.17),a+Z(2.39-.28*k),.088,.067,ink(0xb18243),8);
            timber.tube(a+Z(1.09),a+Z(1.09)+V(-side*.54,0,.67),.044,.046,ink(0x855633),6);
        }
        timber.box(p+Z(2.26-.28*k),V(.53,.121,.086),ink(0x703c24));
        for(int s:{-1,1})timber.tube(p+V(0,s*1.42,2.3-.28*k),p+V(0,s*1.58,2.3-.28*k),.24,.24,ink(0xb69858));
        V stake=p+V(-.53,-.52,0);
        timber.tube(stake-Z(.2),stake+Z(1.25),.059,.052,ink(0x9a5f26));
        timber.box(stake+Z(1.06),V(.29,.05,.209),ink(0x703c21));
        for(int s=0;s<=k;s++)earth.box(stake+V((s-k*.5)*.121,-.056,1.06),V(.029,.014,.114),ink(0xffd586));
    }
    V wheel=At(region,5.05,-.46,2.47);
    for(int i:{-1,1}){
        V hub=wheel+V(0,i*.57,0);
        for(int j:{-1,1})timber.tube(hub+V(j*.59,0,-1.8),hub+Z(.28),.107,.078,ink(0x723c23));
    }
    timber.tube(wheel+V(0,-.89,0),wheel+V(0,.99,0),.14,.14,ink(0x8e4e25),12);
    for(int i=-1;i<=1;i+=2)
        timber.tube(wheel+V(1.78,i*.197,.47),wheel+V(.92,i*.174,1.24),.074,.054,ink(0xc79449));
    PillarLamp(P(7.65,-15.),.8);PillarLamp(P(-7.3,9.71),.96);
    for(int i=0;i<29;i++){
        V p=P(6.52+Random(-.41,.32),-6.68-i*.39);
        if(i%2)stone.box(p-Z(.081),V(.48,.222,.063),ink(0xadb198),Random(-.21,.22));
    }
    for(int j=0;j<5;j++)for(int k:{-1,1}){
        V p=P(12.1+2.93*k,1.72-.25*j);
        timber.tube(p-Z(.17),p+Z(.75),.046,.046,ink(0xa88345),5);
        timber.tube(p+Z(.58),p+V(0,.25,.59),.039,.039,ink(0xab8847),5);
    }
}
void FScene::Wetlands(){
    House(P(1.,12.),3.25,2.32,2.77,ink(0xffddae),1);
    for(auto q:{V(-11,-3,0),V(-5.67,11.23,0),V(7.24,12.,0),V(12,8.,0),V(-14.77,-6.,0),V(14.7,-6.,0)})Tree(P(q.X,q.Y),.77,true);
    // Irregular drifts of yellow, coral and lilac follow the pond and meadow.
    for(int i=0;i<2130;i++){
        V q(Random(-19.,18.),Random(-16.,17.),0);
        V p=Origin(region)+q;
        if(!Walkable(p)||PathDistance(region,q)<1.29||Rim(region,q)>.887)continue;
        bool clear=true;
        for(int j=0;j<4;j++)if(gap(p,Site(region,j))<1.63)clear=false;
        if(!clear)continue;
        double drift=sin(.67*q.X+.71*cos(q.Y*.43))+.57*sin(q.Y*1.21)+.53*cos(.38*q.Y+q.X*.61);
        if(drift<-.41)continue;
        double h=Random(.33,.83);
        C hue=ink(q.X<0?(i%6?0xffb42c:0xfff2ca):q.Y<0?(i%4?0xf76656:0xf9ab95):(i%5?0x9964d9:0xfce7e4));
        V p0=floorAt(p)-Z(.125),c=p0+Z(h);
        leaves.tube(p0,c,.011,.006,ink(0x689643),3);
        for(int j=0;j<7;j++){
            V d=R(j*.897,h*.264),a=R(j*.897+PI*.5,h*.119);
            leaves.face(c,c+d*.54-a,c+d+Z(.082),c+d*.54+a,hue,1.22);
        }
        leaves.ball(c+Z(.028),V(.043),ink(0xffdd55),5);
    }
    for(int j=0;j<3;j++){
        V p=Point(j);
        stone.tube(p-Z(.27),p+Z(.26),1.02,.999,ink(0x723f26),20);
        for(int i=0;i<32;++i){
            V a=p+R(i*PI/16,.973);
            timber.tube(a-Z(.39),a+Z(.41+.068*(i%3)),.096,.099,ink(0xca8c40),6);
            for(double z:{.08,.29})timber.tube(a+Z(z),p+R((i+1)*PI/16,.973)+Z(z),.047,.049,ink(0x7f5025),5);
        }
        PillarLamp(p+V(1.24,.64,0),.69);
    }
    V hive=Point(3)+V(0,.72,0);
    for(int i=-1;i<=1;i+=2)timber.tube(hive+V(i*.4,0,-.31),hive+V(i*.4,0,.65),.057,.048,ink(0x774526));
    timber.box(hive+Z(.58),V(.62,.46,.054),ink(0xa86231));
    for(int i=0;i<9;i++)timber.tube(hive+Z(.62+i*.101),hive+Z(.721+i*.101),.27+.19*sin(i*PI/8),.31+.169*sin(i*PI/8),ink(i%2?0xe0ad59:0xca8c39),14);
    earth.ball(hive+V(0,-.445,1.),V(.103,.032,.088),ink(0x3b281b),8);
    TArray<V> pads;
    for(int j=0;j<120;j++){
        V p=At(region,-8.51+Random(-6.,5.3),3.39+Random(-4.,4.95),.037);
        if(Terrain(region,p-Origin(region))>-.14)continue;
        if(pads.ContainsByPredicate([&](V q){return gap(p,q)<.54;}))continue;
        pads.Add(p);
        const double radius=.31+.106*cos(4.73*j);
        const C green=ink(j%3?0x428249:0x6b9a42);
        const int root=leaves.vert(p,Z(1),tint(green,1.26));
        for(int k=0;k<=22;k++){
            const double a=j*2.41+k*(2*PI-.53)/22.;
            const V edge=p+R(a,radius*(1.+.055*cos(a*5.)))+Z(.03+.014*sin(a*4.));
            const int v=leaves.vert(edge,Z(1)-R(a,.19),tint(green,.95+.085*sin(a*6.)));
            if(k)leaves.tri(root,v-1,v);
            if(k%3==1)leaves.tube(p+Z(.005),FMath::Lerp(p,edge,.83)+Z(.005),.006,.002,tint(green,1.32),3);
        }
        if(j%4==0)Flower(leaves,p,.39+.078*sin(j),ink(j%3?0xff98a4:0xffc8ba));
    }
    for(int j=0;j<11;j++){
        V a=P(3.91+j*.36,9.5);
        timber.tube(a-Z(.16),a+Z(.87+.08*(j%2)),.069,.066,ink(0xb88238));
        timber.tube(a+Z(.56),a+V(.36,0,.56),.047,.047,ink(0x875528));
    }
}
void FScene::Lake(){
    V center=At(region,0,0,.93);
    House(P(9,15.),2.1,1.92,3.14,ink(0x86a6a6),1);
    for(int i=-4;i<=4;i++)for(int j:{-1,1}){
        const double a=j*(.24+(i+4)*.298);
        V q{19.46*sin(a),16.88*cos(a),0};
        if(Rim(region,q)>.87||gap(q,V(9.,15.,0))<3.45)continue;
        PillarLamp(P(q.X,q.Y),.76);
    }
    for(int k=0;k<36;k++){
        V p=center+V(0,-16.16+k*.368,0);
        timber.box(p-Z(.111),V(1.62,.177,.112),ink(0xb78347));
        if(k%4==0)for(int i:{-1,1}){
            V q=p+V(1.56*i,0,0);
            timber.tube(q-Z(2.63),q+Z(.67),.101,.092,ink(0x674225));
            lamps.ball(q+Z(.68),V(.132),ink(0x91dffc),9);
            if(k<32)timber.tube(q+Z(.39),q+V(0,1.472,.39),.037,.037,ink(0xc08a42));
        }
    }
    stone.tube(center-Z(1.61),center-Z(.12),3.76,4.06,ink(0x364e63),48);
    stone.tube(center-Z(.15),center,4.06,4.06,ink(0x668899),48);
    for(int k=0;k<64;k++){
        double a=k*PI/32,b=(k+1)*PI/32;
        for(double r:{1.64,3.54,3.68})earth.tube(center+R(a,r)+Z(.018),center+R(b,r)+Z(.018),.016,.016,ink(0xe4b968),4);
        if(k%8==0)for(int j=0;j<2;j++)earth.tube(center+R(a,1.44)+Z(.027),center+R(a+(j?.24:-.24),.72)+Z(.027),.019,.019,ink(0xaecee1),4);
    }
    for(int j=0;j<3;j++){
        V p=Point(j);
        stone.tube(p-Z(.17),p+Z(.38),.46,.332,ink(0x253756),12);
        stone.tube(p+Z(.36),p+Z(.51),.48,.53,ink(0x356080),18);
        earth.tube(p+Z(.51),p+Z(.537),.54,.54,ink(0xdab35d),26);
        lamps.ball(p+V(0,.49,.599),V(.07),ink(0xb5fcff),8);
    }
    for(int j=0;j<37;j++){
        double a=j*2.4;
        V p=At(region,16.55*cos(a),14.06*sin(a),.21);
        if(fabs(p.X)<3)continue;
        Rock(p,Random(.36,1.28),Random(.54,1.31));
        if(j%2==0)Green(p,TEXT("Fern"),1.28);
    }
}
}
