# Texturas

- `paredao`, `grama`, `terra`, `rocha`, `queimado` e `ceu`: Poly Haven, licença CC0 (domínio público). Originais: cliff_side, rocky_terrain_02, dry_ground_rocks, rock_face_03, burned_ground_01 e kloofendal_48d_partly_cloudy_puresky. https://polyhaven.com
- `T_Lua` e `T_Lua_N`: NASA's Scientific Visualization Studio, CGI Moon Kit (sonda LRO: câmera LROC e altímetro a laser LOLA), uso livre. Originais: lroc_color_16bit_srgb_8k.tif (`lua_cor.tif`) e ldem_16_uint.tif (`lua_alt.tif`). https://svs.gsfc.nasa.gov/4720/
- `T_Planeta` e `T_Planeta_N`: NASA Earth Observatory, Blue Marble Next Generation (Reto Stöckli), uso livre. Originais: world.topo.bathy.200407.3x21600x10800.jpg (`terra_cor.jpg`, https://visibleearth.nasa.gov/images/73909/december-blue-marble-next-generation-w-topography-and-bathymetry, mês de julho) e gebco_08_rev_elev_21600x10800.jpg (`terra_alt.jpg`, https://visibleearth.nasa.gov/images/73934/topography).
- Nuvens de `T_Planeta`: NASA, Blue Marble 2002, domínio público. São a diferença entre https://commons.wikimedia.org/wiki/File:Land_ocean_ice_cloud_hires.jpg (`com_nuvem.jpg`) e https://commons.wikimedia.org/wiki/File:Nasa_land_ocean_ice_8192.jpg (`sem_nuvem.jpg`).
- `T_Sol` e `T_Sol_Borda`: Courtesy of NASA/SDO and the AIA, EVE, and HMI science teams, uso livre com este crédito (https://sdo.gsfc.nasa.gov/data/rules.php). São 42 fotos de 4096 pontos do arquivo Sun In Time: `f0304.jpg`, `f0171.jpg` e `f_HMI_cont_aiascale.jpg`, de dois em dois dias, de 11/10 a 06/11/2014, em `https://suntoday.lmsal.com/sdomedia/SunInTime/AAAA/MM/DD/`. Salve cada uma como `AAAAMMDD_nome.jpg` e rode `Ferramentas/cenas/sol.py`.
- Para refazer as da Terra e da lua, baixe os originais com os nomes entre parênteses e rode `Ferramentas/cenas/astros.py`. `SM_Terra` e `SM_Cascalho` são nossos, feitos por `Ferramentas/cenas/terra.mjs`.
- `fx_explosao`, `fx_estouro`, `fx_fogo`, `fx_chama` e `fx_fumaca`: simulações de fluido da Unity Labs (VFX Image Sequences & Flipbooks), licença CC0. Originais, na mesma ordem: Explosion02HD, Explosion00, FireBall01, Flame03-hollow e WispySmoke01. https://unity.com/blog/engine-platform/free-vfx-image-sequences-flipbooks
- `lava` (cor, relevo, aspereza e brilho): ambientCG, item Lava001, licença CC0. https://ambientcg.com/a/Lava001 (licença: https://docs.ambientcg.com/license/). O original não traz oclusão: a de `T_Lava_ARM` foi calculada a partir do mapa de altura.
- `racha` (chão seco rachado): Poly Haven, item mud_cracked_dry_03, licença CC0. https://polyhaven.com/a/mud_cracked_dry_03
- Mapas `_ARM` de `grama`, `terra`, `paredao` e `rocha`: os mesmos itens da Poly Haven da primeira linha, CC0. https://polyhaven.com/a/rocky_terrain_02, https://polyhaven.com/a/dry_ground_rocks, https://polyhaven.com/a/cliff_side e https://polyhaven.com/a/rock_face_03 (licença: https://polyhaven.com/license)
- `SM_Bloco1`, `SM_Bloco2` e `SM_Bloco3` (blocos dos destroços): Poly Haven, itens moon_rock_01, moon_rock_03 e moon_rock_04, licença CC0, só a forma, simplificada para uns 2.600 triângulos. https://polyhaven.com/a/moon_rock_01, https://polyhaven.com/a/moon_rock_03 e https://polyhaven.com/a/moon_rock_04
- `fx_terra` (terra que voa) e `fx_nuvem` (fumaça densa): Unity Labs, na mesma página acima, licença CC0. Originais: Explosion01-light-nofire e Cloud01.
- `T_Geada`, `T_Gelo`, `T_Gelo_N` e `SM_Bloco_Gelo` são nossos, feitos por `Ferramentas/arena/gelo.py`.

Os arquivos `_ARM` guardam três mapas: vermelho = oclusão, verde = aspereza, azul = metal. `T_Lava_E` é o brilho, em cinza. Nos `_N` o verde aponta para cima (padrão OpenGL).

Os arquivos `fx_` são filmes: cada quadro da imagem é um instante. Vermelho e verde guardam o calor, azul guarda a luz da fumaça e a transparência guarda o contorno; a cor é dada pelo jogo. Para refazer a partir dos originais: `uv run --no-project --with numpy --with pillow python ferramentas/efeitos_atlas.py PASTA_BAIXADA texturas`.

Os arquivos `_n` são os mapas de relevo. Tudo foi reduzido e convertido para webp.
