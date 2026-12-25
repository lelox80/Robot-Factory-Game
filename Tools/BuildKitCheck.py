"""Make a local test fixture for shared pickups. Never overwrite an existing level."""

import unreal as u

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level("/Game/Workshop")
meshes = {}
for a in actors.get_all_level_actors():
    for t in a.tags:
        if str(t) in ["QC_Aim", "QC_Hint", "QC_Menu", "QC_Throw0", "QC_Aid0"]:
            c = a.static_mesh_component
            meshes[str(t)[3:]] = (c.static_mesh.get_path_name(), c.get_material(0).get_path_name())
assert len(meshes) == 5, str(meshes)
path = "/Game/Developers/KitCheck04"
assert not u.EditorAssetLibrary.does_asset_exist(path)
assert levels.new_level(path, False)
V = u.Vector
actors.spawn_actor_from_class(u.PlayerStart, V(0, 0, 100))
floor = actors.spawn_actor_from_class(u.StaticMeshActor, V(0, 0, -50))
floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube"))
floor.set_actor_scale3d(V(10, 10, 1))
floor.static_mesh_component.set_collision_profile_name("BlockAll")
for name, (mesh, mat) in meshes.items():
    p = {"Throw0": V(135, 0, 105), "Aid0": V(0, 135, 105)}.get(name, V(0, 0, 0))
    a = actors.spawn_actor_from_class(u.StaticMeshActor, p)
    a.set_editor_property("tags", [u.Name("Kit_" + name)])
    c = a.static_mesh_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(u.load_asset(mesh))
    c.set_material(0, u.load_asset(mat))
    c.set_collision_profile_name("NoCollision")
assert levels.save_current_level()
u.log("kit validation level saved")
