"""UE 5.9 -run=pythonscript. Adjust UVs only on the copied level's surface graphs."""
from pathlib import Path
import unreal as u
root = Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == root
data = root/'AssetKits'/'Weathered'
folder = '/Game/Kits/Weathered'
yard = '/Game/Arrival/Works/'
lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
prop = u.MaterialProperty
def props(o,**kw):
    for k,v in kw.items():
        o.set_editor_property(k,v)
    return o

def imported(name,kind='Color'):
    file = data/(name+'.png')
    assert file.is_file()
    task=props(u.AssetImportTask(),filename=str(file), destination_path=folder,
               destination_name=name, automated=True, save=False,
               replace_existing=True, replace_existing_settings=True)
    tools.import_asset_tasks([task])
    tex=assets.load_asset(folder+'/'+name)
    assert tex, file
    tc = u.TextureCompressionSettings
    fmt = {'Color':tc.TC_DEFAULT,'Masks':tc.TC_MASKS,'Normal':tc.TC_NORMALMAP}[kind]
    props(tex,compression_settings=fmt, srgb=kind=='Color', filter=u.TextureFilter.TF_NEAREST)
    assert assets.save_loaded_asset(tex, False)
    return tex

def node(name,x,y,**kw):
    return props(lib.create_material_expression(m,getattr(u,'MaterialExpression'+name),x,y),**kw)

def link(a,b,pin,out=''):
    assert lib.connect_material_expressions(a,out,b,pin),(a,b,pin)
def update_uv(path):
    """Preserve material interfaces, IDs and instance overrides."""
    global m
    m=assets.load_asset(path)
    assert m, path
    old=[]
    for channel in (prop.MP_BASE_COLOR,prop.MP_METALLIC,prop.MP_NORMAL):
        sampler_node=lib.get_material_property_input_node(m,channel)
        assert isinstance(sampler_node,u.MaterialExpressionTextureSample), (path,channel,sampler_node)
        old.append(sampler_node)
    inputs=lib.get_inputs_for_material_expression(m,old[0]) if hasattr(lib,'get_inputs_for_material_expression') else []
    if len(inputs)>0 and inputs[0] is not None:
        assert inputs[0].get_editor_property('desc')=='Rain edge atlas',path
        u.log('LOOK MATERIAL already updated '+path)
        return
    m.modify()
    uv=node('TextureCoordinate',-2030,130)
    ratio=node('Constant2Vector',-2030,360,r=.5,g=1.)
    atlas=node('Multiply',-1640,180,desc='Rain edge atlas')
    link(uv,atlas,'A')
    link(ratio,atlas,'B')
    for sample_node in old:
        sample_node.modify()
        assert any(lib.connect_material_expressions(atlas,'',sample_node,pin)
                   for pin in ('UVs','Coordinates','')),path
    assert assets.save_loaded_asset(m,False)
    u.log('LOOK MATERIAL '+path)

chalk = imported('T_Chalk')
rmc = imported('T_Chalk_RMC','Masks')
normal = imported('T_Chalk_N','Normal')
if '-texturesonly' not in u.SystemLibrary.get_command_line().lower():
    for material in ('M_Yard','M_Paint','M_Water','M_Paving'):
        update_uv(yard+material)
    update_uv('/Game/Kits/ServiceAccess/M_Night')
u.log('LOOK MATERIALS READY')
