// Soft camera-facing spray cards, fading continuously over their lifetime.
float2 c=2.*Data.rg-1.;
float radius=length(c);
float turbulence=w.n(c*2.6+Pos.yz*.019+sec*.58)*.61+w.n(c*6.3+Pos.yz*.018-sec*.43)*.39;
float opacity=Data.b*smoothstep(.0,.83,1.-radius+(turbulence-.5)*.31)*(.53+.6*turbulence);
float3 radiance=tint*lerp(float3(.41,.69,.75),float3(1.25,1.48,1.57),saturate(Data.b*1.7+turbulence*.38));
