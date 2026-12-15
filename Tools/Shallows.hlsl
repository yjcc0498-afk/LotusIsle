float cosV=max(.07,normalize(EyeLoc-Pos).z);
float depth=max(0.,(BedZ-SurfaceZ)*.01*cosV);
float film=1.-exp(-depth*.76);
float shore=smoothstep(.014,.18,depth);
float fresnel=pow(1.-cosV,4.);
float spring=step(200.,Pos.z);
float2 local=p-Watershed.xy;
if(spring>.5 || (Watershed.z>.5 && Watershed.z<2.5 && dot(local,local)<324.)){
    // Nearest opaque surface may be a fin just below the surface. Retain
    // its local colour, but let the distant bed sink into the water tone.
    float body=1.-exp(-depth*(1.12+2.1*spring));
    float opacity=.146+.106*spring+(.71-.048*spring)*body+.19*fresnel+.043*Season.y;
    return saturate(opacity*lerp(.42+.18*spring,1.,shore));
}
return saturate((.19+.66*film+.13*fresnel+.039*Season.y+.014*w.n(p*.52))*lerp(.63,1.,shore));
