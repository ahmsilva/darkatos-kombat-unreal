// WPO do tronco e galhos (Vertex Shader, LWC-safe): balança na direção do vento global quando Fixa > 0
if (Fixa <= 0.001) return float3(0, 0, 0);
float3 p = WSDemote(Lugar) * 0.01;
float2 vxy = Vento.xy; float vel = length(vxy);
float2 dir = vel > 1e-4 ? vxy / vel : float2(1, 0), perp = float2(-dir.y, dir.x);
float forca = max(Vento.w, 0.15);
float curva = pow(saturate(UV1.x), 1.7) * saturate(Fixa);
float fase = dot(p.xy, dir);
float balanco = sin(fase * 0.14 - T * 1.45 + dot(p.xy, perp) * 0.08);
float dobra = min((0.52 + 0.34 * balanco) * forca, 1.85);
float2 horiz = dir * (dobra * curva * 34.0) + perp * (sin(T * 1.9 + fase * 0.18) * forca * curva * 9.0);
float quedaZ = -min(dot(horiz, horiz) * 0.0025, 14.0 * curva) + Vento.z * curva * 0.35;
return float3(horiz, quedaZ);
