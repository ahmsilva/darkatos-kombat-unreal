// imagem final, igual à do original (src/pos.js): até 90% do branco nada muda; acima disso chega ao branco aos poucos, e luz forte demais satura a câmera
float3 c = max(Cena.rgb, 0) + max(Clarao.rgb, 0) * Forca; float m = max(c.r, max(c.g, c.b)); c += max(0, m - 1.2) * 0.055;
c = c < 0.9 ? c : 0.9 + 0.1 * (c - 0.9) / (c - 0.8);
c = c <= 0.0031308 ? c * 12.92 : 1.055 * pow(max(c, 1e-6), 1 / 2.4) - 0.055;
return c + (frac(sin(dot(Pixel, float2(12.9898, 78.233))) * 43758.5453) - 0.5) / 255; // grão mínimo: evita faixas nos clarões
