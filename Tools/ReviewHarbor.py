"""Blender inspection of the game's JIH1 meshes. Neutral set, no Unreal dependencies."""
import bpy
import math
import struct
from pathlib import Path
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.use_denoising = False
scene.cycles.samples = 48
scene.cycles.max_bounces = 2
scene.render.resolution_x, scene.render.resolution_y = 1440, 810
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'JPEG'
scene.render.image_settings.quality = 92
scene.render.filepath = str(ROOT / 'Docs' / 'HarborReview.jpg')
scene.world = bpy.data.worlds.new('Sky')
scene.world.color = (.42, .69, .96)
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'

def material(rgb):
    m = bpy.data.materials.new(str(rgb))
    m.diffuse_color = (*rgb, 1)
    return m

def linear(n):
    v = n / 255.
    return v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4

def asset(name, x, y, z=0, yaw=0):
    data = (ROOT/'Content'/'HarborData'/(name+'.jih')).read_bytes()
    magic, count = struct.unpack_from('<4sH', data)
    assert magic == b'JIH1'
    offset = 6
    for _ in range(count):
        r,g,b,n,m = struct.unpack_from('<BBBHI', data, offset)
        offset += 9
        verts = [(v*.001,-u*.001,w*.001) for u,v,w,*_ in
                 struct.iter_unpack('<hhhbbb', data[offset:offset+9*n])]
        offset += 9*n
        faces = [(k,j,i) for i,j,k in struct.iter_unpack('<HHH', data[offset:offset+2*m])]
        offset += 2*m
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(verts, [], faces)
        mesh.materials.append(material(tuple(map(linear,(r,g,b)))))
        ob = bpy.data.objects.new(name, mesh)
        ob.location = (x,y,z)
        ob.rotation_euler.z = yaw
        scene.collection.objects.link(ob)
    assert offset == len(data)

# Inspection lineup at promenade spacing. Beacon moved beside the quay for comparison.
for i,name in enumerate(['Casa01','Casa00','Casa03','Casa01','Campanile','Casa03']):
    a = (i-2)*.061
    asset(name,145.4*math.sin(a),145.4*(1-math.cos(a)),0,a)
asset('Beacon',48,0,-1.4)
def block(x,y,z,w,d,h,color):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x,y,z))
    ob = bpy.context.object
    ob.dimensions = (w,d,h)
    ob.data.materials.append(material(color))
block(0,0,-3.25,61,30,6.5,(.69,.51,.37))
block(0,0,-3.35,2000,2000,.1,(.02,.42,.51))
bpy.ops.object.light_add(type='SUN',rotation=(math.radians(50),math.radians(-32),0))
sun = bpy.context.object.data
sun.energy = 6
sun.color = (1,.80,.59)
sun.angle = .075
bpy.ops.object.camera_add(location=(-10,-32,4.5))
cam = bpy.context.object
cam.rotation_euler = (Vector((7,0,7.4))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.lens = 22
scene.camera = cam
bpy.ops.render.render(write_still=True)
