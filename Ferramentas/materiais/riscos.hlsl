// linhas de velocidade em volta de quem corre. U1: transparência e proporção
float2 p=U0.xy-float2(.5,.48); float t=degrees(atan2(p.x*U1.y,-p.y)); t=t<0?t+360:t; float m=fmod(t,5.3);
float a=.69*saturate((m-2.2)/.2)*saturate((2.9-m)/.2)*saturate((length(p/float2(.7071,.7354))-.42)/.43); Alfa=a*U1.x; return float3(1,1,1);
