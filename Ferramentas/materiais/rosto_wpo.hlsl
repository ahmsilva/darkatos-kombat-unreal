// WPO facial desativado (mantém parâmetros para compatibilidade sem deformar mandíbula/sobrancelhas)
return float3(0.0, 0.0, 0.0) * (Antes.z + Boca + Raiva) * 0.0;
