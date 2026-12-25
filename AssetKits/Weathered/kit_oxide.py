"""Generate the three coupled corrosion layers for the Weathered atlas.

All wavelengths are expressed in native texture texels. No preferred up vector,
mesh name, map coordinates, lighting direction or source photograph is used.
"""
import numpy as np


def ramp(f, start, end):
    a = np.clip((f - start) / (end - start), 0., 1.)
    return a*a*(3. - 2.*a)


def breaks(weave, scale, grit, pores, seed, variant, ivory):
    """Sparse patches of undercut paint. One quiet sample in each row bank.

    Candidate centres share a minimum separation. A broken cluster of lobes
    sits under each centre. Only the patch boundaries fade at the tile apron.
    The original periodic fine noise is continuous over the whole tile.
    """
    h,w = weave.shape
    patches=np.zeros_like(weave)
    if variant is None:
        return patches
    prng=np.random.default_rng(seed+991083)
    # Choose a different quiet row for each finish. Decouple total damaged
    # area from the number of patches. The atlas has no regular spot grid.
    if ivory:
        # Continuous enamel UVs. Keep the two largest patches away from the
        # centre strip, which narrow upright panels also sample.
        centres=[(.196,.24,.093),(.751,.776,.098),(.562,.164,.043)]
    else:
        finish=(seed-13799-113*variant)
        quiet=1+((finish*7+2)%4)
        mode=(variant-quiet)%4 if variant else 1
        radii={0:(),1:(.075,),2:(.115,.050),3:(.089,.061,.042)}[mode]
        centres=[]
        for radius in radii:
            for _ in range(80):
                u,v=prng.uniform(.135,.865,size=2)
                if all((u-p)**2+(v-q)**2 > (radius+r+.135)**2 for p,q,r in centres):
                    centres.append((u,v,radius))
                    break
    if not centres:
        return patches
    yy,xx=np.mgrid[:h,:w]
    border=ramp(np.minimum.reduce((xx,yy,w-1-xx,h-1-yy)),2.,8.)
    for u,v,r in centres:
        angle=prng.uniform(0.,2.*np.pi)
        a,b=np.cos(angle),np.sin(angle)
        radius=r*min(w,h)
        x=(xx-u*w)/radius
        y=(yy-v*h)/radius
        along=a*x+b*y+.135*weave+.047*grit
        across=-b*x+a*y+.17*scale+.057*pores
        # Overlapping cavities with off-axis torn edges, never a repeated decal.
        score=1.-np.hypot(along/1.09,across/.64)
        for k in range(prng.integers(3,7)):
            centre=prng.uniform(-1.05,1.05)
            skew=prng.uniform(-.58,.58)
            lobe=prng.uniform(.23,.65)
            score=np.maximum(score,lobe-np.hypot(along-centre,across-skew))
        score+=.112*weave+.086*scale+.068*grit+.035*pores
        patches=np.maximum(patches,ramp(score,-.19,.175))
    # Pinholes of surviving paint break up even the deeper exposed areas.
    return patches*border*(1.-.78*ramp(.55*scale-.6*pores, 1.28, 2.24))


def corrosion(shape, seed, bias=0.0, wet=0.0, variant=None, ivory=False):
    """Return tint, embedded iron and rough crust masks on a seamless domain."""
    rand = np.random.default_rng(seed)
    h, w = shape
    fy = np.fft.fftfreq(h)[:, None]
    fx = np.fft.rfftfreq(w)[None, :]
    radius2 = fx*fx + fy*fy

    def band(wavelength):
        # A radial bandpass in the Fourier domain wraps across both tile edges.
        # The DC component vanishes. No horizontal or vertical lattice is baked.
        q = radius2 * wavelength**2
        filtered = np.fft.rfft2(rand.normal(size=shape)) * q * np.exp(-q)
        v = np.fft.irfft2(filtered, s=shape)
        return v / max(v.std(), 1.e-9)

    cloud = band(51.)
    weave = band(21.)
    scale = band(8.)
    grit = band(3.9)
    pores = rand.normal(size=shape)
    # Broken strands between pockets of bare paint. Unlike a thresholded
    # low-frequency field the pits can break up even inside an oxidised area.
    strand = np.exp(-3.8*(weave + .26*scale + .08*pores)**2)
    site = .33*cloud + .28*weave + .50*scale + .62*(strand-.31)
    field = site + .37*grit + .46*pores + bias + .75*wet
    stain = ramp(.76*site + .34*field + .17*grit, -.36, 1.56)
    rust = ramp(field, .75, 1.63)
    deep = ramp(field + .11*grit, 1.37, 2.14)
    lifted=breaks(weave, scale, grit, pores, seed, variant, ivory)
    # A thin warm rim and small patches of paint within the oxide. The
    # pinhole field remains exactly the same outside of the larger breaks.
    return stain, rust, deep, lifted, .45*cloud + .27*weave + .12*grit + .09*pores


def weather(paint, seed, bias=0., *, wet=0., dark=False, red=False, variant=None, ivory=False):
    """Correlate ochre halos, dark pitting, roughness and height at bake time."""
    stain, rust, deep, lifted, bed = corrosion(paint.shape[:2], seed, bias, wet, variant, ivory)
    def blend(a, b, coverage):
        return a + (np.array(b) - a) * coverage[..., None]
    # Iron migrates into the surrounding intact film first, then pits form.
    # Retain the kit's cool paint values so the level lights set the warmth.
    oxide = blend(np.array([161.,80.,36.]), [72.,37.,24.], deep)
    oxide = blend(oxide, [48.,33.,27.], deep**2 * .7)
    if dark:
        oxide *= .69
    if red:
        # Distinguish red enamel from the darker substrate below it.
        oxide *= .67
    halo = [104.,64.,36.] if dark else [175.,101.,48.]
    colour = blend(paint, halo, stain*(.21 if dark else .41))
    colour = blend(colour, oxide, rust)
    coverage = np.maximum(.25*stain, rust)
    relief = .018*stain - .095*rust - .055*deep
    if variant is not None:
        # Mix warm scale with deeper maroon. The existing fine pits are
        # legible even inside a large flake.
        plate=blend(np.array([105.,45.,25.]), [164.,74.,36.], ramp(bed,-.64,.75))
        plate=blend(plate,[55.,32.,24.],deep*.82+.10*rust)
        if dark or red:
            plate*=.69
        rim=4.*lifted*(1.-lifted)
        colour=blend(colour,plate,.91*lifted)
        colour*=1.-.20*rim[...,None]
        coverage=np.maximum(coverage,.91*lifted)
        relief-=.128*lifted + .051*rim
    return colour, coverage, relief
