// WPO facial (Vertex Shader): abre a mandíbula/lábio inferior na fala/grito (Boca) e franze o centro das sobrancelhas (Raiva)
float mBoca = smoothstep(150.2, 151.8, Antes.z) * (1.0 - smoothstep(153.6, 154.8, Antes.z)) * smoothstep(4.8, 6.4, Antes.y) * (1.0 - smoothstep(2.6, 4.5, abs(Antes.x)));
float mRaiva = smoothstep(160.2, 161.0, Antes.z) * (1.0 - smoothstep(162.0, 162.8, Antes.z)) * smoothstep(6.0, 7.2, Antes.y) * (1.0 - smoothstep(1.2, 3.0, abs(Antes.x)));
return float3(0.0, 0.0, -1.3 * saturate(Boca) * mBoca - 0.35 * saturate(Raiva) * mRaiva);
