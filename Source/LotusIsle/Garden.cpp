#include "Garden.h"
#include "Animals/AnimalForms.h"
namespace Garden {

// Cup-shaped blossom with two staggered layers and curved blades.
void Flower(Form& f,V root,double size,C col){
    V q=root+Z(size);
    f.tube(root,q,size*.022,size*.012,ink(0x538047),5);
    for(int i=0;i<5;i++){
        V u=R(i*2.4+root.X),v=R(i*2.4+root.X+1.57);
        V k=root+Z(size*.18),w=k+(u*.31+Z(.22))*size,t=k+(u*.61+Z(.36))*size;
        f.face(k,w-v*.136*size,t,w+v*.136*size,ink(i%2?0x719c41:0x408051),1.19);
    }
    for(int i=0;i<11;i++){
        double a=i*2.40;
        V u=R(a),v=R(a+1.57),m=q+(u*.21+Z(.056))*size;
        V t=q+(u*(i<6?.362:.23)+Z(i<6?.125:.25))*size;
        V r=v*.126*size;
        f.face(q,m-r,t-r*.45,t,tint(col,.83),1.29);
        f.face(q,t,t+r*.45,m+r,tint(col,.91),1.14);
    }
    f.ball(q+Z(.098*size),V(.108*size),ink(0xffb325),8);
}
static void Pavilion(Form& stone,Form& f,Form& roof,Form& lit){
    C red=ink(0x9b341e),wood=ink(0x542923),tile=ink(0x3c4551),edge=ink(0x728499),gold=ink(0xd59a46);
    V p=Hall+Z(3.66);
    stone.tube(p-Z(.63),p-Z(.14),3.12,3.05,ink(0xa69c84),36);
    stone.tube(p-Z(.14),p,3.14,3.14,ink(0xded8c5),36);
    for(int i=0;i<72;i++){
        V a=R(i*PI/36.,2.89),b=R((i+1)*PI/36.,2.89);
        stone.tube(p+a,p+b,.016,.016,ink(0x695740),5);
        if(i%3==0)stone.tube(p+a*.84,p+a,.012,.012,ink(0x735441),5);
        double k=.14+.103*cos(i*PI/6.);
        stone.tube(p+a*k,p+b*(.14+.103*cos((i+1)*PI/6.)),.016,.016,ink(0x767e71),5);
    }
    // Six roof gores. The corner lift increases towards the eaves.
    for(int j=0;j<6;j++){
        double a=PI*j/3;
        V u=R(a),v=R(a+PI/3),A=p+u*2.49,B=p+v*2.49;
        stone.tube(A,A+Z(.32),.26,.23,ink(0xdad0ae));
        f.tube(A+Z(.28),A+Z(3.25),.146,.127,red,14);
        for(double z:{.32,2.68,2.94}) f.tube(A+Z(z),A+Z(z+.07),.16,.16,gold);
        f.tube(A+Z(2.9),B+Z(2.9),.18,.18,red);
        for(int i=0;i<8;i++){
            V q=FMath::Lerp(A,B,i/8.);
            V a0=FMath::Lerp(A,B,(i+.5)/8.);
            V b0=FMath::Lerp(A,B,(i+1)/8.);
            f.tube(q+Z(2.65),a0+Z(2.85),.022,.022,gold,5);
            f.tube(a0+Z(2.85),b0+Z(2.65),.022,.022,gold,5);
            if(j!=4&&j!=1)f.tube(q+Z(.12),q+Z(.73),.045,.045,red,5);
        }
        for(double h:{.18,.75,2.63,3.04})if((j!=4&&j!=1)||h>1)f.tube(A+Z(h),B+Z(h),.077,.077,wood);
        for(double sign:{-1.,1.})
            f.tube(A+Z(2.36),A+Z(3.18)+R(a+sign*PI*.5,.84),.085,.11,red);
        auto surface=[&](double t,double s){
            return p+FMath::Lerp(u,v,s)*(.11+3.72*t)+Z(3.18+2.44*pow(1-t,2.5)+.94*pow(t,4.)*sq(s*2-1));
        };
        for(int i=0;i<22;i++){
            double b=i/22.,d=(i+1)/22.;
            for(int k=0;k<11;k++){
                double t=k/11.,e=(k+1)/11.;
                V q=surface(t,b),w=surface(e,b);
                roof.face(q,w,surface(e,d),surface(t,d),tint(tile,.86+.039*((i*7+k*3)%6)));
                roof.tube(q,w,.013+t*.028,.013+e*.028,i==0?edge:ink(0x586370),5);
                if(k>3){
                    roof.tube(w+Z(.006),surface(e,d)+Z(.006),.016,.016,ink(0x657686),5);
                    roof.tube(w-Z(.023),surface(e,d)-Z(.023),.016,.016,ink(0x172232),5);
                }
                if(!i)roof.tube(q+Z(.08),w+Z(.08),.106,.106,edge,8);
            }
            V round=surface(1,b)+FMath::Lerp(u,v,b)*.103;
            roof.ball(round,V(.067),ink(0x47556a),9);
            roof.ball(round+FMath::Lerp(u,v,b)*.063,V(.027),gold,7);
            roof.tube(surface(1,b),surface(1,d),.09,.09,edge);
            roof.tube(surface(1,b)-Z(.13),surface(1,d)-Z(.13),.08,.08,wood);
        }
        for(int i=0;i<3;i++){
            V block=A+Z(2.83+i*.17)+u*(.16*i);
            f.box(block,V(.21+.078*i,.24+.11*i,.09),i==1?gold:wood,a);
        }
        if(j!=4&&j!=1){
            V out=R(a+PI/6);
            f.box((A+B)*.5-out*.13+Z(.41),V(.168,1.18,.055),wood,a+PI/6);
            for(double d:{.16,.84}){
                V leg=FMath::Lerp(A,B,d)-out*.15;
                f.tube(leg,leg+Z(.4),.064,.056,red);
            }
        }
        V tip=surface(1,0);
        roof.tube(tip,tip+u*.27+Z(.55),.16,.024,edge);
        V q=tip-u*.41;
        f.tube(q-Z(.74),q,.017,.017,wood);
        lit.ball(q-Z(.99),V(.21,.21,.31),ink(0xf45419),16);
        for(int n=0;n<8;n++){
            V arm=R(n*PI/4);
            V b=q-Z(.99)+arm*.21;
            f.tube(q-Z(.714)+arm*.096,b,.009,.011,red,4);
            f.tube(b,q-Z(1.26)+arm*.086,.011,.009,red,4);
        }
        for(double h:{.71,1.25})f.tube(q-Z(h),q-Z(h+.055),.113,.113,gold);
        f.tube(q-Z(1.3),q-Z(1.63),.022,.044,red);
    }
    roof.tube(p+Z(5.44),p+Z(6.49),.26,.026,wood);
    roof.ball(p+Z(5.87),V(.218),gold);
}
void BuildGarden(Form& f,Form& leaves,Form& roof,Form& lit,Form& soil,Form& decking){
    FRandomStream rng(365);
    auto r=[&](double lo=0,double hi=1){return rng.FRandRange(lo,hi);};
    C stone=ink(0xb5b2a0),timber=ink(0x866142),red=ink(0xa94626);
    auto path=[](V p){
        const double x=p.X,y=p.Y;
        return FMath::Min(FMath::Min(fabs(y+5.25-1.05*sin(x*.72))+.6*FMath::Max(0.,fabs(x)-9.7),
            fabs(y+.3*sin(x))+.75*FMath::Max(0.,7.-x)),
            FMath::Min(fabs(x-9+.6*sin(y))+.85*FMath::Max(0.,fabs(y+2.3)-2.9),
            FMath::Min(fabs(x+7.26-.6*cos(y))+.7*FMath::Max(0.,fabs(y)-5.2),fabs(x)+FMath::Max(0.,-5.-y))));
    };
    // Colour and shade terrain at each sampled vertex.
    for(int i=-76;i<=160;i++)for(int j=-55;j<=55;j++){
        double x=i*.2,y=j*.2;
        if(bank(x,y)>1.015)continue;
        int k=soil.points.Num();
        for(V d:{V(0,0,0),V(.2,0,0),V(.2,.2,0),V(0,.2,0)}){
            V p=V(x,y,0)+d;double h=land(p.X,p.Y);
            V n(land(p.X-.08,p.Y)-land(p.X+.08,p.Y),land(p.X,p.Y-.08)-land(p.X,p.Y+.08),.16);
            double m=FMath::PerlinNoise2D(FVector2D(p.X,p.Y)*.49);
            C hue=FMath::Lerp(ink(0x557d39),ink(0xa6b747),float(sat(.5+m)));
            hue=FMath::Lerp(hue,ink(0xd8b780),float(sat(1.67-path(p)+m*.52)));
            if(h<.29)hue=ink(0xa39267);
            soil.vert(p+Z(h),n,tint(hue,.93+.19*m));
        }
        soil.tri(k,k+1,k+2);soil.tri(k,k+2,k+3);
    }
    for(int i=0;i<15;i++){
        double y=-3+i*.34,z=.72+2.85*(i+1)/15.;
        double mid=.45*sin(i*2.4);
        for(int side:{-1,1}){
            double w=.5*(1.645-mid*side);
            f.box(V(mid+side*w,y+.17,z-.145),V(w-.009,.174,.15),tint(stone,r(.84,1.16)));
            f.box(V(1.65*side,y+.17,z-.14),V(.146,.17,.235),tint(stone,r(.77,.99)));
            f.tube(V(1.68*side,y,z+.094),V(1.68*side,y+.34,z+.118),.052,.045,ink(0x737750),7);
        }
    }
    Pavilion(f,decking,roof,lit);
    for(int i=0;i<26;i++){
        double x=11.5+(i+.5)*7/26;
        V p=floorAt(V(x,0,0));
        decking.box(p-Z(.094),V(.132,1.28,.09),tint(timber,r(.88,1.25)),0);
        for(double sign:{-1.,1.}){
            V q=p+V(0,sign*1.18,0),a=floorAt(V(x-.29,sign*1.18,0));
            if(i%3==0)decking.tube(q-Z(.35),q+Z(1),.08,.08,red);
            for(double h:{.37,.84})decking.tube(a+Z(h),q+Z(h),.06,.06,red);
            decking.tube(a-Z(.21),q-Z(.21),.16,.16,ink(0x4a2d23));
        }
    }
    for(int j=0;j<24;j++){
        V p(-10,-4.75-(j+.5)*.29,.63);
        decking.box(p,V(1.27,.14,.09),tint(timber,r(.85,1.15)));
        if(j%7==2)for(int i:{-1,1}){
            V q=p+V(i*1.16,0,0);
            decking.tube(q-Z(1),q+Z(.52),.12,.12,timber);
            decking.tube(q+Z(.33),q+Z(.44),.13,.13,ink(0xc39757));
        }
    }
    // Bluestone paving follows the lane. Leave gaps for the dirt path.
    for(int i=-12;i<=12;i++){
        double x=.767*i,y=-5.25-1.05*sin(x*.72);
        if(fabs(x)<1.2||bank(x,y)>.84)continue;
        V a(x,y+.22*cos(i),0);
        f.ball(floorAt(a)-Z(.061),V(.451,.34,.067),tint(stone,r(.86,1.16)),13,.27,r(-.34,.44));
    }
    for(int i=0;i<21800;i++){
        V p(r(-14,32),r(-10,10),0);
        if(p.X>20.32&&p.X<27.55&&p.Y<-1.38&&p.Y>-4.39)continue;
        bool nearPlant=false;for(V a:Herbs)nearPlant|=gap(a,p)<.78;if(nearPlant)continue;
        if(gap(p,Tea)<.91||gap(p,Pine)<1.05||bank(p.X,p.Y)>.96||gap(p,Hall)<3.2||path(p)<r(.76,1.47)||(fabs(p.X)<1.97&&p.Y>-3.3))continue;
        p.Z=land(p.X,p.Y)-.04;
        double t=r(0,6.28),s=r(.1,.32);
        C hue=ink(i%3?0x81943a:0x426631);
        for(int j=0;j<6;j++){
            V q=p+R(t+j,r(0,.15)),x=R(t+j+1.57,s*.055),y=R(t+j,s*.38)+Z(s*r(.6,1.3));
            leaves.face(q-x,q+x,q+y+x*.07,q+y-x*.07,tint(hue,r(.52,.89)),1.67);
        }
        if(i%18==0)Flower(leaves,p,s+.097,ink((i/18)%3?(i/18)%2?0xffaf9d:0xffffe7:0xd4a4f4));
    }
    for(int i=0;i<780;i++){
        V p(r(-18,33),r(-14,13),.032);
        double shore=bank(p.X,p.Y);
        if(shore<1.02||shore>1.43||sin(p.X*.86)*cos(p.Y*.57)<-.04)continue;
        if(fabs(p.X+10)<1.61&&p.Y<0)continue;
        double s=r(.104,.336);
        V last=p;
        for(int j=0;j<=17;j++){
            double t=i+.24+j*5.86/17.;
            V tip=p+R(t,s*(.92+.072*sin(7*t)))+Z(.018+.018*sin(t*3));
            if(j){
                int b=leaves.vert(p+Z(.005),Z(1),ink(0x538c51));
                leaves.vert(last,Z(1),ink(0x6f9c55));leaves.vert(tip,Z(1),ink(0x799e60));
                leaves.tri(b,b+1,b+2);
                if(j%2)leaves.tube(p+Z(.009),tip,.006,.001,ink(0x8da35e),3);
            }
            last=tip;
        }
        if(i%5==0){
            V q=p+Z(.185);
            leaves.tube(p,q,.019,.013,ink(0x5e8843));
            for(int j=0;j<19;j++){
                double a=j*2.4,h=j/19.;
                V u=R(a),d=R(a+PI/2,.068-h*.035);
                V b=q+u*.042,m=q+u*(.16-.085*h)+Z(.052+.075*h),top=q+u*(.25-.19*h)+Z(.105+.174*h);
                C hue=ink(j<9?0xeb7f9c:0xffdfde);
                leaves.face(b,m-d,top,m+Z(.031),hue,1.27);
                leaves.face(b,m+Z(.031),top,m+d,tint(hue,1.15),1.05);
            }
            leaves.ball(q+Z(.12),V(.05),ink(0xffb536));
        }
    }
    for(V p:{V(-6,-5,0),V(6,-5.8,0),V(20,-2,0),V(10,1.65,0),V(-2,-3.2,0),V(2,-3.2,0),V(18.8,1.64,0),V(-8,-6,0)}){
        p=floorAt(p);
        f.tube(p-Z(.19),p+Z(.2),.43,.29,stone,6);
        f.tube(p+Z(.15),p+Z(.87),.19,.14,stone,6);
        f.tube(p+Z(.76),p+Z(.94),.28,.36,stone,6);
        lit.tube(p+Z(.94),p+Z(1.41),.24,.24,ink(0xffb346),6);
        for(int i=0;i<6;i++){V q=p+R(i*PI/3,.245);f.tube(q+Z(.93),q+Z(1.43),.033,.033,ink(0x403128),4);}
        f.tube(p+Z(1.4),p+Z(1.74),.49,.07,ink(0x4c585f),6);
        f.ball(p+Z(1.78),V(.103),stone);
    }
}

void Kitten(Form& f,double t,double stride,double nap,double cuddle,double eat){
    using namespace AnimalArt;
    C fur=ink(0xf99531),ivory=ink(0xfff1ce),dark=ink(0x342129),stripe=ink(0xbb4717),pink=ink(0xeaa08b);
    const int first=f.points.Num();
    nap=sat(nap);eat=sat(eat);cuddle=sat(cuddle);
    const double breath=.007*sin(t*2.7),belly=.326-.119*nap+breath;
    V body(0,0,belly);
    Sweep(f,{{V(0,-.374,belly),.018,.026},{V(0,-.299,belly),.161,.163},
             {V(0,-.16,belly+.01),.216+.02*nap,.205},{V(0,.038,belly+.008),.211,.216},
             {V(0,.209,belly+.025),.172,.185},{V(0,.3,belly+.063),.119,.141},
             {V(0,.325,belly+.075),.025,.035}},V(-1,0,0),fur,tint(ivory,.95),14);
    for(int i:{-1,1})for(int j:{-1,1}){
        const double swing=stride*i*j,lift=FMath::Max(0.,swing)*(1.-nap);
        V root=body+V(.132*i,.183*j,.018);
        V paw(.137*i+nap*(.07+.026*j),.208*j+swing*.092+nap*.106,.057+.073*lift);
        V elbow=FMath::Lerp(root,paw,.52)+V(.018*i,-.048*j,.015);
        Joint(f,root,elbow,paw,.077,.047,fur,8);
        f.ball(paw,V(.073,.102,.054),ivory,10);
        for(int toe:{-1,1})f.tube(paw+V(.022*toe,.067,.012),paw+V(.022*toe,.087,-.005),.003,.002,stripe,4);
    }
    for(int i=-1;i<=1;i++)for(int side:{-1,1}){
        V a=body+V(.029*side,i*.122,.208-.016*abs(i));
        V b=body+V(.19*side,i*.122-.025,.123);
        f.tube(a,b,.021,.009,stripe,6);
    }
    auto tail=[&](double u){
        V awake(.105*sin(t*2.1+u*1.7)+.065*cuddle,-.29-.31*sin(u*1.75),.315+.55*u-.061*u*u);
        V curled(.33*sin(u*2.65),-.34*cos(u*2.65),.116+.027*sin(u*PI));
        return FMath::Lerp(awake,curled,nap);
    };
    Sweep(f,{{tail(0),.068,.062},{tail(.16),.064,.061},{tail(.32),.059,.056},
             {tail(.48),.055,.052},{tail(.64),.05,.047},{tail(.8),.044,.043},
             {tail(.94),.033,.033},{tail(1.),.006,.006}},V(1,0,0),fur,stripe,9);
    for(int i=1;i<4;i++){
        const double a=i*.21;
        f.tube(tail(a),tail(a+.045),.055-.014*a,.054-.014*a,stripe,8);
    }
    f.ball(tail(.974),V(.031),ivory,8);
    const int headStart=f.points.Num();
    V h(.119*nap+cuddle*.085*sin(t*6),.314+.09*eat,.555-.307*nap-.241*eat+.052*eat*cos(t*9)+.063*cuddle);
    Sweep(f,{{h+V(0,-.209,-.018),.025,.034},{h+V(0,-.146,.008),.194,.194},
             {h+V(0,-.026,.014),.242,.218},{h+V(0,.101,-.012),.207,.177},
             {h+V(0,.184,-.039),.162,.139},{h+V(0,.226,-.06),.047,.061}},
             V(-1,0,0),fur,ivory,16);
    for(int side:{-1,1})f.ball(h+V(side*.054,.207,-.064),V(.071,.056,.054),ivory,10);
    const double blink=pow(sat((cos(t*.86)-.976)/.024),2.);
    const double open=1.-FMath::Max(FMath::Max(nap,sat(cuddle*1.7)),blink);
    for(int i:{-1,1}){
        V a=h+V(i*.169,-.037,.126);
        V tip=a+V(i*(.045+.022*sin(t*1.8+i)),.018,.207-.036*nap);
        V left=a+V(-.102,0,-.011),right=a+V(.102,0,-.011);
        f.face(left,tip,right,a+V(0,-.075,.026),fur);
        f.face(left+V(.018,.016,.017),a+V(0,.057,.065),tip+V(0,.009,-.025),right+V(-.018,.016,.017),pink);
        f.tube(left,tip,.018,.007,fur,6);f.tube(tip,right,.007,.018,fur,6);
        V eye=h+V(i*.107,.209,.028);
        Eye(f,eye,V(0,1,0),.039,open,ink(0x6f9345),fur,ivory);
        f.ball(eye+V(0,.022,0),V(.007,.009,.034*FMath::Max(.035,open)),dark,8);
        V lid=eye+V(0,.017,.035*open);
        f.tube(lid-V(.035,0,.002),lid+V(.035,0,-.002),.003,.003,dark,5);
        for(int j=0;j<3;j++){
            V p=h+V(.122*i,.216,-.061-.028*j);
            f.tube(p,p+V(i*.213,.017,.045-.031*j),.005,.002,ivory,4);
        }
        f.tube(h+V(.045*i,.119,.147),h+V(.082*i,.168,.084),.014,.009,stripe,6);
        f.tube(h+V(.172*i,.115,.002),h+V(.217*i,.063,-.037),.015,.007,stripe,6);
    }
    V nose=h+V(0,.259,-.039);
    f.face(nose+V(-.023,0,.008),nose+V(0,.009,-.018),nose+V(.023,0,.008),nose+Z(.015),ink(0x9b4e41));
    f.tube(nose-Z(.015),nose-Z(.042),.004,.003,dark,5);
    for(int side:{-1,1})f.tube(nose-Z(.042),nose+V(.038*side,-.006,-.052),.003,.002,dark,5);
    // Mesh vertices already use Unreal axes. Keep the head's animated pivot
    // while narrowing the cheeks and lowering the forehead.
    const V headScale(.82,.82,.9),headPivot=World(h);
    for(int i=headStart;i<f.points.Num();i++){
        f.points[i]=headPivot+(f.points[i]-headPivot)*headScale;
        f.normals[i]=(f.normals[i]/headScale).GetSafeNormal();
    }
    V collar=body+V(0,.214,.042);
    Loop(f,collar,V(1,0,0),Z(1),.171,.145,.018,ink(0xc52f28),16,5);
    V bell=collar+V(0,.07,-.157);
    f.ball(bell,V(.045,.039,.047),ink(0xffc534),10);
    f.tube(bell+V(-.022,.033,-.007),bell+V(.022,.033,-.007),.004,.004,dark,5);
    // A longer, lighter kitten leaves the traveller's supporting hands visible.
    // Scaling around the mesh origin retains its ground and carrying anchor.
    const V kittenScale(.78,.64,.64);
    for(int i=first;i<f.points.Num();i++){
        f.points[i]=f.points[i]*kittenScale;
        f.normals[i]=(f.normals[i]/kittenScale).GetSafeNormal();
    }
}
}
