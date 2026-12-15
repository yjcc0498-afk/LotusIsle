#include "World/LandscapeArt.h"
#include "Puzzles/Waterworks.h"
#include "Birds.h"

namespace Isles {
using namespace Garden;
namespace {
void Tracks(Form& shape,V p,double a,bool paw,double size,C c){
    V fwd=R(a,size),side=R(a+PI*.5,size);
    if(paw){
        shape.ball(p,V(.124,.132,.022)*size,c,8,0,a);
        for(int j=0;j<4;j++){
            V q=p+fwd*(j==0||j==3?.11:.181)+side*((j-1.5)*.112);
            shape.ball(q,V(.059,.049,.021)*size,c,8,0,a);
        }
    }else{
        for(int j:{-1,1}){
            shape.ball(p+side*(.058*j),V(.14,.049,.024)*size,c,9,0,a-j*.241);
            shape.ball(p+side*(.079*j)-fwd*.148,V(.037,.035,.021)*size,c,6);
        }
    }
}
}
void FMotion::Wheel(){
    const bool wet=world.Sky.rain||world.Sky.afterRain||book.bWheel;
    const C wood=ink(0x955125),joint=ink(0x6a3d21),strip=ink(0xd79e45),rush=ink(0x84d9dd);
    V center=At(r,5.05,-.46,2.47);
    auto spoke=[&](double a,double d,int i){
        a+=world.Event.wheel;
        return center+V(cos(a)*d,i*.34,sin(a)*d);
    };
    for(int i=0;i<18;i++){
        double a=i*2*PI/18,b=a+2*PI/18;
        for(int k:{-1,1}){
            body.tube(spoke(a,.17,k),spoke(a,1.49,k),.053,.046,wood,6);
            for(double rad:{.48,1.28,1.46})
                body.tube(spoke(a,rad,k),spoke(b,rad,k),.061,.062,rad>1.41?strip:joint,6);
            body.tube(spoke(a,1.288,k),spoke(a,1.69,k),.037,.044,wood,5);
        }
        body.face(spoke(a-.049,1.31,1),spoke(a-.049,1.31,-1),spoke(a+.04,1.69,-1),spoke(a+.04,1.69,1),strip);
        body.tube(spoke(a,1.69,1),spoke(a,1.69,-1),.037,.038,joint,5);
    }
    body.tube(center+V(0,-.92,0),center+V(0,.83,0),.246,.247,strip,14);
    for(int i=0;i<3;i++){
        V p=Point(3+i)+Z(2.47-.28*i);
        double a=PI*.5+(Dial(book.Chutes,i)-ChannelTarget(i))*.64;
        V along=R(a,1.52)+Z(.138),side=R(a+PI*.5,.222);
        body.face(p-along-side,p+along-side,p+along+side,p-along+side,strip);
        for(int j:{-1,1}){
            V wall=side*j;
            body.tube(p-along+wall+Z(.087),p+along+wall+Z(.087),.094,.094,ink(0x8ea34e),7);
            body.tube(p+wall-Z(.16),p+wall+Z(.14),.039,.041,joint,6);
            V mark=p+V(0,j*1.548,.166);
            glow.ball(mark,V(.083,.078,.07),(Aligned(book.Chutes,true)&(1<<i))?ink(0x52cda4):ink(0xffab47),6);
        }
        bool running=wet&&i<Flow(book.Chutes);
        if(running){
            V v=p+Z(.086);
            water.face(v-along-side,v+along-side,v+along+side,v-along+side,rush);
            for(int j=0;j<11;j++){
                V q=v+along*(1.-fmod(j*.277+t*.86,2.))+side*(sin(j*6.76)*.59)+Z(.026);
                water.tube(q,q+along*.084,.016,.017,ink(0xe1fcff),4);
            }
        }
        if(wet&&!running&&Flow(book.Chutes)==i){
            for(int j=0;j<15;j++){
                double f=fmod(.27*j+t*1.42,1.);
                water.ball(p+V(.13*sin(j*2.4),1.53-.44*f,.17-f*f*(2.54-.28*i)),V(.037,.039,.114),rush,5);
            }
        }
    }
    if(book.bWheel){
        auto stream=[&](double u){return center+V(1.76-u*.56,-.18*u,.46-u*u*1.85);};
        for(int j=0;j<16;j++){
            V a=stream(j/16.),b=stream((j+1)/16.);
            water.tube(a,b,.123,.132,rush,8);
        }
        for(int j=0;j<64;j++){
            double u=fmod(j*.138+t*.96,1.);
            V q=center+V(1.15-u*.86,u*.59*sin(j*1.43),-1.35+.61*sin(u*PI)-.24*u);
            water.ball(q,V(.026+.036*sq(cos(j))),ink(0xa6edf3),5);
        }
    }
    if(world.Sky.Dawn()&&!world.Sky.rain){
        for(int j=0;j<3;j++){
            for(int k=-1;k<=1;k++){
                V q=floorAt(Point(j)+V(k==0?.146:-.146,k*.48,0))+Z(.069);
                Tracks(glow,q,1.75,false,1.16,ink((book.Hooves&(1<<j))?0xa8ce55:0x59ebce));
            }
        }
        if(world.Event.visible){
            for(int k=0;k<23;k++){
                V q=floorAt(At(r,5-k*.511,10+.159*sin(k*PI*.52)))+Z(.065);
                Tracks(glow,q,PI,false,.58,ink(0x77bf9b));
            }
        }
    }
}
void FMotion::Instruments(){
    const auto& e=world.Event;
    if(r==ERegion::Bamboo){Wheel();return;}
    if(r==ERegion::Flowers){
        for(int k=0;k<3;k++){
            if(!(book.Seedlings&(1<<k)))continue;
            for(int j=0;j<10;j++){
                V p=Point(k)+R(j*2.4,.236+.049*j)+Z(.238);
                if(book.Blooms&(1<<k))Flower(body,p,.79+.194*sin(j*3.7),ink(k==0?0xffb821:k==1?0xff6451:0xa07af6));
                else{
                    body.tube(p,p+Z(.41),.021,.012,ink(0x498453),5);
                    for(int i=0;i<4;i++)body.ball(p+Z(.22)+R(i*1.571,.109),V(.161,.052,.044),ink(0x66ac42),6,0,i*1.571);
                }
            }
        }
    }else if(r==ERegion::Stars){
        for(int i=0;i<3;i++){
            V p=Point(i)+Z(.56);
            double a=PI*.5+(Dial(book.Dials,i)-NorthTarget(i))*2.0944;
            body.tube(p,p+Z(.041),.474,.475,ink(0x19364c),22);
            V u=R(a,.392),s=R(a+1.571,.106);
            glow.face(p-u+Z(.062),p-s+Z(.076),p+u+Z(.07),p+s+Z(.076),ink(0xffc247));
            for(int j=0;j<12;j++)body.ball(p+R(j*.5236,.441)+Z(.068),V(.019),ink(0xdac079),5);
            if(Aligned(book.Dials,false)&(1<<i)){
                for(int j=0;j<8;j++)glow.ball(p+Z(.182+j*.198+.054*sin(2.4*t+j)),V(.029),ink(0x88e9ff),5);
            }
        }
        if(world.Sky.Dark()&&!world.Sky.rain){
            for(int i=0;i<315;i++){
                double a=i*2.4,d=3.84+10.8*sq(sin(7.56*i));
                V p=At(r,cos(a)*d,sin(a)*d*.91,.074);
                glow.ball(p,V(.017+.043*sq(cos(t*1.86+i))),ink(i%5?0x9bdaf9:0xffde75),5);
            }
            if(world.Ripe()){
                for(int i=0;i<8;i++){
                    double f=fmod(.814*i+t*.224,1.);
                    V p=At(r,20.*sin(i*62.)+f*15.-7.,1.+cos(i*1.339)*12.,11.-f*10.92);
                    for(int k=0;k<14;k++){
                        V d(.224,-.022,-.141);
                        glow.tube(p-d*k,p-d*(k+1),.062*(1.-k*.064),.05*(1.-k*.068),tint(ink(0xb3eeff),.97-k*.06),5);
                    }
                }
            }
        }
    }else if(r==ERegion::Frost){
        for(int i=0;i<4;i++){
            V a=Point(i),b=Point(i+1);
            double angle=atan2(b.Y-a.Y,b.X-a.X);
            int n=i<book.Prints?14:3;
            for(int j=0;j<n;j++){
                V q=floorAt(FMath::Lerp(a,b,j/14.)+R(angle+1.571,(j%2?.153:-.153)))+Z(.053);
                Tracks(body,q,angle,true,j<3?1.:.58,ink(0x46607a));
            }
        }
    }else if(r==ERegion::Temple){
        double age=t-e.lastNote;
        for(int i=0;i<3;i++){
            V p=Point(i);
            double a=age<1.5&&e.bell==i?.49*sin(12.*age)*exp(-1.94*age):0.;
            body.tube(p+V(0,-1.06,2.87),p+V(a,-1.03,1.08),.014,.014,ink(0x834e26),5);
            body.tube(p+V(a,-1.24,1.08),p+V(a,-.64,1.08),.102,.108,ink(0xd17836),8);
            if(i<book.Bells)glow.ball(Point(BellOrder(i))+Z(3.15),V(.19),ink(0xffbd4a),9);
            if(e.bell==i&&age<1.3)for(int j=0;j<36;j++){
                V c=p+Z(1.49+age*.46);double d=.51+age*1.69;
                glow.tube(c+R(j*.17453,d),c+R((j+1)*.17453,d),.019,.022,tint(ink(0xffcd64),1.-age*.74),4);
            }
        }
    }else if(r==ERegion::Sea){
        for(int j=0;j<3;j++){
            V p=Point(j);
            if(world.Sky.LowTide()){
                for(int k=0;k<26;k++){
                    double a=k*.527,d=.36-.011*k;
                    V q=p+R(a,d)+Z(.067+k*.014);
                    body.ball(q,V(.147,.127,.068),ink(k%3?0xffdeaa:0xff895a),8,0,a);
                }
                for(int i=0;i<9;i++)glow.ball(p+R(i*.698+t*.7,.52)+Z(.256+.16*cos(i+t*2)),V(.022),ink(0xfada72),6);
            }
            for(int i=0;i<46;i++){
                double a=i*2.*PI/46;
                const double d=(world.Sky.LowTide()?1.:.842)+.025*sin(t*1.7+i*.44);
                auto rim=[&](double u){return At(r,(j-1)*16+cos(u)*d*(j==1?8.49:7.72),(1-j)*3.63+sin(u)*d*7.16,.12);};
                V l=rim(a),h=rim(a+2.*PI/46);
                if(!world.Sky.LowTide()){l.Z=Terrain(r,l-Origin(r))+.092;h.Z=Terrain(r,h-Origin(r))+.092;}
                water.tube(l,h,.045,.023,ink(0xbbe3df),5);
            }
        }
    }
}
}
