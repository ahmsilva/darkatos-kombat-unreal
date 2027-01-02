#include "Remates.h"
#include "Regras.h"
namespace dk
{
static constexpr double C = Remate::CHAO;

/** Dedos: soco no corpo, ergue pelo pescoço com uma mão só, encara e solta o olhar à queima-roupa */
static const Remate DEDOS = { 2.5,
	{ { 0, -0.95, 0, 0.95, 0 }, { 0.26, -0.95, 0, 0.95, 0 }, { 0.34, -0.38, 0, 0.5, 0 }, { 0.6, -0.45, 0, 0.58, 0 }, { 0.74, -0.42, 0, 0.4, 0 }, { 1.02, -0.42, 0, 0.4, 0.32 }, { 1.52, -0.42, 0, 0.4, 0.34 }, { 1.92, -0.5, 0, 4.2, 0, 1, true }, { 2.12, -0.5, 0, 6, C, 1, true }, { 2.5, -0.5, 0, 6.8, C } },
	{ { 0, "tr_arma_corpo" }, { 0.26, "tr_arma_corpo" }, { 0.34, "tr_corpo" }, { 0.46, "tr_corpo" }, { 0.62, "pega_bote_arma" }, { 0.74, "pega_bote" }, { 0.84, "pega_puxa" }, { 1.02, "pega_ergue" }, { 1.56, "pega_ergue" }, { 1.68, "olhos_fogo" }, { 2.3, "olhos_fogo" }, { 2.5, "tr_g" } },
	{ { 0, "tr_grogue" }, { 0.34, "tr_grogue" }, { 0.39, "tr_dor_corpo" }, { 0.7, "tr_dor_corpo" }, { 0.8, "preso_choque" }, { 1.02, "preso_pega" }, { 1.52, "preso_pega" }, { 1.62, "arremesso_voa" }, { 2.1, "arremesso_voa" }, { 2.17, "caido_bate" }, { 2.5, "caido_bate" } },
	{ { 0, 18, 3.2, 0.8, 1.15, 46, 5, 0.5, 0 }, { 0.7, -28, 2.9, 0.7, 1.45, 44, -6, 0.5, 0 }, { 1.5, 38, 5.6, 1.5, 1.1, 54, 5, 0, 0 }, { 2.04, -20, 8, 1.2, 0.8, 56, 0, 0.6, 3 } } };

/** Marcão: só pernas. Joelhada, chute que manda para o alto, três chutes lá em cima e o calcanhar que desce girando */
static const Remate MARCAO = { 2.35,
	{ { 0, -0.95, 0, 0.95, 0 }, { 0.24, -0.95, 0, 0.95, 0 }, { 0.32, -0.3, 0, 0.42, 0 }, { 0.52, -0.4, 0, 0.55, 0 }, { 0.62, -0.3, 0, 0.5, 0 }, { 0.76, -0.3, 0.1, 0.5, 2.9, 1, true }, { 0.895, -0.3, 0.2, 0.5, 4 }, { 0.9, -0.5, 3.9, 0.5, 4.02 }, { 1.0, -0.38, 4, 0.5, 4.1 }, { 1.14, -0.3, 4.15, 0.58, 4.25 }, { 1.28, -0.22, 4.3, 0.66, 4.5 }, { 1.62, -0.2, 5.5, 0.6, 4.75 }, { 1.72, -0.2, 5.45, 0.6, 4.7 }, { 1.92, -0.2, 5.2, 0.7, C, 1, true }, { 2.35, -0.2, 4.6, 0.7, C } },
	{ { 0, "tr_arma_joelho" }, { 0.24, "tr_arma_joelho" }, { 0.32, "tr_joelho" }, { 0.44, "tr_joelho" }, { 0.54, "pre_foguete" }, { 0.62, "foguete" }, { 0.86, "foguete" }, { 0.9, "tr_arma_chute" }, { 1.0, "tr_chute" }, { 1.07, "pre_chute_m" }, { 1.14, "chute_m" }, { 1.21, "pre_lado" }, { 1.28, "chute_alto" }, { 1.44, "pre_lado", 200 }, { 1.6, "pre_machado", 360 }, { 1.66, "pre_machado", 360 }, { 1.72, "machado", 360 }, { 1.95, "machado", 360 }, { 2.35, "tr_g", 360 } },
	{ { 0, "tr_grogue" }, { 0.32, "tr_grogue" }, { 0.37, "tr_dor_corpo" }, { 0.62, "tr_dor_corpo" }, { 0.67, "tr_dor_cima" }, { 0.88, "tr_voa_alto" }, { 1.0, "tr_voa_alto" }, { 1.04, "tr_dor_lado" }, { 1.14, "tr_dor_lado" }, { 1.18, "tr_dor_corpo" }, { 1.28, "tr_dor_corpo" }, { 1.33, "tr_dor_cima" }, { 1.55, "tr_voa_alto" }, { 1.72, "tr_voa_alto" }, { 1.77, "arremesso" }, { 1.92, "arremesso" }, { 1.97, "caido_bate" }, { 2.35, "caido_bate" } },
	{ { 0, 18, 3.2, 0.8, 1.15, 46, 5, 0.5, 0 }, { 0.58, -10, 4.4, -0.5, 2.2, 54, -6, 0, 1 }, { 0.92, 24, 3.4, 0.9, 1.2, 48, 7, 0.4, 2 }, { 1.4, -22, 4.2, 2, 1.6, 52, -8, 0.6, 2 }, { 1.84, -20, 7, 0.9, 0.9, 56, 0, 0.6, 3 } } };

/** Boris: corta para cima, some e corta de três lados, atravessa de um passo só e guarda a espada; é quando ela entra na bainha que os cortes abrem */
static const Remate BORIS = { 2.75,
	{ { 0, -0.95, 0, 0.95, 0 }, { 0.26, -0.95, 0, 0.95, 0 }, { 0.36, -0.6, 0, 0.5, 0 }, { 0.6, -0.6, 0.1, 0.4, 1.1 }, { 0.655, -0.6, 0.1, 0.4, 1.15 }, { 0.66, 1.65, 1.3, 0.4, 1.15, -1 }, { 0.78, 1.4, 1.2, 0.36, 1.2, -1 }, { 0.915, 1.4, 1.2, 0.36, 1.25, -1 }, { 0.92, -0.85, 1.3, 0.36, 1.25 }, { 1.02, -0.62, 1.3, 0.4, 1.3 }, { 1.155, -0.62, 1.3, 0.4, 1.35 }, { 1.16, 1.65, 1.3, 0.4, 1.35, -1 }, { 1.24, 1.4, 1.4, 0.36, 1.4, -1 }, { 1.395, 1.4, 1.4, 0.36, 1.5, -1 }, { 1.4, -2.9, 1.4, 0.36, 1.5 }, { 1.74, -3, 1.4, 0.36, 1.5 }, { 1.84, 3.4, 1.4, 0.36, 1.5, 1, true }, { 2.3, 3.7, 1.4, 0.36, 1.45 }, { 2.52, 3.7, 1.4, 0.3, C, 1, true }, { 2.75, 3.7, 1.4, 0.2, C } },
	{ { 0, "espada_saca" }, { 0.26, "espada_baixa" }, { 0.36, "corte_sobe" }, { 0.5, "corte_sobe_fim" }, { 0.66, "espada_alta" }, { 0.78, "corte_desce" }, { 0.88, "corte_desce_fim" }, { 0.92, "espada_saca" }, { 1.02, "corte_lado" }, { 1.12, "corte_lado_fim" }, { 1.16, "espada_baixa" }, { 1.24, "corte_sobe" }, { 1.36, "corte_sobe_fim" }, { 1.42, "trovao_prepara" }, { 1.72, "trovao_prepara" }, { 1.78, "trovao_corre" }, { 1.84, "trovao_corta" }, { 2.04, "trovao_corta" }, { 2.24, "vitoria_boris" }, { 2.75, "vitoria_boris" } },
	{ { 0, "tr_grogue" }, { 0.36, "tr_grogue" }, { 0.41, "tr_dor_cima" }, { 0.62, "tr_voa_alto" }, { 0.78, "tr_voa_alto" }, { 0.82, "tr_dor_lado" }, { 1.02, "tr_dor_lado" }, { 1.06, "tr_dor_corpo" }, { 1.24, "tr_dor_corpo" }, { 1.29, "tr_dor_cima" }, { 1.5, "tr_grogue" }, { 1.84, "tr_grogue" }, { 1.89, "tr_dor_corpo" }, { 2.28, "tr_dor_corpo" }, { 2.33, "tr_dor_cima" }, { 2.42, "arremesso" }, { 2.52, "arremesso" }, { 2.57, "caido_bate" }, { 2.75, "caido_bate" } },
	{ { 0, 18, 3.2, 0.8, 1.15, 46, 5, 0.5, 0 }, { 0.64, -14, 4.2, 1.2, 1.1, 50, -5, 0.4, 2 }, { 1.38, 26, 5, 0.7, 1.1, 48, 4, 0.8, 2 }, { 1.8, 30, 5.6, 1, 1.1, 50, 0, 0.5, 2 }, { 2.36, -20, 6.6, 1.2, 1, 56, 5, 0.4, 1 } },
	2.2, { { 0.27, 0.46 }, { 0.68, 0.86 }, { 0.93, 1.1 }, { 1.17, 1.34 }, { 1.74, 1.96 } } };

/** Raff: cabeçada, agarra pelo rosto, mergulha com o rival até o chão, ergue, bate de novo e termina com um pisão */
static const Remate RAFF = { 2.8,
	{ { 0, -0.95, 0, 0.95, 0 }, { 0.26, -0.95, 0, 0.95, 0 }, { 0.34, -0.26, 0, 0.44, 0 }, { 0.58, -0.4, 0, 0.62, 0 }, { 0.72, -0.4, 0, 0.45, 0 }, { 1.02, -0.4, 0.25, 0.35, 0.6 }, { 1.12, -0.4, 0.25, 0.35, 0.6 }, { 1.32, -0.35, C, 0.5, C, 1, true }, { 1.46, -0.35, C, 0.5, C }, { 1.64, -0.35, C, 0.15, C + 1.1 }, { 1.74, -0.35, C, 0.15, C + 1.15 }, { 1.86, -0.35, C, 0.6, C, 1, true }, { 2.1, -0.35, C, 0.6, C }, { 2.32, -0.15, C + 0.5, 0.6, C }, { 2.42, 0.05, C, 0.6, C, 1, true }, { 2.8, 0.05, C, 0.6, C } },
	{ { 0, "tr_arma_cabeca" }, { 0.26, "tr_arma_cabeca" }, { 0.34, "tr_cabeca" }, { 0.46, "tr_cabeca" }, { 0.6, "raff_bote" }, { 0.72, "raff_choque" }, { 0.9, "raff_ergue" }, { 1.02, "raff_alto" }, { 1.12, "raff_alto" }, { 1.28, "raff_esmaga" }, { 1.46, "raff_esmaga" }, { 1.64, "mart_alto" }, { 1.74, "mart_alto" }, { 1.86, "mart_bate" }, { 2.02, "mart_bate" }, { 2.22, "pre_raiva" }, { 2.34, "pre_raiva" }, { 2.42, "praiva" }, { 2.8, "praiva" } },
	{ { 0, "tr_grogue" }, { 0.34, "tr_grogue" }, { 0.39, "tr_dor_cima" }, { 0.66, "tr_dor_cima" }, { 0.78, "preso_choque" }, { 0.92, "preso_rosto" }, { 1.04, "preso_rosto_alto" }, { 1.16, "preso_rosto_alto" }, { 1.24, "preso_cai" }, { 1.34, "preso_rosto_bate" }, { 1.46, "preso_rosto_bate" }, { 1.64, "preso_rosto_alto" }, { 1.76, "preso_cai" }, { 1.87, "preso_rosto_bate" }, { 2.42, "preso_rosto_bate" }, { 2.47, "caido_bate" }, { 2.8, "caido_bate" } },
	{ { 0, 18, 3.2, 0.8, 1.15, 46, 5, 0.5, 0 }, { 0.68, -22, 3.6, 0.6, 1.5, 50, -6, 0.3, 0 }, { 1.14, 20, 6.4, 0.9, 1, 56, 4, 0, 2 }, { 1.48, -24, 5, 0.6, 1.3, 54, -5, 0.4, 3 }, { 2.12, 28, 5.6, 0.7, 1.1, 56, 5, 0.8, 3 } } };

/** Mario: corte de fogo para cima, sobe junto girando e corta de novo, para lá no alto e desce o sol inteiro em cima do rival */
static const Remate MARIO = { 2.45,
	{ { 0, -0.95, 0, 0.95, 0 }, { 0.26, -0.95, 0, 0.95, 0 }, { 0.36, -0.6, 0, 0.5, 0 }, { 0.5, -0.6, 0.2, 0.5, 1.8, 1, true }, { 0.86, -0.6, 3.1, 0.45, 3.3 }, { 0.94, -0.6, 3.2, 0.45, 3.4 }, { 1.26, -0.75, 5.2, 0.45, 4.2 }, { 1.52, -0.75, 5.4, 0.45, 4.3 }, { 1.62, -0.65, 4.4, 0.45, 4.1, 1, true }, { 1.84, -0.6, C, 0.6, C, 1, true }, { 2.45, -0.6, C, 0.6, C } },
	{ { 0, "m_kesa_fim" }, { 0.26, "m_kesa_fim" }, { 0.36, "m_sobe" }, { 0.5, "m_sobe_fim" }, { 0.72, "m_lado_arma", 180 }, { 0.92, "m_lado", 360 }, { 1.04, "m_lado_fim", 372 }, { 1.26, "m_alta", 360 }, { 1.52, "m_alta", 360 }, { 1.62, "m_cai", 360 }, { 1.84, "m_cai", 360 }, { 1.96, "m_cai_fim", 360 }, { 2.45, "m_cai_fim", 360 } },
	{ { 0, "tr_grogue" }, { 0.36, "tr_grogue" }, { 0.41, "tr_dor_cima" }, { 0.66, "tr_voa_alto" }, { 0.92, "tr_voa_alto" }, { 0.96, "tr_dor_lado" }, { 1.12, "tr_dor_lado" }, { 1.36, "tr_voa_alto" }, { 1.62, "tr_voa_alto" }, { 1.67, "arremesso" }, { 1.84, "arremesso" }, { 1.89, "caido_bate" }, { 2.45, "caido_bate" } },
	{ { 0, 18, 3.2, 0.8, 1.15, 46, 5, 0.5, 0 }, { 0.42, -12, 4.8, 0, 1.6, 54, -6, 0, 2 }, { 1.1, 22, 4.6, -0.2, 1.8, 54, 6, 0.6, 2 }, { 1.72, -20, 7.4, 1, 1, 56, 0, 0.6, 3 } },
	99, { { 0.28, 0.48 }, { 0.76, 1.02 }, { 1.54, 1.9 } } };

/** Roveda: empurra sem encostar, ergue o rival com a mão aberta, três lanças o atravessam e a mão desce, levando-o junto */
static const Remate ROVEDA = { 2.5,
	{ { 0, -0.95, 0, 0.95, 0 }, { 0.26, -0.95, 0, 0.95, 0 }, { 0.34, -0.55, 0, 0.6, 0 }, { 0.62, -0.7, 0, 2.7, 0 }, { 1.02, -0.7, 0.15, 2.7, 2.5 }, { 1.44, -0.7, 0.25, 2.8, 2.7 }, { 1.68, -0.7, 0.3, 2.8, 3.1 }, { 1.9, -0.7, 0.3, 2.9, C, 1, true }, { 2.5, -0.7, 0, 2.9, C } },
	{ { 0, "rov_empurra_arma" }, { 0.26, "rov_empurra_arma" }, { 0.34, "rov_empurra" }, { 0.56, "rov_empurra" }, { 0.72, "rov_ergue_arma" }, { 1.02, "rov_ergue" }, { 1.3, "rov_ergue" }, { 1.44, "rov_fecha" }, { 1.64, "rov_alto" }, { 1.72, "rov_alto" }, { 1.88, "rov_desce" }, { 2.2, "rov_desce" }, { 2.5, "repouso_roveda" } },
	{ { 0, "tr_grogue" }, { 0.34, "tr_grogue" }, { 0.39, "tr_dor_corpo" }, { 0.64, "tr_dor_corpo" }, { 0.78, "preso_choque" }, { 1.02, "preso_pega" }, { 1.17, "preso_pega" }, { 1.21, "tr_dor_lado" }, { 1.29, "tr_dor_lado" }, { 1.33, "tr_dor_corpo" }, { 1.43, "tr_dor_corpo" }, { 1.47, "tr_dor_cima" }, { 1.68, "tr_voa_alto" }, { 1.74, "arremesso" }, { 1.9, "arremesso" }, { 1.95, "caido_bate" }, { 2.5, "caido_bate" } },
	{ { 0, 18, 3.2, 0.8, 1.15, 46, 5, 0.5, 0 }, { 0.58, -24, 5.0, 0.6, 1.5, 54, -5, 0.3, 1 }, { 1.06, 30, 5.8, 1.9, 1.5, 54, 5, 0.6, 1 }, { 1.62, -18, 8, 1.1, 0.9, 58, 0, 0.6, 3 } } };

const Remate* Remate::de(const Ficha& f) { return f.heroi ? &DEDOS : f.portoes ? &MARCAO : f.chidori ? &BORIS : f.lendario ? &RAFF : f.chamas ? &MARIO : f.metal ? &ROVEDA : nullptr; }
}
