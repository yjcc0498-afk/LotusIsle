float2 uv=p*1.68;
float n=w.n(uv+Clock.x*.24);
float2 warp=float2(n,w.n(uv*1.39-Clock.x*.32));
float lines=abs(w.n(uv*1.95+warp*1.53+Clock.x*.22)-w.n(uv*1.56-warp.yx*.92));
float caustic=pow(saturate(1.-lines*5.35),4.);
float shallow=exp(-abs(Pos.z)*.005);
return (float3(.005,.051,.068)+Dirt.rgb*float3(.51,.81,.69)*shallow*(.51+.5*n+.64*caustic))*(1.-.71*Clock.y);