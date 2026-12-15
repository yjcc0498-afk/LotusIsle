// The CPU advances Clock.x with the same dt as the boat, koi and fishing float.
// All contact effects live in lake metres: moving the camera doesn't move them.
float t=Clock.x;
float rain=saturate(Season.y),snow=saturate(Season.x),golden=saturate(Season.z),night=saturate(Clock.y);
float3 eye=normalize(EyeLoc-Pos);
float viewCos=max(.07,eye.z);
float waterDepth=max(.0,(BedZ-SurfaceZ)*.01*viewCos);
float reach=smoothstep(.12,2.7,waterDepth);
// Watershed.xy anchors the current pool in lake metres. Only the
// elevated pool uses the high mirror plane, leaving the open sea alone.
float2 local=p-Watershed.xy;
float spring=step(200.,Pos.z);
float hot=spring*step(3.5,Watershed.z);
float temple=spring-hot;
float nearWater=1.-step(324.,dot(local,local));
float pond=nearWater*(1.-step(.5,abs(Watershed.z-1.)));
float stars=nearWater*(1.-step(.5,abs(Watershed.z-2.)));
float enclosed=saturate(pond+stars+spring);
float basinDepth=smoothstep(.04,1.52-.79*spring,waterDepth);
float3 worldView=eye.yxz;
float2 side=float2(worldView.y,-worldView.x);
side/=max(.02,length(side));
float2 front=float2(-side.y,side.x);
float2 q0=float2(.95*p.x-.31*p.y,.31*p.x+.95*p.y);
float2 q1=float2(.72*p.x+.69*p.y,-.69*p.x+.72*p.y);
float broad=w.n(q0*float2(.29,.75)+t*float2(-.072,.21));
float crossing=w.n(q1*float2(.72,1.58)-t*float2(-.15,.45));
float a=w.n(q0*float2(.86,3.55)+t*float2(.11,.74)+crossing*.68);
float b=w.n(q1*float2(2.28,6.41)-t*float2(.22,1.21)+broad*.87);
float fine=w.n(p*float2(4.7,16.6)+t*float2(.55,1.41)+float2(a,b)*1.45);
float micro=w.n(q0*float2(9.4,32.3)-t*float2(.96,2.17)+fine);
float2 slope=float2(.42*(a-.5)+.25*(fine-.5)+.33*(crossing-.5),
             .31*(a-.5)+.39*(b-.5)+.21*(fine-.5)+.09*(micro-.5));
