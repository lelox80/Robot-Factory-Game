"""Rebuild the lit Workshop instrument paint in a UE Python commandlet."""
from pathlib import Path
import unreal as u

# Coarse paint loss follows the edge of a stamping. Colour variation stays in UV
# space so the grain travels with a moving pointer or door. Only the tube emits.
PAINT = """
float2 tile = floor(UV * float2(164,128));
float fine = frac(52.982 * frac(dot(tile, float2(.06711,.005837))));
float old = frac(52.982 * frac(dot(floor(tile/4), float2(.0731,.0093))));
float2 d = min(UV,1.-UV);
float edge = 1.-smoothstep(.0,.042,min(d.x,d.y));
float3 color = Ink.rgb * Tint.rgb * (.84 + .14*fine + .07*old);
float loss = edge*step(.91,old*.4+fine*.74);
float3 coat = lerp(color*(1.-.41*edge),float3(.142,.095,.058),loss*.83);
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
    paint = custom(PAINT, "Stamped enamel", -310, -330,
                   dict(UV=uv, Ink=ink, Tint=vector("Color", -535, 1.), Tube=mask))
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
