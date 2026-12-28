"""Faz as texturas da Terra e da lua das cenas finais a partir dos mapas públicos da NASA. Os endereços estão em Fonte/Arena/CREDITOS.md.
Uso: uv run --no-project --with numpy --with pillow --with tifffile --with imagecodecs python astros.py <pasta baixada> <Fonte/Arena>
T_Planeta: cor, com as nuvens na transparência | T_Planeta_Cor: a mesma cor com o dobro da definição, sem as nuvens | T_Planeta_N: relevo (vermelho = leste, verde = norte), azul = mar
T_Lua: cor | T_Lua_N: relevo do mesmo jeito, azul = altura, para as crateras fazerem sombra"""
import sys
import numpy as np
import tifffile
from PIL import Image

DE, PARA = sys.argv[1] + '/', sys.argv[2] + '/'
Image.MAX_IMAGE_PIXELS = None


def reduz(a, larg):
    """uma camada de números com vírgula, no tamanho pedido"""
    return np.asarray(Image.fromarray(a.astype(np.float32), 'F').resize((larg, larg // 2), Image.LANCZOS))


def foto(nome, larg, modo='RGB'):
    x = Image.open(DE + nome)
    x.draft(modo, (larg, larg // 2))
    return np.asarray(x.convert(modo).resize((larg, larg // 2), Image.LANCZOS), np.float32) / 255


def relevo(alt, forca):
    """altura (em raios do astro) vira inclinação para leste e para norte, de 0 a 1 com 0,5 no plano"""
    h, w = alt.shape
    passo, lat = 2 * np.pi / w, (0.5 - (np.arange(h) + 0.5) / h) * np.pi
    leste = (np.roll(alt, -1, 1) - np.roll(alt, 1, 1)) / (2 * passo * np.maximum(np.cos(lat), 0.08))[:, None]
    norte = np.zeros_like(alt)
    norte[1:-1] = (alt[:-2] - alt[2:]) / (2 * passo)
    x, y = -leste * forca, -norte * forca
    n = np.sqrt(1 + x * x + y * y)
    return x / n * 0.5 + 0.5, y / n * 0.5 + 0.5


def grava(nome, *camadas):
    a = (np.clip(np.dstack(camadas), 0, 1) * 255 + 0.5).astype(np.uint8)
    if a.shape[2] == 4:
        a[..., 3] = np.maximum(a[..., 3], 1)  # onde a transparência é zero o Unreal troca a cor
    Image.fromarray(a).save(PARA + nome + '.png')
    print(nome, a.shape, a.reshape(-1, a.shape[2]).mean(0).round(1))


def alisa(a):
    """borrão pequeno, dando a volta no mapa"""
    for eixo in (0, 1):
        a = sum(np.roll(a, k, eixo) * p for k, p in ((-2, 1), (-1, 4), (0, 6), (1, 4), (2, 1))) / 16
    return a


def lua():
    cor = tifffile.imread(DE + 'lua_cor.tif').astype(np.float32) / 65535
    grava('T_Lua', cor)
    alt = reduz(tifffile.imread(DE + 'lua_alt.tif').astype(np.float32) * 0.0005 / 1737.4, 4096)  # o original conta de meio em meio metro
    grava('T_Lua_N', *relevo(alt, 2.2), (alt - alt.min()) / (alt.max() - alt.min()))
    print('altura total da lua, em raios:', alt.max() - alt.min())


def terra():
    com, sem = foto('com_nuvem.jpg', 8192), foto('sem_nuvem.jpg', 8192)
    nuvem = ((com - sem) / np.maximum(1 - sem, 0.12)).min(2)  # nuvem é branco por cima: sobra em todas as cores
    grava('T_Planeta', foto('terra_cor.jpg', 8192), np.clip((nuvem - 0.05) / 0.85, 0, 1))
    detalhe()


def detalhe():
    """o que se vê de perto: a cor em 16 mil pontos (sem passar por números com vírgula, que não cabem na memória) e o relevo em 8 mil"""
    x = Image.open(DE + 'terra_cor.jpg').convert('RGB').resize((16384, 8192), Image.LANCZOS)
    x.save(PARA + 'T_Planeta_Cor.jpg', quality=96, subsampling=0)
    c = np.asarray(x.resize((8192, 4096), Image.BOX), np.float32) / 255
    mar = np.clip((c[..., 2] - np.maximum(c[..., 0], c[..., 1]) * 1.06) / 0.06, 0, 1)
    del x, c
    alt = foto('terra_alt.jpg', 8192, 'L') * 8.8  # em km. O original só tem 256 alturas: onde a diferença é menor que um degrau, vale a lisa, senão a planície vira escada
    lisa = alisa(alisa(alt))
    alt = lisa + (alt - lisa) * np.clip((np.abs(alt - lisa) - 0.025) / 0.05, 0, 1)
    grava('T_Planeta_N', *relevo(alt / 6371, 24), mar)


{'lua': lua, 'terra': terra, 'detalhe': detalhe}[sys.argv[3]]() if len(sys.argv) > 3 else (lua(), terra())
