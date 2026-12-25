"""Install the level editor tools without starting Slate in game or commandlet sessions."""

import unreal

if unreal.is_editor() and "-run=" not in unreal.SystemLibrary.get_command_line().lower():
    import factory_builder

    factory_builder.register_menu()
    if unreal.SystemLibrary.parse_param(unreal.SystemLibrary.get_command_line(), "FactoryBuilder"):
        factory_builder.frame_on_startup()
