#pragma once
#include "CoreMinimal.h"

// Three independent, three-position joints. The open notch points downstream
// when a chute is aligned. The wheel only turns with an uninterrupted wet run.
namespace Isles {
inline int Dial(int code,int n){return (code/(n==0?1:n==1?3:9))%3;}
inline void Turn(int& code,int n){
    const int scale=n==0?1:n==1?3:9;
    code+=(Dial(code,n)==2?-2:1)*scale;
}
inline int ChannelTarget(int i){return i==1?2:1;}
inline int NorthTarget(int i){return i==1?1:2;}
inline int Aligned(int code,bool mill){
    int n=0;
    for(int i=0;i<3;i++){
        if(Dial(code,i)==(mill?ChannelTarget(i):NorthTarget(i)))n|=1<<i;
    }
    return n;
}
inline int Flow(int chutes){
    const int open=Aligned(chutes,true);
    return (open&1)==0?0:(open&2)==0?1:(open&4)==0?2:3;
}
// The stone under the gate and the number of painted lotus petals convey
// the same motif as the notes. Players can also solve it with sound muted.
inline int BellOrder(int step){return step==0?2:step==1?0:1;}
inline void Strike(int& count,int bell){
    if(count==3)return;
    if(bell==BellOrder(count))++count;
    else count=bell==BellOrder(0)?1:0;
}
}
