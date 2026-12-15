
// Use one threshold across all surfaces along the ray. Overlapping leaves and
// rafters must not multiply opacity and hide the traveller again.
#if PIXELSHADER
if(PlayerLoc.z>30000.0 || Sight.z<0. || distance(EyeLoc.xyz,Sight.xyz)>max(720.,EyeLoc.z)) return cut;
float3 ray=normalize(EyeLoc.xyz-Pos);
float3 a=Pos-PlayerLoc.xyz, b=Pos-CatLoc.xyz;
float u=dot(ray,a), v=dot(ray,b);
float3 axis=float3(0,0,1)-ray*ray.z;
float3 da=a-ray*u, db=b-ray*v;
da-=axis*clamp(dot(da,axis)/max(.01,dot(axis,axis)),-61.,54.);
db-=axis*clamp(dot(db,axis)/max(.01,dot(axis,axis)),-19.,17.);
float traveller=smoothstep(24.,76.,u)*(1.-smoothstep(53.,158.,length(da)));
float pet=smoothstep(15.,54.,v)*(1.-smoothstep(38.,113.,length(db)));
float cover=max(traveller,pet);
float visibility=min(1.-.73*cover,1.-.59*Veil.x);
if(visibility>.999)return cut;
float2 pix=floor(Parameters.SvPosition.xy);
float threshold=frac(52.982*(frac(dot(pix,float2(.06711056,.00583715))))+float(View.StateFrameIndexMod8)*.375);
return cut*step(threshold,visibility);
#else
return cut;
#endif
