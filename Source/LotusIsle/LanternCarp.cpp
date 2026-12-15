#include "Isle.h"
#include "World/IsleWorld.h"
#include "NPC/Households.h"
#include "Riverside.h"
#include "Birds.h"
namespace River {
using namespace Garden;
namespace {
void Carp(Form& f,Form& lamps,V p,double a,double t,double size,bool spirit,int variant){
    V ahead=R(a,size),side=R(a+PI*.5,size);
    double beat=t*4.14+variant;
    auto spine=[&](double u){return p+ahead*(.57-1.1*u)+side*(.21*u*u*sin(beat-4.*u))+Z(.025*size*cos(beat+u));};
    auto axis=[&](double u){return (spine(u-.015)-spine(u+.015)).GetSafeNormal2D();};
    auto cross=[&](double u){return (Z(1)^axis(u))*size;};
    C gold=ink(0xffb748),ivory=ink(0xfff3d6),ruby=ink(0xeb541c),aqua=ink(0x5de5d7);
    for(int i=0;i<=16;i++){
        const double u=i/16.,w=.012+.16*pow(sat(sin(u*PI)),.56)*(1.35-.95*u);
        int start=f.points.Num();
        for(int j=0;j<14;j++){
            double b=j*2*PI/14;
            V n=cross(u)*cos(b)+Z(size*sin(b)*.91);
            bool spot=sin(u*21.+variant)+cos(2.32*b+variant)>.36;
            C col=spirit?(spot?gold:ivory):spot?ruby:variant%3?ivory:gold;
            f.vert(spine(u)+n*w,n,tint(col,.84+.15*sin(b)));
            if(i){
                int k=start+j,l=start+(j+1)%14;
                f.tri(k-14,k,l);f.tri(k-14,l,l-14);
            }
        }
    }
    for(int s:{-1,1}){
        V eye=spine(.133)+cross(.133)*(.123*s)+Z(size*.061);
        f.ball(eye,V(.029*size),ink(0x182134),8);
        f.ball(eye+Z(.018*size),V(.012*size),ivory,6);
        V fin=spine(.36)+side*(s*.12);
        V tip=fin+side*(s*.28)-ahead*(.11+.06*sin(beat))+Z(.06*size*cos(beat));
        f.face(fin,tip,tip-ahead*.077,fin-ahead*.15,spirit?aqua:ivory);
        for(int k=0;k<(spirit?8:4);k++){
            double r=(k+1.)/(spirit?8.:4.);
            V q=spine(.89);
            for(int j=1;j<=7;j++){
                double u=j/7.;
                V next=spine(.89)-ahead*(u*(.26+.17*r)*(spirit?1.73:1.))+
                    side*(u*(s*(.08+.23*r)+.22*sin(beat-4.*u-3.)))+Z(.104*size*u*sin(beat-3*u+r));
                f.tube(q,next,size*(.045-.033*u),size*(.042-.036*u),spirit?(k%2?ivory:aqua):ruby,5);
                if(spirit&&k%3==0)lamps.tube(q+Z(.013),next+Z(.013),.012,.009,k?gold:aqua,4);
                q=next;
            }
        }
        if(!spirit)continue;
        for(int k=0;k<9;k++){
            double u=.21+.071*k;
            V q=spine(u)+cross(u)*(.133*s*(1.-.71*u))+Z(.126*size*(1.-.48*u));
            lamps.ball(q,V(.023+.012*sq(sin(t*2+k))),k%3?gold:aqua,7);
        }
        // Twin coral branches and long paired barbels distinguish the guardian.
        V begin=spine(.21)+side*(s*.081)+Z(size*.09),elbow=begin+side*(s*.114)-ahead*.089+Z(size*.12);
        V end=elbow+side*(s*.043)-ahead*.137+Z(size*.119);
        lamps.tube(begin,elbow,.032,.024,gold);lamps.tube(elbow,end,.025,.004,gold);
        lamps.tube(elbow,elbow+ahead*.036+Z(size*.107),.019,.004,gold);
        V q=spine(.046)+side*(s*.079);
        for(int j=1;j<=12;j++){
            double u=j/12.;
            V next=spine(.046)+ahead*(.13*sin(u*PI*1.61)-u*.12)+side*(s*(.079+.34*u))+
                Z(size*(.063*sin(u*5.1+beat*.72)-.024)*u);
            lamps.tube(q,next,.011,.008,aqua,4);q=next;
        }
    }
}
}
void LanternFish(Form& body,Form& light,double time){
    double t=time*.62;
    V p=Guardian(time);
    Carp(body,light,p,atan2(1.12*cos(2*t),1.47*cos(t)),time,1.56,true,0);
    // A waterline drawing of the dismantled landing, broken by moving ripples.
    auto reflection=[&](V a,V b,double w,C c){
        for(int j=0;j<14;j++){
            auto ripple=[&](double k){V q=FMath::Lerp(a,b,k);return q+V(.057*sin(q.Y*13+time*4),.025*sin(q.X*7+time*2),.045);};
            if(sin(j*4.31+time*3.)<-.83)continue;
            light.tube(ripple(j/14.),ripple((j+.93)/14.),w,w,tint(c,.71+.21*sin(j+time)),4);
        }
    };
    V pier=At(0,20.77);
    C amber=ink(0xe48939);
    // Broken amber traces of the jetty's steps, its two mooring posts, and a
    // lifted tiled roof reflected below the three lamps. No objects on the bridge.
    for(int j=0;j<4;j++){
        V a=pier-V(1.75+.19*j,.19*j,0);
        reflection(a,a+V(3.5+.38*j,0,0),.012,tint(amber,.78-.09*j));
    }
    for(int s:{-1,1}){
        V q=pier+V(1.96*s,.06,0);
        reflection(q,q-V(0,1.8,0),.024,amber);
        reflection(q-V(0,1.68,0),pier-V(0,1.68,0),.019,amber);
        for(int i=0;i<9;i++){
            double k=i/8.;
            V low=pier+V(2.75*s*k,-1.87-.39*pow(k,4.),0),high=pier+V(1.46*s*k,-2.87-.15*k*k,0);
            reflection(low,high,.012,tint(amber,.74));
            if(i==8)reflection(low,low+V(.21*s,-.35,0),.017,amber);
        }
    }
    for(int j=-1;j<=1;j++){
        V q=pier+V(1.73*j,.23,0);
        reflection(q,q-V(0,.64,0),.013,amber);
        for(int k=0;k<12;k++){
            double a=k*PI/6;
            reflection(q+R(a,.29),q+R(a+PI/6,.29),.015,ink(0xffd45a));
        }
        light.ball(q+Z(.1),V(.15,.21,.12),ink(0xffbd50),10);
        for(int k=0;k<12;k++){
            double width=.12+.084*cos(time*2+k*4+j);
            V at=q+V(.054*sin(k*3+time),-.31-.048*k,.07);
            light.tube(at-V(width,0,0),at+V(width,0,0),.012,.012,tint(amber,1.-k*.057),4);
        }
    }
    for(int k=0;k<65;k++){
        double u=fmod(k*.487+.34*time,1.);
        V q=p+R(k*2.4+.08*time,.51+2.43*u);q.Z=.08+u*.86;
        light.ball(q,V(.008+.024*sin(u*PI)),k%3?ink(0xffc855):ink(0x62eacc),5);
    }
}
}
using namespace Garden;
void AIsleHUD::PaintTown(){
    using namespace River;
    const auto& m=town.memory;
    const bool raining=weather==1;
    const double time=town.localTime;
    Form fauna,props,events,motes;
    const bool convalescing=Neighbours::Resting(*countryside->Album);
    linen->SetVisibility(!convalescing&&m.cloth<=ECloth::InRain);
    curtain->SetVisibility(m.Curtain());
    matForCat->SetVisibility(m.seat!=0&&raining);
    auto socket=[](UHanfuRig* model,FName joint){V p=model->GetSocketLocation(joint);return V(p.Y,p.X,p.Z)*.01;};
    // Carry the knot and borrowed parasol between islands.
    if(m.cloth==ECloth::Knot||m.umbrella==1){
        hero->RefreshBoneTransforms();
        if(m.cloth==ECloth::Knot){
            V p=socket(hero,"spine")-R(PI*.5-direction,.35)+Z(.054);
            for(int i:{-1,1}){
                props.ball(p+R(-direction,.08*i),V(.095,.065,.065),ink(0x247baf),9);
                props.tube(p,p+R(-direction,.088*i)-Z(.264+.027*sin(seconds*4.)),.036,.021,ink(0x2e77b9));
            }
            props.ball(p,V(.047),ink(0xffedc2));
        }
        if(raining&&m.umbrella==1&&!afloat&&cast<=0&&!Busy()&&!town.seated&&!InsideShop()&&!Carrying()){
            V p=socket(hero,"handR");
            props.tube(p,p+Z(.52),.023,.023,ink(0x7e441b));
            Umbrella(props,props,p+Z(.42),.86,-.14,ink(0xffb555));
        }
    }
    if(InTown()||River::Inside(focus)){
        if(InsideShop()&&River::Rooms::Side(player)>0){
            const auto kettle=River::Rooms::Work(1)+V(.081,-.54,1.17);
            for(int j=0;j<15;j++){
                const double t=fmod(.49*time+j*.256,1.);
                V wisp=kettle+V(.105*sin(t*7.+time)*t,.083*sin(15*t+j)*t,.67*t);
                props.ball(wisp,V(.016,.024,.041)*sin(t*PI),tint(ink(0xf2e3d1),.92-.43*t),6);
            }
        }
        if(convalescing){
            V signAt=At(-12.84,-4.43,Quay+1.73);
            props.box(signAt,V(.083,.52,.71),ink(0x844327));
            props.box(signAt+V(.091,0,0),V(.015,.447,.62),ink(0xf5d896));
            for(int j:{-1,1})props.tube(signAt+V(.121,.26*j,-.42),signAt+V(.121,-.26*j,.42),.039,.039,ink(0x913f24),5);
            props.tube(signAt-Z(1.76),signAt-Z(.41),.084,.074,ink(0x763722));
        }
        for(int i=0;i<4;i++){
            auto& walker=town.people[i];
            UHanfuRig* rig=neighbors[i];
            double gesture=(1.-walker.speed)*(.76+.15*sin(time*2.7+i))*(i==0?1.:i==3?.42:.79);
            rig->Pose(time+i*1.75,walker.gait,walker.speed,i==1&&convalescing?.28+.055*sin(time*3):i==3?.16+.13*sin(time*2.3):0.,false,0.,gesture);
            rig->SetWorldLocationAndRotation(World(walker.pos+Z(.024*fabs(sin(walker.gait))*walker.speed)),
                FRotator(0,FMath::RadiansToDegrees(walker.yaw)-90.,0));
            rig->RefreshBoneTransforms();
            V r=socket(rig,"handR"),l=socket(rig,"handL");
            V p=(l+r)*.5,across=(r-l).GetSafeNormal2D();
            if(i==0){
                props.box(p,V(.26,.16,.024),ink(0x76391a),atan2(across.Y,across.X));
                props.tube(p+Z(.024),p+Z(.146),.069,.102,ink(0xd2dbcd),14);
                props.tube(p+Z(.146),p+Z(.15),.085,.085,ink(0x75411e),14);
            }else if(i==1&&convalescing){
                props.tube(p-Z(.087),p+Z(.076),.095,.164,ink(0xc5e1d8),14);
                props.tube(p+Z(.077),p+Z(.085),.147,.147,ink(0x7f542b),14);
                for(int k=0;k<7;k++){
                    const double h=fmod(.38*time+.137*k,1.);
                    motes.ball(p+V(.06*sin(5*h+time),.013*k,.091+.57*h),V(.011*(1.-h)+.002),ink(0xffdf9c),5);
                }
            }else if(i==1){
                for(int k=0;k<10;k++){
                    V a=FMath::Lerp(l,r,k*.1),b=FMath::Lerp(l,r,(k+1)*.1);
                    props.face(a,b,b-Z(.34+.02*cos(k+1)),a-Z(.34+.02*cos(k)),ink(k%4?0x2359a7:0xb6e0de));
                }
            }else if(i==2){
                props.tube(r-Z(.28),r+Z(.69),.037,.027,ink(0xa96f31));
                props.tube(r+Z(.13),r+Z(.62),.124,.039,ink(0xe6ab63),10);
                props.tube(r+Z(.21),r+Z(.24),.131,.131,ink(0x983221));
            }else for(int j=0;j<3;j++)for(int k=0;k<16;k++){
                auto rope=[&](double a){return l+across*(.16*cos(a)+.013*j)+Z(.184*sin(a)-.17+.022*j);};
                props.tube(rope(PI*k/8),rope(PI*(k+1)/8),.016,.016,ink(0xc08e4e),5);
            }
        }
        for(int i=0;i<9;i++){
            double t=.32*time+2.41*i,y=-15.+4.17*i+1.6*sin(2*t+i);
            double distance=1.78+1.12*sat(boatSpeed)*sat(1.-fabs(y-boatPos.Y)/5.);
            V p=At(distance*cos(t),y,-.15+.027*sin(time*1.76+i));
            Carp(fauna,motes,p,atan2(3.2*cos(2*t+i),-distance*sin(t)),time,.68+.06*(i%3),false,i);
        }
        if(m.wet){
            for(int i=0;i<3;i++)for(int j=0;j<10;j++){
                auto arc=[&](int k){return floorAt(Grove)+V(.076*(k-5),-.432,.68+i*.16+.04*sin(k*.69+i));};
                motes.tube(arc(j),arc(j+1),.016,.016,ink(0x69cdc5),5);
            }
            double f=fmod(time,16.)/16.;
            Fly(fauna,At(18.5-23*f,25.-6*f,4.8+1.63*sin(f*PI)),PI+.25,time,.3,.87,.11);
        }
        for(int i=0;i<64;i++){
            double a=i*2.4+.89*time,y=24.*sin(i*6.72)+.83*sin(a);
            V p=At((i%2?1:-1)*(4.79+1.14*cos(a)),y,1.36+.63*sin(a*1.68));
            if(night||weather==3)motes.ball(p,V(.013+.032*sq(cos(a*2))),ink(i%3?0xffd65d:0x8cfdd8),5);
            else if(i%4==0&&!raining&&weather!=4){
                fauna.tube(p-R(a,.12),p+R(a,.07),.012,.019,ink(0x349594),5);
                for(int j:{-1,1}){
                    V w=R(a+1.57,.14*j)+Z(.09*cos(time*23+i));
                    fauna.face(p-R(a,.031),p+w,p+w+R(a,.037),p+R(a,.028),ink(0x9ae8d5));
                }
            }
        }
        if(town.spirit)LanternFish(fauna,events,time);
        else if(night&&m.wet&&weather==0){
            for(int j=0;j<27;j++){
                double a=j*PI*2./27;
                motes.ball(At(0.,15.33,.06)+R(a,1.31+.23*sin(time*1.82)),V(.037),ink(0xffbe5b),6);
            }
        }
    }
    auto push=[](Mesh* mesh,Form& f,bool fixed){
        mesh->SetVisibility(f.points.Num()>0);
        if(f.points.Num())f.send(mesh,fixed);
    };
    push(wildlife,fauna,true);push(ghost,events,false);push(sparkles,motes,true);push(tackle,props,false);
}