slope+=float2(broad-.5,crossing-.5)*.18;
float bend=(.5*a+.29*b+.21*fine);
float2 offset=p-BoatLoc.xy;
float speed=saturate(BoatLoc.z);
float along=dot(offset,Trail.xy);
float across=dot(offset,float2(Trail.y,-Trail.x));
float jitter=(b-.5)*.063+(fine-.5)*.051;
float hull=length(float2(along*.398,across))-.736+jitter;
float rim=exp(-abs(hull)*14.)*(.35+.65*fine);
float bow=exp(-abs(hull-.13)*6.4)*smoothstep(-.93,1.9,along)*speed;
float disturbed=0.,wake=0.,swirls=0.;
float2 push=float2(0,0);
if(dot(offset,offset)<196.) {
    // The envelope of outgoing waves along the actual track bends through turns.
    float3 path[7]={Wake0,Wake1,Wake2,Wake3,Wake4,Wake5,Wake6};
    float2 last=BoatLoc.xy;
    float prevAge=0.;
    float best=100.,fade=0.;
    for(int i=0;i<7;i++){
        float2 seg=path[i].xy-last;
        float age=t-path[i].z;
        if(age<2.55 && dot(seg,seg)<6.25) {
            float u=saturate(dot(p-last,seg)/max(.0001,dot(seg,seg)));
            float localAge=lerp(prevAge,age,u);
            float2 delta=p-(last+seg*u);
            float d=abs(length(delta)-(.58+localAge*1.44));
            if(d<best){
                best=d;fade=(1.-smoothstep(.23,2.41,localAge))*smoothstep(.15,1.14,localAge);
            }
        }
        last=path[i].xy;prevAge=age;
    }
    float crest=abs(across)-(.67-.325*along)+.19*(a-.5)+.07*(fine-.5);
    float plane=speed*smoothstep(-7.4,-1.12,along)*(1.-smoothstep(-.85,1.41,along));
    float Vwave=plane*exp(-2.16*abs(crest))*pow(.5+.5*cos(crest*16.-t*1.3+1.65*b),3.);
    wake=.49*fade*exp(-4.5*best)+.84*Vwave;
    disturbed=plane*exp(-abs(across)*1.68)*smoothstep(.32,.81,fine*.57+micro*.43);
    float3 strikes[2]={Oar0,Oar1};
    for(int i=0;i<2;i++){
        float life=t-strikes[i].z;
        if(life>=0.&&life<2.47){
            float2 d=p-strikes[i].xy;
            float radius=length(d);
            float x=radius-1.12*life+.11*jitter;
            float oscillation=cos(23.*x+1.21*b);
            float wgt=exp(-3.94*abs(x))*(1.-smoothstep(.1,2.47,life));
            swirls+=wgt*pow(.5+.5*oscillation,2.);
            push+=wgt*oscillation*d/max(radius,.02);
        }
    }
}
float silvers=0.;
for(int i=0;i<5;i++){
    float x=t*(.28+.035*(i%4))+i*2.4;
    float2 fish=float2(i%3==0?23.:0.,i%3==0?-8.29:-11.58)+float2(cos(x)*(i%3==0?4:7),1.21*sin(x*2.+i));
    float2 retreat=fish-School.xy;
    float span=length(retreat);
    fish+=retreat/max(.02,span)*(1.-smoothstep(.38,4.6,span))*School.z*1.3;
    float2 d=p-fish;
    float r=length(d);
    float s=exp(-2.6*r)*smoothstep(.26,.99,.5+.5*cos(t*2.009+i*1.16));
    silvers+=s*pow(.5+.5*cos(r*23.-t*5.+fine),4.);
    push+=s*sin(r*23.-t*5.)*d/max(.04,r);
}
float f=length(p-Bob.xy);
float floatRing=Bob.z*exp(-1.33*f)*pow(.5+.5*cos(f*25.-t*8.5+a),5.);
float drop=0.;
if(rain>.01) {
    for(int i=0;i<3;i++){
        float2 g=(i==1?q0:q1)*(.97+.69*i)+i*6.83;
        float2 tile=floor(g);
        float id=w.hash(tile);
        float2 d=frac(g)-(.276+.448*float2(w.hash(tile+20),w.hash(tile+78)));
        float life=frac(t*(.91+.46*id)+id*16.7);
        float r=length(d),dist=r-(.192+.116*id)*life;
        float weight=(1.-life)*smoothstep(.18,.66,id)*rain;
        float h=(1.-smoothstep(.0,.032,abs(dist)))*weight;
        drop+=h+.27*weight*(1.-smoothstep(.0,.018,abs(dist+.075)));
        push+=d/max(r,.01)*weight*exp(-29.*abs(dist))*sin(99.*dist);
    }
}
float flecks=.22*rim+.45*bow+.37*wake+.31*disturbed+.34*swirls+.3*silvers+.29*floatRing+.21*drop;
float2 normalSlope=slope*(.97+.63*rain)+push*.23+float2(a-.5,b-.5)*flecks*1.6;
// Bamboo spout: soften the concentric crests with a small eddy and fade
// them well before the far bank. The rest of the pool is nearly still.
float spray=0.;
if(hot>.5) {
    float2 impact=local;
    float radius=length(impact);
    float pulse=radius*20.-6.2*t+.78*a+.47*b;
    float ring=exp(-1.27*radius)*smoothstep(.05,.18,radius);
    normalSlope+=ring*sin(pulse)*impact/max(.04,radius)*.41;
    spray=ring*pow(saturate(.5+.5*sin(pulse)),5.)*.42
         +exp(-5.*radius)*(.38+.7*fine);
}
if(temple>.5) {
    // Occasional drops below the maples. A single small ring dissipates
    // before the next drop disturbs the reflection on the opposite bank.
    float clockStep=t*.54;
    float age=frac(clockStep);
    float tick=floor(clockStep);
    float2 dropAt=float2(sin(tick*7.7),cos(tick*2.09))*1.83;
    float2 fromDrop=local-dropAt;
    float radius=length(fromDrop);
    float pulse=radius-age*1.34;
    float crest=exp(-abs(pulse)*11.)*(1.-age)*smoothstep(0.,.055,age);
    normalSlope+=crest*sin(pulse*35.)*fromDrop/max(.02,radius)*.44;
    spray=crest*pow(saturate(.5+.5*cos(pulse*48.+.57*a)),3.)*.34;
}
normalSlope*=1.-.14*spring-.26*pond-.15*stars;
float fresnel=.034+.966*pow(saturate(1.-viewCos+.14*dot(normalSlope,front)),4.4);
float2 ortho=float2(dot(normalSlope,side),dot(normalSlope,front));
float2 warp=ortho*float2(.017,.031)*lerp(.64,1.13,saturate(1.14-viewCos));
float2 uv=float2(Screen.x,1.-Screen.y)+warp;
// Three taps soften the far side of a distorted reflection without smearing the bank.
float blur=.00051+.0009*rain+.00089*reach;
float4 m=Texture2DSampleLevel(Mirror,MirrorSampler,saturate(uv),0)*.58
        +Texture2DSampleLevel(Mirror,MirrorSampler,saturate(uv+float2(blur,-blur)),0)*.21
        +Texture2DSampleLevel(Mirror,MirrorSampler,saturate(uv+float2(-blur,blur)),0)*.21;
