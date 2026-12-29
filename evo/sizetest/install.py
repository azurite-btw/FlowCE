#!/usr/bin/env python3
"""install.py <rEVOluTIon folder> <app.evapp>: rEVOluTIon's own installer for one app, with its 2 MB check at 3 MB and a look at the
free archive space first (it has none for a single app)."""
import sys
from pathlib import Path
S = Path(sys.argv[1]).resolve(); sys.path[:0] = [str(S / 'installer'), str(S / 'evoker/tools')]
import evimg, install as I
evimg.IMAGE_MAX = 0x300000
real = I.install_app
def install_app(app, title, desc, icon, name, ui):
    path = Path(app); I.check_space({I._app_file_name(name, path): path.stat().st_size}, I._archive_files()); real(app, title, desc, icon, name, ui)
I.install_app = install_app
sys.exit(I.main(['--app', sys.argv[2]]))
