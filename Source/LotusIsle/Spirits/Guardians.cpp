#include "World/LandscapeArt.h"
#include "Birds.h"
#include "Animals/AnimalForms.h"

namespace Isles {
using namespace Garden;
using namespace AnimalArt;
namespace {
// Rings, local right, local up. Separate taper, height and side offsets let the
// spine curve through the tail instead of rotating a rigid ellipsoid.
void Blended(Form& f,V p,V front,V side,std::initializer_list<V> cross,
             TFunctionRef<double(int)> wave,C upper,C lower,int k){
    const V* section=cross.begin();
    const int count=int(cross.size());
    int start=f.points.Num();
    for(int j=0;j<count;j++){
        V b=section[j];
        const int previous=FMath::Max(0,j-1),next=FMath::Min(count-1,j+1);
        const double dx=section[next].X-section[previous].X;
        const double widthSlope=(section[next].Y-section[previous].Y)/(fabs(dx)>.001?dx:.001);
        const double depthSlope=(section[next].Z-section[previous].Z)/(fabs(dx)>.001?dx:.001);
        const double bend=(wave(next)-wave(previous))/(fabs(dx)>.001?dx:.001);
        for(int i=0;i<k;i++){
            double a=2*PI*i/k,c=cos(a),s=sin(a);
            V n=(side*(c/b.Y)+Z(s/b.Z)-front*(c*c*widthSlope/b.Y+s*s*depthSlope/b.Z+c*bend/b.Y)).GetSafeNormal();
            V q=p+front*b.X+side*(b.Y*cos(a)+wave(j))+Z(sin(a)*b.Z);
            f.vert(q,n,FMath::Lerp(lower,upper,float(sat(.62+sin(a)*.85))));
            if(j){
                int m=start+(j-1)*k+i,o=start+(j-1)*k+(i+1)%k;
                f.tri(m,m+k,o);f.tri(o,m+k,o+k);
            }
        }
    }
}
}

void FMotion::Deer(V p,double angle,double s,double walk,bool spirit,double bow){
    V front=R(angle),side=R(angle+PI/2);
    double phase=t*7.12;
    auto at=[&](double x,double y,double z){return p+s*(front*x+side*y+Z(z));};
    C coat=ink(spirit?0x569582:0xad6338),white=ink(spirit?0xf1ffed:0xf3e1be),
      dark=ink(spirit?0x25554b:0x512916),black=ink(0x16191a),horn=ink(spirit?0xe6c475:0x704027);
    double bob=.021*walk*cos(phase*2)+.009*sin(t*2.46),base=.974+bob;
    V belly=at(0,0,base);
    Sweep(body,{{at(-.704,0,base),.02*s,.036*s},{at(-.576,0,base+.025),.192*s,.259*s},
                {at(-.36,0,base+.01),.257*s,.319*s},{at(-.068,0,base),.246*s,.322*s},
                {at(.21,0,base+.018),.226*s,.304*s},{at(.436,0,base+.04),.239*s,.331*s},
                {at(.602,0,base+.08),.117*s,.235*s},{at(.652,0,base+.109),.025*s,.047*s}},
                side,coat,white,16);
    body.ball(at(-.738,0,base+.105),V(.141,.111,.139)*s,white,10,0,angle);
    Sweep(body,{{at(-.649,0,base+.17),.084*s,.092*s},
                {at(-.792,.034*sin(t*3.),base+.193),.079*s,.083*s},
                {at(-.951,.067*sin(t*3.-.4),base+.115),.009*s,.016*s}},side,coat,white,8);
    V poll=at(.816+.337*bow,0,1.574-1.04*bow+bob);
    V chest=at(.437,0,base+.064);
    Sweep(body,{{chest-Z(.151*s),.166*s,.163*s},{chest,.25*s,.264*s},
                {FMath::Lerp(chest,poll,.36)-front*.036*s,.19*s,.197*s},
                {FMath::Lerp(chest,poll,.72),.142*s,.158*s},{poll,.128*s,.137*s}},side,coat,white,12);
    body.tube(chest+front*(.12*s)-Z(.088*s),poll+front*(.077*s)-Z(.082*s),.136*s,.094*s,white,12);
    V head=poll+front*.083*s;
    body.ball(head,V(.273,.172,.218)*s,coat,16,0,angle);
    V nose=head+front*.33*s-Z((.11+.137*bow)*s);
    body.tube(head,nose,.163*s,.094*s,coat,12);
    body.ball(nose-Z(.031*s),V(.116,.116,.079)*s,white,12,0,angle);
    body.ball(nose+front*.068*s+Z(.038*s),V(.066,.092,.064)*s,dark,11,0,angle);
    for(int k:{-1,1}){
        V right=side*k;
        V eye=head+(front*.127+right*.143+Z(.028))*s;
        const double blink=pow(sat((cos(t*.91+.8)-.985)/.015),2.);
        Eye(body,eye,right,.046*s,1.-blink,black,coat,white);
        glow.ball(eye+(front*.021+right*.024+Z(.018))*s,V(.013*s),white,6);
        body.tube(eye+Z(.07*s)-front*.051*s,eye+Z(.064*s)+front*.09*s,.016*s,.009*s,white,5);
        V ear=head+(right*.12-front*.1+Z(.118))*s;
        V tip=ear+(right*.241-front*.114+Z(.229+.032*sin(5*t+k)))*s;
        V mid=(ear+tip)*.5;
        body.face(ear-front*.056*s,mid-front*.097*s,tip,mid+front*.097*s,coat);
        body.face(ear+front*.042*s,mid+front*.114*s,tip,mid-front*.071*s,coat);
        body.face(ear+front*.052*s,mid+front*.103*s,tip-Z(.036*s),mid-front*.059*s,ink(0xd4a17a));
        body.tube(ear,tip,.022*s,.004*s,coat,6);
        if(spirit||s>.91){
            V a=head+(right*.088+Z(.16))*s;
            for(int j=0;j<5;j++){
                V b=a+(right*(.08+.04*cos(j))+front*(.094-.064*j)+Z(.138))*s;
                body.tube(a,b,(.043-j*.006)*s,(.036-j*.007)*s,horn,7);
                if(j>0){
                    V c=a+(front*.167-right*.028+Z(.18))*s;
                    body.tube(a,c,.024*s,.003*s,horn,6);
                    if(spirit){
                        V d=c+Z(.083*s)+right*.127*s;
                        glow.face(c,c+front*.045*s+Z(.069*s),d,c-front*.061*s+right*.064*s,ink(j%2?0x87db54:0x5ce9c6));
                        glow.ball(c,V(.026*s),ink(0xd3ffc1),7);
                    }
                }
                a=b;
            }
            if(spirit)glow.ball(a,V(.034*s),ink(0xffcf6d),7);
        }
        for(int j=0;j<17;j++){
            double x=-.53+.056*j,z=.106+.083*sin(2.46*j);
            V q=at(x,k*(.246*sqrt(sat(1-sq(x/.69)-sq(z/.331)))+.003),base+z);
            (spirit?glow:body).ball(q,V(.032,.015,.027)*s,white,6,0,angle);
        }
        for(int j:{-1,1}){
            // Hind and fore joints fold in different directions.
            double phi=phase+(k*j<0?PI:0.)+(j>0?.64:0.);
            double lift=sat(cos(phi))*walk,advance=sin(phi)*walk;
            V hip=at(.456*j,.139*k,base+.012);
            V knee=at(.429*j+.163*advance-(j>0?.032:-.126),.148*k,.56+.079*lift);
            V hock=at(.482*j+.19*advance-(j<0?.074:0.),.153*k,.333+.133*lift);
            V foot=at(.458*j+.307*advance-.091*lift,.15*k,.088+.203*lift);
            foot.Z=FMath::Lerp(foot.Z,height(foot)+s*(.088+.203*lift),.88);
            body.tube(hip,knee,.139*s,.063*s,coat,11);
            body.ball(knee,V(.071*s),coat,8);
            body.tube(knee,hock,.064*s,.041*s,dark,8);
            body.tube(hock,foot,.042*s,.038*s,white,8);
            for(int toe:{-1,1})body.ball(foot-Z(.038*s)+front*.032*s+side*(toe*.033*s),V(.083,.031,.052)*s,dark,8,0,angle);
        }
    }
    if(spirit){
        V necklace=FMath::Lerp(chest,poll,.59)+front*.172*s;
        glow.ball(necklace-Z(.098*s),V(.061*s),ink(0xffbe4f),9);
        for(int j=0;j<36;j++){
            double a=j*2.4+t*.57;
            V q=belly+R(a,s*(.94+.47*sin(j*8.1)))+Z((.26+.85*sin(1.4*a))*s);
            glow.ball(q,V(.012+.014*sq(cos(t+j))),ink(j%4?0x52e7c9:0xe9df79),5);
        }
    }
}

void FMotion::Butterfly(V p,double angle,double s,int style){
    V fwd=R(angle),side=R(angle+1.571);
    C shell=ink(0x473335);
    Sweep(body,{{p-fwd*.215*s,.004*s,.006*s},{p-fwd*.14*s,.024*s,.027*s},
                {p-fwd*.045*s,.03*s,.035*s},{p+fwd*.055*s,.041*s,.046*s},
                {p+fwd*.137*s,.027*s,.031*s}},side,shell,ink(0x8d6874),8);
    body.ball(p+fwd*.166*s,V(.043*s),shell,9);
    C outside=ink(style==0?0x6c347e:style==1?0xb76427:0x345388);
    C core=ink(style==0?0xf697cb:style==1?0xffce52:0x64cde2);
    for(int k:{-1,1}){
        double beat=.37+.67*sin(t*(s>1?8.2:16.3)+angle)+.09*sin(t*(s>1?16.4:32.6));
        V w=side*(k*cos(beat))+Z(sin(beat));
        V antenna=p+(fwd*.266+side*k*.083+Z(.072))*s;
        body.tube(p+fwd*.151*s,p+(fwd*.226+side*k*.043+Z(.083))*s,.007*s,.005*s,outside,5);
        body.tube(p+(fwd*.226+side*k*.043+Z(.083))*s,antenna,.005*s,.003*s,outside,5);
        body.ball(antenna,V(.012*s),ink(0xffd477),6);
        for(int leg=0;leg<3;leg++){
            V root=p+fwd*((.054-.052*leg)*s)-Z(.021*s);
            V bend=root+(side*k*.066-fwd*.025-Z(.043))*s;
            body.tube(root,bend,.005*s,.004*s,shell,4);
            body.tube(bend,bend+fwd*.063*s-Z(.026*s),.004*s,.002*s,shell,4);
        }
        for(int j:{-1,1}){
            auto edge=[&](double a){
                double len=(j>0?.33:.22);
                return (w*(len*(1.+.96*cos(a)))+fwd*(j*(.088+.21*sin(a)+.139*cos(a))))*s;
            };
            V normal=(fwd^w)*k;
            const int sections=s>1.?16:12;
            for(int l=0;l<sections;l++){
                V a=edge(l*2.*PI/sections),b=edge((l+1)*2.*PI/sections);
                V center=p+normal*(.015*s);
                V innerA=p+a*.78+normal*.009*s,innerB=p+b*.78+normal*.009*s;
                if((((innerA-center)^(innerB-center))|normal)>=0){
                    Triangle(body,center,innerA,innerB,core);
                    body.face(innerA,p+a,p+b,innerB,outside);
                    Triangle(body,p-normal*.009*s,p+b,p+a,tint(outside,.83));
                }else{
                    Triangle(body,center,innerB,innerA,core);
                    body.face(innerB,p+b,p+a,innerA,outside);
                    Triangle(body,p-normal*.009*s,p+a,p+b,tint(outside,.83));
                }
                if(l%4==0){
                    body.tube(center,p+a*.9,.004*s,.002*s,tint(outside,.73),4);
                    glow.ball(p+a*.713+normal*.014*s,V(.018*s),ink(0xffd477),5);
                }
            }
        }
    }
}
void FMotion::Whale(V p,double heading){
    V u=R(heading),v=R(heading+PI*.5);
    auto curve=[&](int j){return .053*j*sin(1.86*t-.42*j);};
    const std::initializer_list<V> sections={{3.19,.063,.073},{3.08,.48,.46},{2.66,.86,.8},{1.89,1.16,1.07},{1.11,1.25,1.12},
        {.36,1.18,1.13},{-.61,.99,.92},{-1.6,.75,.72},{-2.23,.53,.51},{-2.93,.32,.34},{-3.63,.134,.172}};
    Blended(body,p,u,v,sections,curve,ink(0x294579),ink(0xa3dbd9),24);
    for(int k:{-1,1}){
        V d=v*k;
        V eye=p+u*2.03+d*(1.117+curve(3)*k)+Z(.089);
        Eye(body,eye,d,.094,1.-pow(sat((cos(t*.41)-.991)/.009),2.),ink(0xe8b872),ink(0x294579),ink(0xe9ffff));
        body.ball(eye+d*.06,V(.044),ink(0x142a3c),8);
        body.tube(p+u*2.86+d*.31-Z(.26),p+u*1.87+d*1.035-Z(.2),.018,.012,ink(0x213957),6);
        V a=p+u*.97+d*.93,b=a+d*1.71-u*1.18+Z(.37*cos(t*1.97));
        Sweep(body,{{a,.53,.109},{FMath::Lerp(a,b,.3)-u*.19,.53,.103},
                    {FMath::Lerp(a,b,.63)-u*.2,.34,.071},{b-u*.19,.151,.038},{b,.008,.008}},
                    u,ink(0x52769d),ink(0x92ccce),10);
        glow.tube(a,b,.026,.005,ink(0x62cddb),6);
        V base=p-u*3.55+v*curve(10),tip=base+d*1.87-u*.627+Z(.48+.31*sin(t*2.13));
        Sweep(body,{{base,.47,.096},{base+d*.59-u*.12+Z(.1),.55,.081},
                    {base+d*1.16-u*.29+Z(.26+.16*sin(t*2.13)),.41,.057},
                    {tip-u*.03,.043,.024},{tip,.003,.006}},u,ink(0x4576a4),ink(0x8cc9d2),10);
        glow.tube(tip,base-u*.47,.018,.031,ink(0x77deec),6);
        for(int j=0;j<14;j++){
            double a0=j*.21;
            V q=p+u*(2.52-a0)+d*(.921+.27*sin(a0*1.33))+v*curve(4)+Z(.37+.154*sin(j*1.43));
            glow.ball(q,V(.029+.021*sq(sin(j*11.2))),ink(0xcaf2ff),6);
        }
    }
    auto bellyPoint=[&](double x,double fraction){
        const V* rings=sections.begin();
        for(int index=0;index<int(sections.size())-1;index++){
            if(x>rings[index].X||x<rings[index+1].X)continue;
            const double amount=(rings[index].X-x)/(rings[index].X-rings[index+1].X);
            const V ring=FMath::Lerp(rings[index],rings[index+1],amount);
            const double bend=FMath::Lerp(curve(index),curve(index+1),amount);
            return p+u*x+v*(bend+ring.Y*fraction)-Z(ring.Z*sqrt(1.-fraction*fraction)+.009);
        }
        return p;
    };
    for(int j=-3;j<=3;j++){
        V previous=bellyPoint(2.48,j*.16*.65);
        for(int segment=1;segment<6;segment++){
            const double x=2.48-segment*.49;
            V next=bellyPoint(x,j*.16*(.65+.07*segment));
            UncappedTube(body,previous,next,.013,.011,ink(0x639aaf),5);previous=next;
        }
    }
    body.face(p+Z(.94),p+Z(1.56)-u*.66,p+Z(1.18)-u*.73,p+Z(.82)-u*1.38,ink(0x35496d));
    for(int j=0;j<72;j++){
        double f=fmod(.271*j+.44*t,1.);
        V q=p+u*1.22+R(j*2.4,f*.63)+Z(1.02+f*5.51-f*f*5.6);
        glow.ball(q,V(.011+.021*sin(PI*f)),ink(0x87c0e7),5);
    }
}
void FMotion::Cat(V p,double angle){
    V fwd=R(angle),side=R(angle+PI/2);
    C fur=ink(0xede6cf),ice=ink(0x9bcadd),inked=ink(0x223947);
    auto at=[&](double x,double y,double z){return p+fwd*x+side*y+Z(z);};
    const double breath=.011*sin(t*1.9);
    Sweep(body,{{at(-.443,0,.459),.035,.052},{at(-.327,0,.483),.235,.288},
                {at(-.115,0,.487),.302,.364+breath},{at(.112,0,.512),.278,.342+breath},
                {at(.29,0,.573),.181,.256},{at(.365,0,.671),.047,.068}},side,fur,ink(0xc8d5d2),16);
    V head=at(.29,0,.871+.019*sin(t*1.9));
    Sweep(body,{{head-fwd*.294,.027,.043},{head-fwd*.2,.279,.251},
                {head-fwd*.048,.359,.316},{head+fwd*.136,.307,.277},
                {head+fwd*.257-Z(.039),.194,.167},{head+fwd*.312-Z(.065),.042,.06}},
                side,fur,ink(0xe3e5d5),16);
    for(int k:{-1,1})body.ball(head+fwd*.261+side*(k*.077)-Z(.082),V(.101,.11,.078),fur,10,0,angle);
    body.ball(head+fwd*.335-Z(.047),V(.037,.061,.031),inked,9,0,angle);
    body.tube(head+fwd*.336-Z(.067),head+fwd*.334-Z(.104),.005,.004,inked,5);
    for(int k:{-1,1}){
        V d=side*k;
        V a=head+d*.24+Z(.154),b=head+d*.39+Z(.51);
        body.face(a-fwd*.133,b,a+fwd*.133,a-d*.061,fur);
        body.face(a+fwd*.117,b+fwd*.019-Z(.048),a-fwd*.071+Z(.034),a+fwd*.051+Z(.095),ink(0xc4cadd));
        for(int j=0;j<3;j++){
            V tuft=b+Z(.029*j)+fwd*(.025*sin(t*1.3+j));
            body.tube(b-d*(.018*j),tuft+Z(.07),.014,.003,ice,5);
        }
        V eye=head+d*.163+fwd*.275+Z(.02);
        const double open=1.-pow(sat((cos(t*.67+.4)-.984)/.016),2.);
        Eye(body,eye,fwd,.056,open,ink(0x5c99ad),fur,ink(0xeaffff));
        body.ball(eye+fwd*.036,V(.01,.013,.048*FMath::Max(.035,open)),inked,8,0,angle);
        glow.ball(eye+fwd*.045+Z(.019*open),V(.009),ink(0x99e2ed),6);
        for(int j=0;j<3;j++){
            V root=head+d*(.265+.024*j)+Z(-.034+.048*j);
            body.face(root-fwd*.04,root+d*.17-fwd*(.033*j)-Z(.03),root+fwd*.12+Z(.028),root+Z(.043),j%2?fur:ice);
            V whisker=head+d*.127+fwd*.291-Z(.075+.025*j);
            body.tube(whisker,whisker+d*(.23+.024*j)+fwd*.026+Z(.047-.026*j),.004,.0015,fur,4);
        }
        for(int j:{-1,1}){
            V root=at(.23*j,.177*k,.413),paw=at(.27*j,.183*k,.104);
            Joint(body,root,FMath::Lerp(root,paw,.56)-fwd*(.048*j),paw,.109,.061,fur,9);
            body.ball(paw+fwd*.04,V(.135,.11,.078),fur,10,0,angle);
            for(int toe:{-1,1})body.tube(paw+fwd*.143+side*(toe*.025),paw+fwd*.151+side*(toe*.025)-Z(.025),.004,.003,ice,4);
        }
    }
    auto tail=[&](double u){return at(-.29-u*1.04,.17*sin(t*1.34+u*2.3),.387+.57*sq(u));};
    Sweep(body,{{tail(0),.158,.167},{tail(.17),.19,.197},{tail(.34),.208,.213},
                {tail(.51),.209,.219},{tail(.68),.188,.204},{tail(.84),.145,.163},
                {tail(.96),.079,.097},{tail(1.04),.008,.016}},side,fur,ice,12);
    for(int i=1;i<5;i++){
        double u=i*.17;
        V center=tail(u);
        body.tube(center+side*.18-Z(.045),center+side*.095+Z(.18),.024,.011,ice,6);
        body.tube(center-side*.18-Z(.045),center-side*.095+Z(.18),.024,.011,ice,6);
    }
}
void FMotion::Turtle(V p,double angle){
    V f=R(angle),side=R(angle+1.571);
    C shell=ink(0x255952),gold=ink(0xd9ae51),ocean=ink(0x639e84);
    body.ball(p,V(1.32,.94,.557),shell,22,.006,angle);
    body.ball(p-Z(.13),V(1.38,.974,.259),gold,18,0,angle);
    V head=p+f*1.41+Z(.129);
    Sweep(body,{{p+f*.88,.221,.172},{p+f*1.16+Z(.08),.248,.196},
                {head,.317,.263},{head+f*.257-Z(.013),.258,.216},
                {head+f*.419-Z(.052),.095,.109}},side,ocean,ink(0x9bbd8a),14);
    Sweep(body,{{p-f*1.17-Z(.07),.096,.093},{p-f*1.47-Z(.09),.068,.061},
                {p-f*1.73+side*(.04*sin(t*1.4))-Z(.042),.006,.008}},side,ocean,gold,8);
    for(int k:{-1,1}){
        V d=side*k;
        V eye=head+d*.286+f*.137+Z(.061);
        Eye(body,eye,d,.058,1.-pow(sat((cos(t*.48)-.99)/.01),2.),ink(0x24353c),ocean,ink(0xf6f4ca));
        body.ball(head+f*.397+d*.07+Z(.067),V(.025,.018,.016),shell,7,0,angle);
        body.tube(head+f*.412+d*.055-Z(.054),head+f*.297+d*.201-Z(.087),.009,.006,shell,6);
        for(int j:{-1,1}){
            V fin=p+f*(j*.73)+d*.62;
            const double stroke=sin(t*1.72+(j>0?0.:.74)),reach=j>0?1.11:.76;
            V elbow=fin+d*.43-f*.17+Z(.091*stroke);
            V q=fin+d*reach-f*(.39+.13*cos(t*1.72))+Z(.235*stroke);
            Sweep(body,{{fin,.278,.076},{elbow,.307,.063},
                        {FMath::Lerp(elbow,q,.53)-f*.056,.231,.046},{q-f*.078,.099,.022},
                        {q,.007,.007}},f,ocean,gold,9);
            for(int ridge=0;ridge<3;ridge++){
                V offset=f*(.12-ridge*.11);
                body.tube(fin+offset+Z(.076),elbow+offset*.72+Z(.065),.008,.005,shell,5);
            }
            glow.tube(fin+f*.21,elbow+f*.24,.012,.005,ink(0x87dbce),4);
        }
    }
    auto shellPoint=[&](double x,double y,double raise){
        return p+f*(x*1.32)+side*(y*.94)+Z(.557*sqrt(sat(1.-x*x-y*y))+raise);
    };
    for(int i=0;i<7;i++){
        V site=i?R((i-1)*PI/3.,.423):V::ZeroVector;
        for(int j=0;j<6;j++){
            V a=site+R(j*PI/3.,.233),b=site+R((j+1)*PI/3.,.233);
            V c=shellPoint(site.X,site.Y,.008);
            Triangle(body,c,shellPoint(a.X,a.Y,.008),shellPoint(b.X,b.Y,.008),ink(i%2?0x316c60:0x32645a));
            UncappedTube(glow,shellPoint(a.X,a.Y,.017),shellPoint(b.X,b.Y,.017),.012,.011,gold,5);
        }
    }
    Loop(body,p+Z(.557*sqrt(1.-sq(.963))-.008),f,side,1.32*.963,.94*.963,.021,gold,24,5);
    for(int i=0;i<12;i++){
        const double a=i*PI/6.;
        V edge=shellPoint(.963*cos(a),.963*sin(a),-.008);
        body.tube(edge,shellPoint(.831*cos(a),.831*sin(a),.012),.009,.007,shell,5);
    }
}

void FMotion::Events(){
    Instruments();
    const auto& e=world.Event;
    if(!e.visible)return;
    V p=e.location;
    double look=atan2(player.Y-p.Y,player.X-p.X);
    switch(r){
    case ERegion::Bamboo:{
        double a=e.motion<2.?1.45:e.motion<4.?PI:2.23;
        double move=gap(p,player)<7.81&&e.motion<5.&&e.time>1.52?1.:0.;
        Deer(p,move?a:look,1.16,move,true,.047+.047*sin(1.74*t));
        break;
    }
    case ERegion::Flowers:
        for(int i=0;i<7;i++){
            double a=t*.81+i*2.399;
            Butterfly(p+R(a,i?.93+.22*i:.52)+Z(1.57+.42*sin(a*2.4)),a+1.57,i?.48:1.67,i%3);
        }break;
    case ERegion::Stars:
        Whale(world.Subject(),.23+.22*cos(t*.37));break;
    case ERegion::Frost:Cat(p+V(.54,.44,0),look);break;
    case ERegion::Temple:
        Fly(body,world.Subject(),e.time*.56+PI*.5,t,.86,1.87,.17);
        for(int j=0;j<92;j++){
            double a=e.time*.56-j*.024;
            V trail=p+V(3.61*cos(a),-5.34+2.37*sin(a),5.54+.35*sin(2*a)-j*.024);
            glow.ball(trail+R(j*2.4,.27*sin(j*.31+t)),V(.019+.03*sq(cos(t*3+j))),ink(j%3?0xffbb45:0xfff1c4),5);
        }break;
    case ERegion::Sea:
        Turtle(world.Subject(),.74*sin(e.time*.63)-.61);break;
    default:break;
    }
}
}
