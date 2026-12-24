# -*- coding: utf-8 -*-
"""
Print material of every printed part (builder 2026-12-24: prints in PLA; the parts were sized for PETG until then).
Typical datasheet values for solid PLA; the strain limits are estimates for springs and snaps printed with their
bending along the layers.
"""
NAME = 'PLA'
E = 3500.0            # MPa [datasheet] typical
RHO = 1.24            # g/cm3 [datasheet] typical, solid (with infill less: weigh it)
STRAIN_SNAP = 0.015   # [est] root strain of a spring or snap that works again and again (PLA is brittler than PETG, 2 %)
STRAIN_ONCE = 0.02    # [est] root strain of a part pushed on once or rarely (PETG was 3 %)
