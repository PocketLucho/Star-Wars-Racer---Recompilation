#!/usr/bin/env python3
"""emu/shaders/*.vert, *.frag (Vulkan GLSL) -> emu/shaders/gl_shaders.h (the same shaders for OpenGL 4.3)."""
import os, re
d = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'emu', 'shaders')
out = ['/* made by tools/gl_shaders.py from the Vulkan shaders next to it - do not edit */']
for f in ('hikaru.vert', 'overlay.vert', 'hikaru.frag', 'overlay.frag', 'kept.frag'):
    s = open(os.path.join(d, f), encoding='utf-8').read()
    s = s.replace('#version 450', '#version 430 core').replace('set = 0, ', '').replace('gl_VertexIndex', 'gl_VertexID')
    m = re.search(r'layout\(push_constant\) uniform PC \{(.*?)\} pc;', s)
    if m:
        s = s.replace(m.group(0), ' '.join('uniform %s;' % re.sub(r'(\w+)$', r'pc_\1', x.strip()) for x in m.group(1).split(';') if x.strip()))
        s = s.replace('pc.', 'pc_')
    if f == 'hikaru.vert': s = s.replace('out vec4 v_color', 'out vec4 v_color')
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    out.append('static const char gl_%s[] =' % f.replace('.', '_'))
    out += ['    "%s\\n"' % l.rstrip().replace('\\', '\\\\').replace('"', '\\"') for l in s.split('\n') if l.strip()]
    out[-1] += ';'
open(os.path.join(d, 'gl_shaders.h'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
