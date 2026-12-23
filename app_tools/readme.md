The app's packaging (used by `tools/dev/wsl_build_v15.sh`): `pack_app.py` adds the headers the
installer expects to the linked code, `make_segments.py` cuts the result into the `AppIns*`
appvars that the INST program (`INST.8xp`, see `INST.md`) joins into an app.
