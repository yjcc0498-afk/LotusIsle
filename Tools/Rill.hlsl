// Data = transverse coordinate, ballistic time of flight, ribbon id.
// The water accelerates along the same parabolic sections as the mesh.
float u=Data.r,t=Data.g,id=Data.b;
float age=t-sec*(.75+id*.29);
float2 q=float2(u*4.7+id*213.,age*3.8);
float drag=w.n(q*float2(1.17,.77))-.5;
float2 strand=float2(Pos.y*.064+id*156.+drag*.56,age*4.7);
float broad=w.n(strand*.61);
float narrow=w.n(strand*float2(3.37,1.14)+broad*.8);
float fine=w.n(strand*float2(10.4,3.74)+narrow*.83);
float energy=lerp(.17,.44,t*t)+.54*broad+.36*narrow+.225*fine;
float veil=smoothstep(.47,1.28,energy);
float glint=smoothstep(.67,.9,narrow*.54+fine*.46);
float edge=min(u,1-u);
float fringe=smoothstep(.01,.19,edge+.095*(fine-.47)+.07*drag);
float breakup=smoothstep(.18,.49,narrow*.52+broad*.28+fine*.2-.10*(t*t));
float sheen=pow(saturate(.5+.5*sin(strand.x*5.+4.2*drag+.7*narrow)),13.);
float head=smoothstep(.0,.14,t);
float3 base=lerp(float3(.023,.117,.142),float3(.19,.48,.55),broad);
float3 radiance=tint*lerp(base,float3(.91,1.12,1.21),veil*.83+glint*.15);
radiance+=tint*(sheen*.105+glint*.26+smoothstep(.82,1.,t)*.26);
float crash=.32+.68*smoothstep(.015,.155,1.-t+.097*(fine-.45));
float opacity=fringe*breakup*head*crash*(.35+veil*.45+glint*.12)*(id>.65?.71:1.);
