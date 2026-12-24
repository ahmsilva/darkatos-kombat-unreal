# Texturas

- `paredao`, `grama`, `terra`, `rocha`, `queimado` e `ceu`: Poly Haven, licença CC0 (domínio público). Originais: cliff_side, rocky_terrain_02, dry_ground_rocks, rock_face_03, burned_ground_01 e kloofendal_48d_partly_cloudy_puresky. https://polyhaven.com
- `lua`: NASA, CGI Moon Kit (LRO). https://svs.gsfc.nasa.gov/4720/
- `planeta`: NASA Goddard, Blue Marble (Reto Stöckli). https://commons.wikimedia.org/wiki/File:Land_ocean_ice_2048.jpg
- `fx_explosao`, `fx_estouro`, `fx_fogo`, `fx_chama` e `fx_fumaca`: simulações de fluido da Unity Labs (VFX Image Sequences & Flipbooks), licença CC0. Originais, na mesma ordem: Explosion02HD, Explosion00, FireBall01, Flame03-hollow e WispySmoke01. https://unity.com/blog/engine-platform/free-vfx-image-sequences-flipbooks

Os arquivos `fx_` são filmes: cada quadro da imagem é um instante. Vermelho e verde guardam o calor, azul guarda a luz da fumaça e a transparência guarda o contorno; a cor é dada pelo jogo. Para refazer a partir dos originais: `uv run --no-project --with numpy --with pillow python ferramentas/efeitos_atlas.py PASTA_BAIXADA texturas`.

Os arquivos `_n` são os mapas de relevo. Tudo foi reduzido e convertido para webp.
