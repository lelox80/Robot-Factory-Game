"""Update the isolated UV placement trial and the independent review row."""
from pathlib import Path
import runpy
import unreal as u
cmd=u.SystemLibrary.get_command_line().lower()
assert all(x in cmd for x in ('-texturesonly','-changeduv','-testseries'))
for n in ('LookMeshImport','WeatheredBench'):
    runpy.run_path(str(Path(__file__).with_name(n+'.py')))
u.log('UV MIX READY')
