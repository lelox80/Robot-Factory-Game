"""Material utility for assets using the Weathered UV contract, independent of any map."""
import unreal as u
from collections import Counter
import zlib

lib=u.MaterialEditingLibrary
slot=2
# Work in the vertex shader. Raw.x in 0..1 contains signs or original tiles.
# In 1..2, the top four rows contain gravity-dependent trim, the bottom four
# carry interchangeable paint samples. Each UV island stays inside one row.
# Only colour/normal/packed texture coordinates change. No extra texture reads.
code="""float row = floor(Raw.y * 8.0);
float3 cell = floor(Anchor * (1.0/25.0) + 0.5);
float key = dot(cell, float3(0.0961, 0.1963, 0.0707)) + InstanceSeed;
float amount = (Shift > 0.5) ? clamp(round(Shift)-1.0,0.0,3.0) : floor(frac(key)*4.0);
// Pair exchanges preserve all four rows. Each finish gets an independent
// ordering, even on adjacent modules sharing pivot spacing and rotation.
// Only the UV bank changes. Never rotate ribbing, labels or tangent vectors.
uint3 site = asuint(int3(cell));
uint column = (uint)floor(Raw.x * 8.0);
uint h = (site.x * 1597334677u) ^ (site.y * 3812015801u) ^ (site.z * 2798796415u);
h ^= column * 2246822519u + (uint)(InstanceSeed * 65535.0);
h ^= h >> 16;
h *= 2246822519u;
h ^= h >> 13;
uint lane = (uint)clamp(row-4.0,0.0,3.0);
uint sibling = lane ^ ((h >> (lane >> 1u)) & 1u);
uint bank = (uint)amount;
uint chosen = ((Shift > 0.5 ? lane : sibling) + bank) & 3u;
float delta = (float)chosen - (float)lane;
float paint = step(1.001, Raw.x) * step(4.0, row) * (1.0 - step(8.0, row));
// Horizontal reflection stays within a complete chalk/steel trim band.
float trim = step(1.001, Raw.x) * (1.0 - step(2.0, row)) * (2.0 * frac(amount * 0.5));
return float2(lerp(Raw.x, 3.0-Raw.x, trim), Raw.y + delta * paint * 0.125);"""

def props(o,**kw):
    for k,v in kw.items():
        o.set_editor_property(k,v)
    return o

def install(m):
    """Attach the kit selector to an existing Weathered master with UV0 x (0.5, 1)."""
    def node(name,x,y,**kw):
        return props(lib.create_material_expression(m,getattr(u,'MaterialExpression'+name),x,y),**kw)
    def wire(src,dst,key):
        assert lib.connect_material_expressions(src,'',dst,key),key
    uvkeys=[x for x in dir(u.MaterialProperty) if 'CUSTOMIZED' in x and x.endswith('0')]
    assert len(uvkeys)==1,uvkeys
    pin=getattr(u.MaterialProperty,uvkeys[0])
    count=m.get_editor_property('num_customized_u_vs')
    m.modify()
    if count==1:
        previous=lib.get_material_property_input_node(m,pin)
        assert isinstance(previous,u.MaterialExpressionCustom) and previous.get_editor_property('desc')=='Rain paint variations',m
        inputs=lib.get_inputs_for_material_expression(m,previous)
        lib.delete_material_expression(m,previous)
        for inp in inputs:
            if inp: lib.delete_material_expression(m,inp)
    else:
        assert count==0
        props(m,num_customized_u_vs=1)
    raw=node('TextureCoordinate',-2030,700)
    shift=node('ScalarParameter',-2040,920,parameter_name='Panel variation',default_value=0.,
               use_custom_primitive_data=True,primitive_data_index=slot)
    anchor=node('ActorPositionWS',-2040,1170)
    seed=node('PerInstanceRandom',-2040,1350)
    var=node('Custom',-1400,810,desc='Rain paint variations',code=code,
             description='Auto paint row or fixed override',output_type=u.CustomMaterialOutputType.CMOT_FLOAT2,
             inputs=[props(u.CustomInput(),input_name=k) for k in ('Raw','Shift','Anchor','InstanceSeed')])
    for src,key in zip((raw,shift,anchor,seed),('Raw','Shift','Anchor','InstanceSeed')):
        wire(src,var,key)
    assert lib.connect_material_property(var,'',pin)
    lib.set_base_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,True)

def prepare_mobility(actors,parents,reset_static=False):
    """Optional authoring pass. Pin moving components once, no runtime tick."""
    stats=Counter()
    for actor in actors:
        for c in actor.get_components_by_class(u.StaticMeshComponent):
            mat=c.get_material(0)
            if not mat: continue
            while isinstance(mat,u.MaterialInstanceConstant):
                mat=mat.get_editor_property('parent')
            if not mat or mat.get_path_name().split('.')[0] not in parents: continue
            fixed=c.get_editor_property('mobility')==u.ComponentMobility.MOVABLE
            stats['pinned' if fixed else 'auto']+=1
            if not fixed and not reset_static: continue
            p=c.get_world_location()
            token='%i/%i/%i'%(round(p.x),round(p.y),round(p.z))
            value=1+zlib.crc32(token.encode('ascii'))%4 if fixed else 0
            actor.modify()
            c.modify()
            c.set_default_custom_primitive_data_float(slot,float(value))
    return dict(stats)
