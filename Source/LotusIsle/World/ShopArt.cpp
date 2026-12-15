#include "Riverside.h"

namespace River {
using namespace Garden;

void FStreet::Shop(int side){
    const bool tea=side>0;
    const C teak=ink(0x83492b),pine=ink(0xb4784b),ivory=ink(0xf8f3df),
        jade=ink(0x95cdb6),blue=ink(0x284e77),metal=ink(0x694836),lacquer=ink(0x8d3125);
    auto p=[&](double depth,double along,double up=0.){return Rooms::Point(side,depth,along,up);};
    auto leg=[&](V origin,double h,double radius){
        wood.tube(origin,origin+Z(h),radius,radius*.85,teak,8);
        wood.tube(origin+Z(.03),origin+Z(.12),radius*1.18,radius*1.18,pine,8);
    };
    auto cup=[&](V q,double s){
        walls.tube(q,q+Z(.09*s),.082*s,.12*s,ivory,15);
        walls.tube(q+Z(.091*s),q+Z(.095*s),.104*s,.104*s,ink(0x905629),15);
        walls.tube(q+Z(.071*s),q+Z(.085*s),.118*s,.122*s,blue,15);
    };
    auto pot=[&](V q,double s,C color){
        walls.tube(q,q+Z(.05*s),.147*s,.161*s,color,16);
        walls.ball(q+Z(.153*s),V(.254,.254,.183)*s,color,18);
        walls.tube(q+Z(.302*s),q+Z(.359*s),.169*s,.07*s,metal,14);
        walls.ball(q+Z(.377*s),V(.047*s),color,12);
        walls.tube(q+V(.058,-.14,.114)*s,q+V(.058,-.341,.254)*s,.106*s,.059*s,color,14);
        walls.tube(q+V(.058,-.341,.254)*s,q+V(.058,-.39,.335)*s,.061*s,.051*s,color,14);
        for(int i=0;i<14;i++){
            auto handle=[&](int k){double angle=k*PI/14.;return q+V(.291*cos(angle),0,.19+.47*sin(angle))*s;};
            wood.tube(handle(i),handle(i+1),.018*s,.018*s,teak,6);
        }
    };
    // Slatted timber floor, two broad steps in the open bay, framed windows.
    for(int i=0;i<24;i++){
        wood.box(p(3.12,-3.68+i*.32,-.026),V(3.17,.158,.026),tint(pine,.91+.09*sin(1.43*i)));
        for(int j:{0,1})wood.ball(p(.16+5.95*j,-3.68+i*.32,.003),V(.021,.021,.008),metal,5);
    }
    wood.box(p(-.167,3.,-.035),V(.201,.805,.035),teak);
    stone.box(p(-.906,3.,-.184),V(.56,.85,.079),ink(0xccc2ad));
    for(int i=-2;i<=2;i++)wood.box(p(-.26,3.+.23*i,.002),V(.077,.034,.004),ink(0xe1c98d));
    for(int j:{-1,1}){
        for(int i=0;i<3;i++)wood.box(p(.37+i*2.8,j*3.83,1.49),V(.08,.07,1.5),teak);
        wood.box(p(3.14,j*3.82,.39),V(3.02,.08,.35),teak);
        wood.box(p(3.14,j*3.732,.78),V(3.09,.136,.034),pine);
        for(double x:{1.33,4.87}){
            V win=p(x,j*3.78,1.84);
            lights.box(win,V(.69,.061,.743),tint(ink(0xffbc68),.54));
            for(int k=-3;k<=3;k++)wood.box(win+V(k*.231,-j*.069,0),V(.021,.024,.78),teak);
            for(int k:{-3,-2,2,3})wood.box(win+V(0,-j*.084,k*.241),V(.738,.029,.027),teak);
        }
    }
    // A narrow hanging scroll of wind-blown bamboo in the middle bay.
    walls.box(p(3.13,3.731,1.91),V(.56,.021,1.08),ivory);
    for(int j:{-1,1})wood.tube(p(2.48,3.697,1.91+j*1.08),p(3.78,3.697,1.91+j*1.08),.04,.04,teak);
    for(int k=0;k<3;k++)for(int i=0;i<6;i++){
        V v=p(2.8+.19*k+.047*i,3.693,1.02+.264*i);
        leaves.tube(v,v+V(side*.044,0,.246),.017,.013,blue,5);
        for(int j:{-1,1}){
            V a=v+V(0,-.015,.186),b=a+V(j*.143,-.006,.145+.044*k);
            leaves.face(a,(a+b)*.5+Z(.034),b,(a+b)*.5-Z(.025),blue);
        }
    }
    V desk=p(2.58,-.86);
    for(int a:{-1,1})for(int b:{-1,1})leg(desk+V(.552*a,.814*b,0),.701,.068);
    wood.box(desk+Z(.737),V(.715,1.02,.052),teak);
    wood.box(desk+Z(.802),V(.354,1.05,.013),tea?jade:blue);
    for(int i:{-1,1}){
        V seat=desk+V(0,i*1.34,0);
        leg(seat,.374,.114);
        wood.tube(seat+Z(.366),seat+Z(.432),.274,.274,teak,14);
        walls.tube(seat+Z(.435),seat+Z(.487),.262,.253,tea?jade:blue,18);
    }
    V fire=Rooms::Work(side);
    if(tea){
        for(int j=0;j<4;j++)cup(desk+R(1.57+j*1.57,.409)+Z(.82),1.1);
        pot(desk+Z(.82),.93,jade);
        stone.tube(fire,fire+Z(.653),.52,.414,ink(0x48413f),20);
        for(int k=0;k<3;k++)stone.tube(fire+Z(.051+k*.246),fire+Z(.089+k*.246),.531-.039*k,.51-.04*k,metal,20);
        lights.tube(fire+Z(.65),fire+Z(.689),.376,.35,ink(0xea641a),20);
        pot(fire+Z(.69),1.41,ink(0x713826));
        for(int k=0;k<4;k++){
            V q=p(5.,-2.57+k*.39,.01);
            wood.tube(q,q+Z(.65-.085*k),.186,.188,teak,12);
            wood.tube(q+Z(.65-.085*k),q+Z(.697-.085*k),.195,.195,pine,12);
            walls.box(q+V(-.179,0,.353-.044*k),V(.014,.074,.086),ivory);
        }
        leg(p(.83,-3.14),.59,.14);
        walls.tube(p(.83,-3.14,.51),p(.83,-3.14,.99),.211,.237,jade,12);
        for(int k=0;k<7;k++)Flower(leaves,p(.83,-3.14,.93)+R(k*2.4,.117),.63+.16*sin(k),k%2?ivory:ink(0xffaf87));
    }else{
        for(double y:{-2.1,1.43}){
            V q=p(4.98,y);
            wood.tube(q,q+Z(.773),.491,.679,teak,22);
            for(int k=0;k<3;k++)wood.tube(q+Z(.11+.308*k),q+Z(.172+.308*k),.541+.073*k,.548+.073*k,metal,22);
            walls.tube(q+Z(.786),q+Z(.796),.622,.622,y<0?lacquer:blue,26);
            wood.tube(q+V(0,0,.78),q+V(.414,.429,1.47),.034,.036,pine,7);
        }
        for(int k=0;k<9;k++){
            V q=desk+Z(.829+.084*k);
            walls.box(q,V(.53,.32,.042),k%3==1?ivory:k%3?jade:blue,.026*k);
            walls.box(q+V(.12,-.187,.042),V(.24,.068,.004),ivory);
        }
        for(int j=0;j<4;j++){
            V q=p(1.73,3.5-j*.193);
            wood.tube(q,q+Z(1.45),.076,.076,teak,10);
            walls.tube(q+Z(.12),q+Z(1.17+.064*j),.118,.118,j%2?blue:jade,14);
        }
    }
}
}
