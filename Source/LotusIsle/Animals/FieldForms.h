#pragma once
#include "Animals/AnimalForms.h"

namespace AnimalArt {

inline void SmallBird(Form& mesh,V p,double angle,double time,bool flying,int variant){
    V front=R(angle),side=R(angle+PI*.5);
    C coat=ink(variant?0x79634d:0x686f65),wing=ink(0x514a40),cream=ink(0xd9cfb0);
    Sweep(mesh,{{p-front*.177,.013,.022},{p-front*.111,.066,.081},
                {p-front*.017,.086,.113},{p+front*.079+Z(.014),.072,.103},
                {p+front*.131+Z(.033),.026,.049}},side,coat,cream,10);
    V head=p+front*.117+Z(.085+.017*sin(time*6.));
    mesh.ball(head,V(.081,.073,.079),coat,10,0,angle);
    Sweep(mesh,{{head+front*.057-Z(.013),.033,.023},
                {head+front*.113-Z(.024),.024,.015},
                {head+front*.16-Z(.033),.002,.003}},side,ink(0xe1b45a),ink(0xc58b3e),5);
    for(int sign:{-1,1}){
        V lateral=side*sign;
        V eye=head+front*.035+lateral*.067+Z(.018);
        mesh.ball(eye,V(.014),ink(0x252924),6);
        mesh.ball(eye+lateral*.009+front*.004+Z(.005),V(.0045),cream,5);
        V root=p+lateral*.064+front*.022+Z(.036);
        const double beat=flying?sin(time*19.+variant):0.;
        V tip=p-front*(flying?.075:.161)+lateral*(flying?.252:.079)+Z(flying?.15*beat:.005);
        Sweep(mesh,{{root,.064,.021},{FMath::Lerp(root,tip,.44),.077,.017},
                    {FMath::Lerp(root,tip,.79),.044,.01},{tip,.004,.004}},front,wing,coat,7);
        for(int feather=0;feather<3;feather++){
            V offset=front*(.02-feather*.025);
            mesh.tube(FMath::Lerp(root,tip,.35)+offset+Z(.018),
                      FMath::Lerp(root,tip,.88)+offset*.45+Z(.009),.004,.002,cream,4);
        }
        V ankle=p+lateral*.038-front*.006-Z(.084);
        V foot=ankle+front*.015-Z(flying?.016:.043);
        mesh.tube(ankle,foot,.008,.006,ink(0x93663c),5);
        for(int toe:{-1,1})mesh.tube(foot,foot+front*.052+side*(toe*.015),.006,.002,ink(0x93663c),4);
    }
    Sweep(mesh,{{p-front*.105-Z(.002),.054,.025},
                {p-front*.222+Z(.028),.057,.017},
                {p-front*.302+Z(.046),.023,.004}},side,wing,coat,7);
    for(int feather:{-1,1})mesh.tube(p-front*.177+side*(feather*.025)+Z(.048),
                                   p-front*.286+side*(feather*.018)+Z(.05),.003,.002,cream,4);
}

inline void RainFrog(Form& mesh,V p,double time,double leap){
    C green=ink(0x82ac42),shade=ink(0x4d7539),belly=ink(0xd0d29a);
    Sweep(mesh,{{p+V(-.211,0,-.007),.023,.025},{p+V(-.126,0,.004),.133,.088},
                {p+V(-.017,0,.008),.166,.111+.002*sin(time*2.1)},{p+V(.111,0,.015),.145,.091},
                {p+V(.19,0,-.003),.087,.041},{p+V(.207,0,-.008),.012,.012}},
                V(0,1,0),green,belly,10);
    for(int sign:{-1,1}){
        V hip=p+V(-.114,sign*.116,-.026),knee=p+V(-.192-.076*leap,sign*.195,-.028-.034*leap);
        V heel=p+V(-.027-.2*leap,sign*.172,-.094-.034*leap);
        mesh.ball(hip,V(.102,.074,.068),shade,8);
        Joint(mesh,hip,knee,heel,.043,.017,green,6);
        for(int toe=0;toe<3;toe++)UncappedTube(mesh,heel,heel+V(.071+.009*toe,(toe-1)*.026,-.009),.008,.003,belly,4);
        V shoulder=p+V(.094,sign*.097,-.027),elbow=p+V(.133,sign*.146,-.072);
        V hand=p+V(.168+.041*leap,sign*.132,-.113+.057*leap);
        Joint(mesh,shoulder,elbow,hand,.024,.011,shade,5);
        for(int toe:{-1,1})UncappedTube(mesh,hand,hand+V(.036,sign*.009+toe*.015,-.005),.006,.002,belly,4);
        V socket=p+V(.115,sign*.098,.083);
        mesh.ball(socket,V(.053,.046,.054),green,8);
        V eye=socket+V(.027,sign*.019,.014);
        mesh.ball(eye,V(.027,.023,.03),ink(0xd2aa53),7);
        mesh.ball(eye+V(.014,sign*.011,.004),V(.014,.011,.021),ink(0x253222),6);
        mesh.ball(eye+V(.021,sign*.012,.014),V(.006),ink(0xf7f2cf),5);
        mesh.tube(p+V(.185,sign*.037,.005),p+V(.165,sign*.112,-.019),.005,.003,shade,4);
        V stripeA=p+V(-.127,sign*.052,.084),stripeB=p+V(-.019,sign*.057,.108);
        UncappedTube(mesh,stripeA,stripeB,.005,.004,shade,4);
        UncappedTube(mesh,stripeB,p+V(.075,sign*.054,.098),.004,.002,shade,4);
    }
}

inline void RainSnail(Form& mesh,V p,double time){
    C skin=ink(0xb88f58),edge=ink(0xe0b875),shell=ink(0xae653c),ridge=ink(0xe6ad69);
    Sweep(mesh,{{p+V(-.234,0,-.024),.006,.01},{p+V(-.148,0,-.005),.048,.04},
                {p+V(.007,0,0),.059,.048},{p+V(.166,0,.01),.053,.054},
                {p+V(.222,0,.023),.037,.039},{p+V(.249,0,.025),.006,.012}},
                V(0,1,0),skin,edge,8);
    V center=p+V(-.021,0,.109);
    mesh.ball(center,V(.135,.102,.136),shell,12);
    // A continuous spiral on each exposed side follows the shell's rounded surface.
    for(int sign:{-1,1}){
        V previous=V::ZeroVector;
        for(int step=0;step<=23;step++){
            const double a=.49*step,radius=.122*exp(-.077*step);
            const double y=.102*sqrt(sat(1.-sq(radius/.137)))+.002;
            V next=center+V(cos(a)*radius,sign*y,sin(a)*radius);
            if(step)UncappedTube(mesh,previous,next,.0055,.005,step%6?ridge:ink(0xc8894e),4);
            previous=next;
        }
        V root=p+V(.201,sign*.023,.045);
        V eye=root+V(.056,sign*.025,.079+.008*sin(time*1.1+sign));
        mesh.tube(root,eye,.008,.0045,skin,5);
        mesh.ball(eye,V(.009),ink(0x4c4832),5);
        mesh.tube(root-Z(.022),root+V(.045,sign*.024,-.005),.005,.002,edge,4);
    }
    mesh.tube(p+V(-.201,0,-.026),p+V(.21,0,-.026),.008,.006,edge,4);
}

inline void TideCrab(Form& mesh,V p,double time,int index){
    C shell=ink(0xd9723c),rim=ink(0xf0a15b),leg=ink(0xc95c35),dark=ink(0x4e392f);
    mesh.ball(p,V(.174,.129,.077),shell,10);
    mesh.ball(p-Z(.034),V(.163,.12,.035),rim,8);
    for(int sign:{-1,1}){
        V side(sign,0,0);
        for(int limb=0;limb<4;limb++){
            const double back=.082-limb*.055;
            const double phase=time*8.4+limb*PI*.5+(sign>0?PI:0.)+index*.4;
            const double lift=.026*sat(sin(phase));
            V root=p+V(sign*.132,back,-.015);
            V knee=p+V(sign*(.208+.012*cos(phase)),back-.025,-.007+lift);
            V foot=p+V(sign*(.283+.021*cos(phase)),back-.065,-.071+lift);
            UncappedTube(mesh,root,knee,.014,.01,leg,5);
            UncappedTube(mesh,knee,foot,.01,.0035,rim,5);
        }
        V shoulder=p+V(sign*.099,.096,.009),elbow=p+V(sign*.169,.158,.015);
        V claw=p+V(sign*.188,.211,.062+.019*sin(time*1.3+index));
        Joint(mesh,shoulder,elbow,claw,.023,.018,leg,6);
        mesh.ball(claw,V(.048,.057,.034),shell,7);
        const double pinch=.01+.012*(.5+.5*sin(time*1.6+index));
        Sweep(mesh,{{claw+V(sign*.018,.025,0),.018,.023},
                    {claw+V(sign*(.031+pinch),.075,.005),.016,.014},
                    {claw+V(sign*.009,.105,.006),.003,.004}},V(1,0,0),rim,shell,5);
        Sweep(mesh,{{claw+V(-sign*.014,.026,0),.015,.02},
                    {claw+V(-sign*(.025+pinch),.071,.009),.013,.013},
                    {claw+V(-sign*.004,.105,.006),.003,.004}},V(1,0,0),shell,rim,5);
        V eye=p+V(sign*.065,.098,.076);
        mesh.tube(eye-Z(.035),eye,.01,.006,rim,5);
        mesh.ball(eye,V(.013,.012,.014),dark,6);
        mesh.ball(eye+V(-.003,.006,.005),V(.004),ink(0xffedce),5);
    }
    for(int fold:{-1,1})mesh.tube(p+V(fold*.008,.124,-.008),p+V(fold*.043,.13,-.019),.006,.003,dark,4);
    for(int ridge=0;ridge<3;ridge++){
        double x=(ridge-1)*.052;
        mesh.tube(p+V(x,-.049,.066),p+V(x*.8,.042,.071),.004,.003,rim,4);
    }
}
}
