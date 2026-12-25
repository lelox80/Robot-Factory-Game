"""Lit factory dust. Build with -dx11 -AllowCommandletRendering, then call place_zones from the map writer."""
from pathlib import Path

import unreal as u

FOLDER = '/Game/Kits/NightFX'
MATERIAL = 'Dust_Lit'
TAG = 'NightDust'


def build_material():
    root = Path(__file__).resolve().parents[1]
    assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
    assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == root
    assets = u.EditorAssetLibrary
    lib = u.MaterialEditingLibrary
    asset = FOLDER + '/' + MATERIAL
    if assets.does_asset_exist(asset):
        mat = assets.load_asset(asset)
        lib.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
            MATERIAL, FOLDER, u.Material, u.MaterialFactoryNew())
    assert mat
    mat.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property('translucency_lighting_mode',
                            u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    mat.set_editor_property('max_world_position_offset_displacement', 15.0)
    usage = u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
    lib.set_base_material_usage(mat, usage, True)

    def node(cls, x, y, **props):
        result = lib.create_material_expression(mat, cls, x, y)
        for key, value in props.items():
            result.set_editor_property(key, value)
        return result

    def connect(src, pin):
        assert lib.connect_material_property(src, '', pin), pin

    def hlsl(y, caption, code, output, **inputs):
        pins = []
        for name in inputs:
            pin = u.CustomInput()
            pin.set_editor_property('input_name', name)
            pins.append(pin)
        result = node(u.MaterialExpressionCustom, -440, y, description=caption, inputs=pins,
                      code=code, output_type=output)
        for name, source in inputs.items():
            assert lib.connect_material_expressions(source, '', result, name), name
        return result

    # Receive local lights from the engine's translucency lighting volume. No emissive contribution.
    connect(node(u.MaterialExpressionConstant3Vector, -440, -240,
                 constant=u.LinearColor(.82, .78, .68, 1)), u.MaterialProperty.MP_BASE_COLOR)
    connect(hlsl(10, 'Fade close flakes and distant specks',
                 'return 0.48 * smoothstep(40.0, 115.0, Zcm) * (1.0 - smoothstep(600.0, 900.0, Zcm));',
                 u.CustomMaterialOutputType.CMOT_FLOAT1,
                 Zcm=node(u.MaterialExpressionPixelDepth, -820, 10)), u.MaterialProperty.MP_OPACITY)
    connect(hlsl(290, 'Bounded drift in centimetres', """
float p = 6.2831853 * Grain;
float t = Seconds * (0.50 + 0.46 * Grain);
return float3(7.0*sin(t + p), 5.0*sin(0.69*t + 8.0*p), 10.0*sin(0.51*t + 3.0*p));""",
                 u.CustomMaterialOutputType.CMOT_FLOAT3,
                 Seconds=node(u.MaterialExpressionTime, -820, 260),
                 Grain=node(u.MaterialExpressionPerInstanceRandom, -820, 420)),
            u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    if '-nullrhi' not in u.SystemLibrary.get_command_line().lower():
        errors = lib.recompile_material(mat)
        assert not errors, errors
    assert lib.has_material_usage(mat, usage)
    assert assets.save_loaded_asset(mat, False)
    u.log('DUST MATERIAL READY ' + asset)


def place_zones():
    # The hidden unit cube defines each local volume. Its material slot also pins the kit for cooking.
    editor = u.get_editor_subsystem(u.EditorActorSubsystem)
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert world.get_path_name().startswith('/Game/THALOS.')
    cube = u.EditorAssetLibrary.load_asset('/Engine/BasicShapes/Cube')
    mat = u.EditorAssetLibrary.load_asset(FOLDER + '/' + MATERIAL)
    assert cube and mat
    old = {a.get_actor_label(): a for a in editor.get_all_level_actors()
           if a.actor_has_tag(u.Name(TAG))}
    zones = [
        # Stable label, center in centimetres, full dimensions in metres.
        ('Staff', (2640, 0, 151), (9.1, 3.0, 2.45)),
        ('Break', (2510, -527, 161), (6.2, 6.5, 2.2)),
        ('Tables', (2640, 535, 171), (7.5, 6.6, 2.0)),
        ('Gantry', (3275, -1940, 872), (9.6, 1.7, 2.1)),
        ('Press', (4150, -2020, -284), (7.0, 4.7, 3.8)),
        ('Aisle', (4280, -2550, -354), (7.0, 5.7, 3.8)),
    ]
    for label, center, size in zones:
        name = TAG + '_' + label
        actor = old.pop(name, None)
        if not actor:
            actor = editor.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*center))
        actor.modify()
        actor.set_actor_label(name)
        actor.set_folder_path('Entrance/Atmosphere/Dust')
        actor.set_editor_property('tags', [u.Name(TAG)])
        actor.set_editor_property('is_spatially_loaded', False)
        actor.set_actor_location_and_rotation(u.Vector(*center), u.Rotator(), False, True)
        actor.set_actor_scale3d(u.Vector(*size))
        mesh = actor.static_mesh_component
        mesh.modify()
        mesh.set_static_mesh(cube)
        mesh.set_material(0, mat)
        mesh.set_cast_shadow(False)
        mesh.set_collision_profile_name('NoCollision')
        mesh.set_visibility(False)
    assert not old, 'Review obsolete dust volumes before saving'
    u.log('DUST ZONES READY ' + str(len(zones)))


if __name__ == '__main__':
    build_material()
