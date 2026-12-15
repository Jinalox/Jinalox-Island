"""Run with Blender 4.3.2: blender -b --python-exit-code 1 -P Tools/BakeHarbor.py"""
from pathlib import Path
from struct import pack
from collections import defaultdict
from mathutils import Vector
import bpy
import hashlib
import json
import math

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Content' / 'HarborData'
OUT.mkdir(parents=True, exist_ok=True)
# Ground centre of the masonry, independent of foliage, roof and rocks.
ORIGINS = {'Casa00': (-7, 6.86, 0), 'Casa01': (0, 6.76, 0),
           'Casa03': (14, 6.76, 0), 'Campanile': (24.4, 3.9, 0),
           'Beacon': (39, -52, 0)}
def color(x):
    return max(0,min(255, round(255*(12.92*x if x<0.0031308 else 1.055*x**(1/2.4)-0.055))))
def position(v):
    # Blender facade points -Y. In game, +X points toward the water.
    return (-v.y, v.x, v.z)
def bake(name, pivot):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    path=ROOT / 'Art' / (name+'.fbx')
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj, = [o for o in bpy.context.scene.objects if o.type=='MESH']
    mesh=obj.data
    mesh.transform(obj.matrix_world)
    mesh.update()
    mesh.calc_loop_triangles()
    chunks=defaultdict(lambda: ({}, []))
    extent=[position(v.co-Vector(pivot)) for v in mesh.vertices]
    bounds=[[round(op(a),3) for a in zip(*extent)] for op in (min,max)]
    assert 7 < bounds[1][2] <= 24 and bounds[0][0]<0<bounds[1][0]
    panes=[]
    for tri in mesh.loop_triangles:
        idx, faces=chunks[tri.material_index]
        face=[]
        for li in tri.loops:
            loop=mesh.loops[li]
            pos=extent[loop.vertex_index]
            if mesh.materials[tri.material_index].name=='Pane': panes.append(pos[0])
            xyz=tuple(round(a*1000) for a in pos)
            normal=tuple(round(a*127) for a in position(mesh.corner_normals[li].vector))
            face.append(pack('<hhhbbb',*xyz,*normal))
        # Filter tiny faces collapsed by millimetre quantisation.
        if len(set(v[:6] for v in face))<3:continue
        faces.extend(idx.setdefault(v,len(idx)) for v in reversed(face))
    if name.startswith('Casa'): assert min(panes)>2.3
    buf=bytearray(b'JIH1'+pack('<H',len(chunks)))
    total=0
    for i,(idx,faces) in sorted(chunks.items()):
        mat=mesh.materials[i]
        rgb=tuple(map(color,mat.diffuse_color[:3]))
        assert 0<len(idx)<65536 and faces
        buf.extend(pack('<BBBHI',*rgb,len(idx),len(faces)))
        buf.extend(b''.join(idx))
        buf.extend(pack('<%dH'%len(faces),*faces))
        total+=len(faces)//3
    (OUT / (name+'.jih')).write_bytes(buf)
    print(name,bounds,total,len(buf))
    return dict(pivot_m=pivot,local_bounds_m=bounds,triangles=total,
                fbx_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                baked_sha256=hashlib.sha256(buf).hexdigest())
if __name__=='__main__':
    report={k:bake(k,v) for k,v in ORIGINS.items()}
    (ROOT/'Art'/'Harbor.json').write_text(json.dumps(report,indent=2)+'\n')
