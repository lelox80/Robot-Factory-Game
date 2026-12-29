"""Rebuild the lit Workshop instrument paint in a UE Python commandlet."""
from pathlib import Path
import unreal as u

# TerminalAtlas.py quantizes the steel tiles before its Q54 4:4:4 JPEG round trip.
# UVs stay on the same metal stamping as the handle turns. The CRT alone emits.
PAINT = """
float2 sheet = (floor(saturate(UV)*61.99)+1.5)/256.;
float3 enamel = Texture2DSampleLevel(Atlas,AtlasSampler,sheet,0).rgb;
float3 wear = clamp(enamel / float3(.236,.22,.144),.12,1.52);
float3 dye = Ink.rgb*Tint.rgb;
float value = dot(dye,float3(.26,.64,.1));
float3 body = lerp(dye, value * float3(1.,.945,.79), .20);
float3 coat = body * lerp(wear,1.,.09);
float chip = saturate((enamel.r-enamel.g-.042)*7.);
coat = lerp(coat, enamel*float3(.74,.58,.46),chip*.72);
// Keep screen-printed ivory legends legible and bypass the video area.
coat = lerp(coat,body*.95,smoothstep(.57,.85,value)*.67);
return max(0.,coat*(1.-Tube));
"""
MASK = """
float2 inside = step(Corner.xy,UV)*step(UV,Limit.xy);
return inside.x * inside.y;
"""


def build():
    root = Path(__file__).resolve().parents[1]
    assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == root / "ProductionContinues"
    lib = u.MaterialEditingLibrary
    assets = u.EditorAssetLibrary
    folder, name = "/Game/Kits/Terminal", "M_BenchEnamel"
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        material = assets.load_asset(path)
        lib.delete_all_material_expressions(material)
    else:
        material = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    material.set_editor_property("used_with_instanced_static_meshes", True)

    def node(cls, x, y, **settings):
        result = lib.create_material_expression(material, cls, x, y)
        for key, value in settings.items():
            result.set_editor_property(key, value)
        return result

    def custom(code, label, x, y, inputs, kind=u.CustomMaterialOutputType.CMOT_FLOAT3):
        ports = []
        for port in inputs:
            pin = u.CustomInput()
            pin.set_editor_property("input_name", port)
            ports.append(pin)
        effect = node(u.MaterialExpressionCustom, x, y, inputs=ports, code=code, description=label, output_type=kind)
        for port, source in inputs.items():
            assert lib.connect_material_expressions(source, "", effect, port), port
        return effect

    def vector(param, y, value):
        return node(u.MaterialExpressionVectorParameter, -1170, y, parameter_name=param,
                    default_value=u.LinearColor(value, value, value, 1.))

    uv = node(u.MaterialExpressionTextureCoordinate, -1170, -250)
    ink = node(u.MaterialExpressionTextureSampleParameter2D, -730, -550, parameter_name="Panel",
               texture=assets.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
    mask = custom(MASK, "Glass cutout", -700, 40,
                  dict(UV=uv, Corner=vector("Corner", -40, 2.), Limit=vector("Limit", 180, -1.)),
                  u.CustomMaterialOutputType.CMOT_FLOAT1)
    atlas = node(u.MaterialExpressionTextureObject, -720, -790,
                 texture=assets.load_asset("/Game/Kits/Terminal/T_TerminalCase"))
    paint = custom(PAINT, "JPEG steel / terminal tile 0", -310, -330,
                   dict(UV=uv, Ink=ink, Tint=vector("Color", -535, 1.), Tube=mask, Atlas=atlas))
    beam = custom("return Ink.rgb * Tube;", "Phosphor", -310, 170, dict(Ink=ink, Tube=mask))
    assert lib.connect_material_property(paint, "", u.MaterialProperty.MP_BASE_COLOR)
    assert lib.connect_material_property(beam, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    for y, value, pin in [(0, .66, u.MaterialProperty.MP_ROUGHNESS), (340, .11, u.MaterialProperty.MP_METALLIC)]:
        assert lib.connect_material_property(node(u.MaterialExpressionConstant, -310, y, r=value), "", pin)
    errors = lib.recompile_material(material)
    assert not errors, errors
    assert assets.save_loaded_asset(material, False)
    u.log("BENCH ENAMEL READY " + path)


if __name__ == "__main__":
    build()
