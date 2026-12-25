"""Refresh the kit and run the independent editor placement check."""
from pathlib import Path
import runpy
for tool in ('PanelVariations','WeatheredBench'):
    runpy.run_path(str(Path(__file__).with_name(tool+'.py')))
