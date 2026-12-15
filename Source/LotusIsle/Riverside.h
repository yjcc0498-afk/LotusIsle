#pragma once
#include "Garden.h"
namespace River {
using Garden::Form;
using Garden::C;
using Plant=TFunctionRef<void(FString,FString,V,V,double,double)>;
struct FStreet {
    Form walls,stone,wood,tiles,leaves,lights,cloth,sign,reed,mat;
    Form ridges[2],eaves[2],vines[2];
    void Build(Plant plant);
    void Shop(int side);
    void House(V root,int side,double width,double depth,int style);
    void Willow(V p,double size,int seed);
    void Bridge(bool arch);
};
void Umbrella(Form& paper,Form& poles,V base,double radius,double tilt,C color);
void LanternFish(Form& body,Form& light,double time);
}
