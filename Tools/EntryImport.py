"""Staff entrance surfaces and rain. Keep the reference gate materials intact."""
import unreal as u

lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
for key,tint,roughness in [('M_Cable',(.74,.318,.029),.49),
                           ('M_Trim',(.064,.061,.053),.54),
                           ('M_Display',(.003,.005,.006),.26),
                           ('M_Paper',(.56,.51,.36),.86),
                           ('M_Binder',(.205,.039,.017),.73)]:
    name='/Game/Kits/Entry/'+key
    if assets.does_asset_exist(name):
        assert isinstance(assets.load_asset(name),u.Material)
        continue
    m=u.AssetToolsHelpers.get_asset_tools().create_asset(key,'/Game/Kits/Entry',u.Material,u.MaterialFactoryNew())
    assert m
    colour=lib.create_material_expression(m,u.MaterialExpressionConstant3Vector,-300,-160)
    colour.set_editor_property('constant',u.LinearColor(*tint,1))
    rubber=lib.create_material_expression(m,u.MaterialExpressionConstant,-300,24)
    rubber.set_editor_property('r',roughness)
    assert lib.connect_material_property(colour,'',u.MaterialProperty.MP_BASE_COLOR)
    assert lib.connect_material_property(rubber,'',u.MaterialProperty.MP_ROUGHNESS)
    lib.set_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    assert assets.save_loaded_asset(m,False)
    assert isinstance(assets.load_asset(name),u.Material)

# Map one worn enamel panel to the fuse cabinet. Keep the four-plate floor
# pattern and the borders of adjacent atlas cells off the hinged door.
enamel='/Game/Kits/Entry/M_Switchgear'
if not assets.does_asset_exist(enamel):
    m=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Switchgear','/Game/Kits/Entry',u.Material,u.MaterialFactoryNew())
    assert m
    lib.set_base_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,True)
    uv=lib.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-1050,0)
    uv.set_editor_properties(dict(u_tiling=120/512,v_tiling=160/512))
    origin=lib.create_material_expression(m,u.MaterialExpressionConstant2Vector,-1050,165)
    origin.set_editor_properties(dict(r=260/512,g=348/512))
    offset=lib.create_material_expression(m,u.MaterialExpressionAdd,-810,0)
    assert lib.connect_material_expressions(uv,'',offset,'A')
    assert lib.connect_material_expressions(origin,'',offset,'B')
    mp,st=u.MaterialProperty,u.MaterialSamplerType
    for suffix,sampler,pin,y in [('',st.SAMPLERTYPE_COLOR,mp.MP_BASE_COLOR,-235),
                                 ('_N',st.SAMPLERTYPE_NORMAL,mp.MP_NORMAL,80)]:
        tex=assets.load_asset('/Game/Kits/Dispatch/T_Wall'+suffix)
        assert tex and tex.blueprint_get_size_x()==512 and tex.blueprint_get_size_y()==512
        sample=lib.create_material_expression(m,u.MaterialExpressionTextureSample,-510,y)
        sample.set_editor_properties(dict(texture=tex,sampler_type=sampler))
        assert any(lib.connect_material_expressions(offset,'',sample,target) for target in ('UVs','Coordinates',''))
        assert lib.connect_material_property(sample,'RGB',pin)
    rough=lib.create_material_expression(m,u.MaterialExpressionConstant,-270,330)
    rough.set_editor_property('r',.57)
    assert lib.connect_material_property(rough,'',mp.MP_ROUGHNESS)
    assert assets.save_loaded_asset(m,False)
for pin in [u.MaterialProperty.MP_BASE_COLOR,u.MaterialProperty.MP_NORMAL,u.MaterialProperty.MP_ROUGHNESS]:
    assert lib.get_material_property_input_node(assets.load_asset(enamel),pin)
rain='/Game/Kits/Entry/M_Rain'
if not assets.does_asset_exist(rain):
    m=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Rain','/Game/Kits/Entry',u.Material,u.MaterialFactoryNew())
    assert m
    m.set_editor_properties(dict(blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True,
        translucency_lighting_mode=u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL))
    for prop,rgb,y in [(u.MaterialProperty.MP_BASE_COLOR,(.46,.63,.78),-245),
                       (u.MaterialProperty.MP_EMISSIVE_COLOR,(.025,.037,.048),-70)]:
        tint=lib.create_material_expression(m,u.MaterialExpressionConstant3Vector,-355,y)
        tint.set_editor_property('constant',u.LinearColor(*rgb,1))
        assert lib.connect_material_property(tint,'',prop)
    depth=lib.create_material_expression(m,u.MaterialExpressionPixelDepth,-820,100)
    pin=u.CustomInput()
    pin.set_editor_property('input_name','ViewDepth')
    fade=lib.create_material_expression(m,u.MaterialExpressionCustom,-355,100)
    fade.set_editor_properties(dict(description='Suppress near-camera rain streaks',inputs=[pin],
        output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
        code='return 0.39 * smoothstep(145.0, 315.0, ViewDepth) * (1.0 - smoothstep(1600.0, 2800.0, ViewDepth));'))
    assert lib.connect_material_expressions(depth,'',fade,'ViewDepth')
    assert lib.connect_material_property(fade,'',u.MaterialProperty.MP_OPACITY)
    assert assets.save_loaded_asset(m,False)
assert lib.get_material_property_input_node(assets.load_asset(rain),u.MaterialProperty.MP_OPACITY)
u.log('OPENING CABLE PASSED')