float recorded=saturate(1.-m.a);
float clouds=w.n((p+warp*21.)*.068+t*.011)*.71+w.n(p*.167+normalSlope*.19)*.29;
float3 deep=lerp(float3(.016,.077,.108),float3(.038,.145,.198),.46*broad+.54*crossing);
float3 sky=lerp(float3(.044,.12,.225),float3(.228,.405,.648),clouds*clouds+.08*bend);
sky+=float3(.31,.34,.39)*smoothstep(.565,.92,clouds)*.62;
float3 shallow=lerp(float3(.029,.219,.204),float3(.063,.298,.312),broad);
float3 base=lerp(shallow,deep,reach);
float3 lake=lerp(base,sky,saturate(.33+.35*reach+1.36*fresnel));
if(enclosed>.5) {
    float3 rimWater=pond*float3(.077,.221,.163)+stars*float3(.046,.217,.23)
        +hot*float3(.071,.324,.348)+temple*float3(.054,.202,.169);
    float3 stillWater=pond*float3(.017,.091,.084)+stars*float3(.009,.052,.111)
        +hot*float3(.019,.181,.222)+temple*float3(.012,.086,.103);
    float3 reflectedSky=sky*(.72+.22*clouds);
    lake=lerp(lerp(rimWater,stillWater,basinDepth),reflectedSky,
              saturate(.08+.16*basinDepth+1.12*fresnel+.08*spring));
}
lake*=.88+.17*bend+.11*b+.067*fine;
float glimmer=smoothstep(.72,.91,.39*a+.26*fine+.18*b+.17*micro);
float threadLight=pow(saturate(.5+.5*cos(18.6*a+6.21*fine+2.65*b)),19.);
float light=smoothstep(.3,.84,.57*broad+.43*crossing);
float3 flash=float3(.84,.99,1.02)*(glimmer*(.085+.83*light)+threadLight*.017*light);
// Broken, directional sky glints. Avoid contouring the full water surface.
float sparkle=smoothstep(.636,.833,a*.31+fine*.31+b*.27+micro*.11);
flash+=float3(.45,.61,.64)*sparkle*(.25+.75*light)*enclosed;
float path=exp(-abs(p.x-3.25+1.44*sin(.21*p.y)+7.67*normalSlope.x)*.28);
float3 gold=lerp(float3(.097,.047,.111),float3(.793,.334,.157),saturate(.86*clouds+.28*path));
gold+=float3(1.44,.668,.158)*pow(path,3.)*smoothstep(.38,.73,bend)*1.27;
lake=lerp(lake,gold,golden*(1.-.77*enclosed));
flash*=lerp(float3(1,1,1),float3(1.22,.671,.29)*(1.+path*3.),golden);
lake=lerp(lake,float3(.127,.234,.35),snow*(.46-.31*hot));
lake*=1.-rain*.41;
// The bed remains visible in calm shallows while distant water catches the sky.
float shoreTexture=.58*w.n(p*float2(3.7,5.2)+t*.07)+.42*w.n(p*12.1-t*.09);
float shore=(1.-smoothstep(.10,.72,waterDepth))*(1.-.54*fresnel);
lake=lerp(lake,float3(.039,.135,.124)*(.81+.19*shoreTexture),shore*.39);
lake=lerp(lake,lake*float3(.19,.27,.37)+float3(.003,.009,.017),night);
// The mirror is aligned with the springs only while in the highlands.
float strength=saturate(.43+fresnel*.64+.14*reach-.19*rain);
if(Watershed.z>2.5 && spring<.5)strength=0.;
strength=lerp(strength,saturate(.28+.34*basinDepth+.83*fresnel-.13*rain-.22*spring),enclosed);
float3 result=lake*(1.-recorded*strength)+clamp(m.rgb,0.,4.)*strength*float3(.52,.624,.687)*recorded;
// Broken dapple in the shallows, kept dim beneath reflected foliage.
float dapple=smoothstep(.62,.87,.49*a+.26*b+.25*broad);
if(enclosed>.5) {
    // Intersecting ripples focus a little sunlight on the stones below.
    float2 bed=p*2.53+normalSlope*.36;
    float net=abs(w.n(bed+.22*t)-w.n(bed.yx*1.23-.154*t+fine*.13));
    float focus=pow(saturate(1.-net*5.),3.)*smoothstep(.03,.28,waterDepth);
    dapple+=focus*(.34+.41*broad);
}
result+=enclosed*float3(.052,.117,.091)*dapple*(1.-basinDepth)*(1.-.64*recorded)*(1.-night);
result+=float3(.51,.74,.77)*spray*(1.-.69*night);
result+=flash*(1.-.79*rain)*(1.-.77*recorded)*(1.-.89*night);
float lip=(1.-smoothstep(.025,.19,waterDepth))*smoothstep(.43,.76,fine)*smoothstep(.006,.038,waterDepth);
float ripple=pow(saturate(.5+.5*sin(waterDepth*46.-t*1.8+shoreTexture*2.)),8.)*shore*.026*(1.-enclosed);
// A restrained moon path is broken by the same surface waves as the reflection.
float moonPath=exp(-abs(p.x-2.8+.72*sin(p.y*.16)+normalSlope.x*5.8)*.71);
float moon=moonPath*pow(saturate(.5+.5*sin(p.y*7.7+t*.69+a*7.)),13.)*.045*night*(1.-rain);
return result+(float3(.37,.53,.51)*(flecks+.075*lip+ripple))*(1.-.70*night)+float3(.48,.59,.63)*moon;
