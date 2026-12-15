float u=Data.r,t=Data.g,id=Data.b;
float a=t-FlowTime.x*(.75+id*.29);
float run=a*15.+id*193.;
float spread=smoothstep(.085,.99,t);
return float3((sin(run+u*4.)*2.8+cos(run*1.6+id*22.)*1.9)*spread,
    (sin(run*.35+u*1.81)*4.6+sin(run*2.4+u*7.)*.85)*spread,
    .92*sin(run+u*5.2)*sin(t*3.14));
