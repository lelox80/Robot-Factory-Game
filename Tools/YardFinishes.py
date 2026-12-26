"""Bake three optional weathering treatments using the Weathered kit's paint fields.

Run with Python from the game checkout. Does not read or overwrite authored textures.
All three studies share UVs, per-placement row ordering, metal exposure and cables.
"""
from functools import partial
from pathlib import Path
import numpy as np
from LookSurfaces import bake, clip, mix, rgb

OUT = Path(__file__).resolve().parents[1] / 'AssetKits' / 'Weathered'
# Deposit, dry residue, washed paint, pool thickness, runoff strength, soil at base.
RECIPES = {
    'Lime':  ('2b2926', '73614b', 'ddd7c9', .44, .98, .36),
    'Umber': ('281913', '815235', 'c5b59b', .69, .86, .73),
    'Soot':  ('191518', '544237', 'd4cfc0', .91, 1.14, .92),
}
SUBSTRATES = {0, 1, 2, 3, 4, 7, 8, 9, 11, 13, 17, 18, 19, 20, 21, 22,
              30, 35, 36, 41, 42, 44, 45, 48, 58, 59, 62, 63}


def smooth(x):
    t = clip(x)
    return t*t*(3-2*t)


def finish(paint, tile, variant, trim, *, name):
    if tile not in SUBSTRATES:
        return paint
    rng = np.random.default_rng(4130 + 331*tile + variant + 76*trim)
    h, w, _ = paint.shape
    v, u = np.mgrid[:h, :w]
    q = v / (h-1)
    # Continuous periodic octaves at the native texel pitch. Independent of UV yaw.
    fx = np.fft.rfftfreq(w)[None, :]
    fy = np.fft.fftfreq(h)[:, None]

    def field(width, height=None):
        d = (fx*width)**2 + (fy*(height or width))**2
        a = np.fft.rfft2(rng.normal(size=(h,w)))
        f = np.fft.irfft2(a*d*np.exp(-d), s=(h,w))
        return f / max(f.std(), 1.e-6)

    ink, dust, wash, strength, flow, base = RECIPES[name]
    grain = rng.normal(size=(h,w))
    patch = .73*field(82) + .43*field(33) + .31*field(14) + .19*field(6)
    grit = .54*field(8) + .33*field(4) + .34*grain
    chalk = tile in (0, 9, 36, 59, 63)
    floor = tile in (8, 30, 35, 41)
    metal = tile in (1, 2, 3, 4, 11, 44, 48, 62)
    amount = .18 if tile == 7 else .61 if metal else .85 if floor else 1.
    # Preserve the shape and colour range of exposed iron under the deposits.
    red = clip((paint[:,:,0] - paint[:,:,1] - 25)/36)
    light = clip((paint[:,:,1]-54)/97) * (1.-.86*red)
    if chalk:
        value = (paint[:,:,1] / {0:177,9:127,36:168,59:161,63:198}[tile])[...,None]
        paint = mix(paint, rgb(wash)*value, light*.86)
    else:
        paint = mix(paint, paint * [1.13, .91, .81], .8 * amount)
    # Drainage only on gravity-locked parts. Ivory uses continuous, upright UVs.
    veil = .0
    sludge = .0
    if trim or tile in (9, 48, 63):
        streak = .64*field(13,114)+.37*field(6,72)+.23*field(3,44)
        ledge = .0
        if trim or tile == 63:
            bleed = .43*field(34,190)+.23*field(9,110)
            ledge = smooth((.37 - q + .29*bleed + .06*patch + .03*grit)*4)
            # Vary individual rivulets in width, length and distance from the lip.
            for _ in range(w//9):
                center = rng.uniform(0, w)
                length = rng.uniform(.14, .85)
                band = rng.uniform(.45, 2.4) + 3.2*np.exp(-q*13)
                dx = (u - center + w/2) % w - w/2 + q*rng.normal() + .23*patch
                drop = smooth((length-q)*9)*smooth(1.-np.abs(dx)/band)
                ledge = np.maximum(ledge,drop*rng.uniform(.49,.97))
        veil = flow*clip(.26*streak+.08*grit+.18*patch+.15+.70*ledge)
        if tile == 63:
            sludge = base*smooth(4*(q-.73+.055*patch+.024*grit))
    if floor:
        sludge = base*smooth(.52*patch+.16*grit+.37)
    silt = smooth(.44+.30*patch+.13*grit)
    film = clip(strength*(.18+.74*silt)+.56*sludge+.32*veil)
    damp = clip(.70*veil+.55*sludge+.36*strength*smooth(.40*patch+.29*grit))
    under = paint * (1 + (.048*patch+.044*grit)[...,None])
    darken = rgb(dust) * (.28+.65*clip(paint[:,:,1]/167))[...,None]
    coat = mix(under, darken, amount*film*(1.-.53*red))
    stain = rgb(ink)*(.58+.42*clip(paint[:,:,1]/110))[...,None]
    return mix(coat,stain,amount*damp*(1.-.33*red))


if __name__ == '__main__':
    for recipe in RECIPES:
        layers = bake(partial(finish, name=recipe))
        layers[0].save(OUT / ('T_Yard' + recipe + '.png'))
        print('Baked', recipe, layers[0].size)
