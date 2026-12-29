Aspereza = lerp(Aspereza, lerp(clamp(rostoD.b - 0.15 * min(suor, 1) * (0.7 + 0.6 * largo) - 0.10 * corou, 0.24, 0.9), asperezaSangue, sg), rosto * (1 - terra));
Aspereza = lerp(Aspereza, max(Aspereza - 0.17, 0.22), saturate(Calor) * PesoCalor * pow(tO.Sample(tOSampler, clamp(U1, 0.004, 0.996)).r, 1.5) * rosto); // o calor faz a pele suar em volta dos olhos
Aspereza = lerp(Aspereza, 0.92, K.sv(0.2, 0.9, -PesoRosto));
