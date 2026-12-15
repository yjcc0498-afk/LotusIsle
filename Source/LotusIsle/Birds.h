#pragma once
#include "Garden.h"
namespace Garden {
void BuildCascade(Form& pool,Form& water,Form& leaves,TFunctionRef<void(FString,FString,V,V,double,double)> plant);
void Spray(Form& f,double seconds,double yaw,double tilt);
void Fly(Form& mesh,V location,double heading,double time,double seed,double size,double bankAngle);
V Route(double time,int i);
void Flock(Form& f,double time);
}
