#include "NPC/Households.h"
#include "Save/TrailAlbum.h"
#include "World/Routes.h"

namespace Neighbours {
bool Valid(const UTrailAlbum& b){
    const int m=b.Rumors;
    if((m&~Known)||b.TonicDay<0||b.TonicDay>999999)return false;
    if((m&(News|Parcel|Delivered|Recovered|Thanked|Soup))&&!b.TonicDay)return false;
    if((m&Parcel)&&(!(m&News)||(m&(Delivered|Recovered))))return false;
    if((m&Delivered)&&!(m&News))return false;
    if((m&Thanked)&&!(m&Recovered))return false;
    if((m&RumourPassed)&&!(m&DeerLeaf))return false;
    return !(m&DeerLeaf)||(b.Keepsakes&Isles::Bit(Isles::ERegion::Bamboo));
}

bool Resting(const UTrailAlbum& b){
    return b.TonicDay>0&&!(b.Rumors&Recovered);
}
bool Visiting(const UTrailAlbum& b,const River::FRiverMemory& day){
    return Resting(b)&&(day.hour==River::EHour::Noon||day.hour==River::EHour::Sunset);
}

bool OnCalendar(UTrailAlbum& b,const River::FRiverMemory& day){
    int old=b.Rumors,start=b.TonicDay;
    if(!b.TonicDay&&day.day>=3&&(b.Visits&Isles::Bit(Isles::ERegion::Town))
        &&day.cloth!=River::ECloth::InRain&&day.cloth!=River::ECloth::Helped){
        b.TonicDay=day.day;
    }
    if(Resting(b)){
        // The old town page might have been restored independently of this one.
        if(day.day<b.TonicDay)b.TonicDay=day.day;
        if(Visiting(b,day))b.Rumors|=Soup;
        if(day.day-b.TonicDay>=((b.Rumors&Delivered)?1:2)||day.day==999999){
            b.Rumors=(b.Rumors&~Parcel)|Recovered;
        }
    }
    if((b.Rumors&DeerLeaf)&&day.hour==River::EHour::Night)b.Rumors|=RumourPassed;
    return b.TonicDay!=start||b.Rumors!=old;
}

FVector Destination(const UTrailAlbum& b,const River::FRiverMemory& day,int person,FVector normal){
    if(person==1&&Resting(b))return River::At(-11.33,-6.32);
    if(person==0&&Visiting(b,day))return River::At(-9.22,-5.58);
    return normal;
}

FString Herbalist(UTrailAlbum& b){
    if(Resting(b)&&(b.Rumors&News)){
        if(b.Rumors&Delivered)return TEXT("阿夏又托人捎话来了。阿砚能吃下半碗粥，倒还惦记着给你染布。");
        if(b.Rumors&Parcel)return TEXT("竹叶包的那一小束已经在你篓子里了。西岸人家，门前有只蓝缸的便是。");
        b.Rumors|=Parcel;
        return TEXT("阿砚又在井边吹了夜风？这包山草捎给他吧。我在外头采茶时，也常得他照应。");
    }
    if(b.Rumors&Delivered)return TEXT("阿砚捎来两尺新染的蓝布。我裁开一瞧，里头还夹着你送去时的那片竹叶。");
    if(b.Keepsakes&Isles::Bit(Isles::ERegion::Flowers))
        return TEXT("你衣角上沾的是谷里的花粉。明年春天，怕是有蝴蝶要跟着你飞到岛上了。");
    return {};
}

FString Speak(UTrailAlbum& b,const River::FRiverMemory& day,int person){
    int& m=b.Rumors;
    if(Resting(b)){
        if(person==0&&Visiting(b,day)){
            m|=News;
            return (m&Delivered)?TEXT("你带的山草我替他收了。灶上那锅小米粥还要煨一会儿。"):
                TEXT("阿砚今天不开张。我来给他送碗粥，天黑再回茶铺。听荷屿的紫苏和他是老相识。");
        }
        if(person==1){
            m|=News;
            if(m&Parcel){
                m=(m&~Parcel)|Delivered;
                return TEXT("这竹叶折角的样子，一看就是紫苏包的。劳你来回跑。明儿开门，给你看块新花样。");
            }
            return (m&Delivered)?TEXT("包裹收好了。听一会儿桥上的脚步声，我就回屋睡去。"):
                TEXT("今天身上发冷，歇一两日。阿夏说要送粥来，倒叫我想起听荷屿的紫苏了。");
        }
        if(person==2&&day.umbrella==2){
            m|=News;
            return TEXT("今儿西边没响起捶布声，阿砚病了。我托阿夏给他捎了把伞。");
        }
    }
    if(day.cloth==River::ECloth::InRain||day.cloth==River::ECloth::GiftReady)return {};
    if(person==1&&(m&Recovered)&&!(m&Thanked)){
        m|=Thanked;
        return (m&Delivered)?TEXT("你捎的山草，我把外面那片竹叶留作了底样。去里头的蓝缸旁，试试拓一回叶脉吧。"):
            (m&Soup)?TEXT("托阿夏那两碗粥的福，今儿又能下缸了。你听，河上的捶布声回来了。"):
                     TEXT("好好歇了两天，身上轻快多了。门头的蓝幌子，也该挂出来了。");
    }
    if(person==1&&(b.Keepsakes&Isles::Bit(Isles::ERegion::Bamboo))&&!(m&DeerLeaf)){
        m|=DeerLeaf;
        return TEXT("你带的青玉叶，和我祖母压在染谱里的鹿蹄纹一模一样。入夜送布时，我要讲给陆伯听。");
    }
    if(person==2&&day.umbrella==2&&(m&RumourPassed))
        return TEXT("阿砚说你见过青竹鹿。我年轻时也见过，它过桥前，总要回头数一数跟来的人。");
    return {};
}

const TCHAR* Record(const UTrailAlbum& b){
    int m=b.Rumors;
    if(Resting(b)){
        if(m&Delivered)return TEXT("山草已捎到。阿夏守着灶火，明日再来看看。");
        if(m&Parcel)return TEXT("紫苏托我捎了一包山草。阿砚住在西岸染坊。");
        if(m&News)return TEXT("阿砚告病，阿夏送粥。听荷屿的紫苏是他的旧友。");
        return TEXT("染坊挂起歇业牌。午后，阿夏提着食盒过了桥。");
    }
    if(m&RumourPassed)return TEXT("阿砚把青玉叶的故事讲给了陆伯。");
    if(m&DeerLeaf)return TEXT("阿砚认出了叶脉间的鹿蹄纹。");
    if(m&Recovered)return (m&Delivered)?TEXT("染坊重新开门了。阿砚记得你捎来的山草。"):TEXT("染坊又传出捶布声，阿砚已好。");
    if(m&Dyed)return TEXT("走进西岸染坊，亲手印过一块蓝布。");
    if(m&Brewed)return TEXT("阿夏把第一壶新茶的火候教给了我。");
    return TEXT("茶铺和染坊，沿柜台北端的木阶可以进屋。");
}
}
