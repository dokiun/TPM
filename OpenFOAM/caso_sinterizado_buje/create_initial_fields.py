#!/usr/bin/env python3
"""Write initial diffusivity and temperature gradients for the VTK series."""
from pathlib import Path

patches = ('topSurface', 'bottomWall', 'innerWall', 'outerWall')
fields = [('DT', '[0 2 -1 0 0 0 0]', '1.0151273885e-05')]
fields += [(name, '[0 -1 0 1 0 0 0]', '0') for name in ('gradTx', 'gradTy', 'gradTz')]
for name, dimensions, value in fields:
    boundary = '\n'.join('    {} {{ type zeroGradient; }}'.format(p) for p in patches)
    Path('0', name).write_text('''FoamFile
{{
    version 2.0;
    format ascii;
    class volScalarField;
    object {name};
}}
dimensions {dimensions};
internalField uniform {value};
boundaryField
{{
{boundary}
}}
'''.format(name=name, dimensions=dimensions, value=value, boundary=boundary))
