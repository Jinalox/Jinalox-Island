"""Render the C++ inspection export from CoastalArtTest. Run from the repo root."""
import bpy
import math
import sys
from pathlib import Path
from mathutils import Vector, Euler

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 32
scene.cycles.use_denoising = False
scene.cycles.max_bounces = 3
scene.render.resolution_x, scene.render.resolution_y = 1440, 810
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'JPEG'
scene.render.image_settings.quality = 94
scene.render.filepath = str(Path(__file__).resolve().parents[1] / 'Docs' / 'FleetReview.jpg')
scene.world = bpy.data.worlds.new('Sky')
scene.world.use_nodes = True
nodes = scene.world.node_tree.nodes
link = scene.world.node_tree.links.new
sky = nodes.new('ShaderNodeTexSky')
sky.sky_type = 'NISHITA'
sky.sun_elevation = math.radians(12)
sky.sun_rotation = math.radians(40)
sky.sun_disc = False
link(sky.outputs[0], nodes.get('Background').inputs[0])
nodes.get('Background').inputs[1].default_value = .26
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'

def linear(n):
    s = n / 255.
    return s/12.92 if s <= .04045 else ((s+.055)/1.055)**2.4

with open(sys.argv[sys.argv.index('--')+1]) as source:
    def mesh(name, boat=False):
        vertices, faces, colors = [], [], []
        palette = {}
        for i in range(int(source.readline())):
            rgb, *coords = source.readline().split()
            colors.append(palette.setdefault(int(rgb), len(palette)))
            v = list(map(float, coords))
            for j in (0,3,6):
                vertices.append((v[j+1],v[j],v[j+2]))
            faces.append((3*i+2,3*i+1,3*i))
        data = bpy.data.meshes.new(name)
        data.from_pydata(vertices, [], faces)
        for rgb in palette:
            m = bpy.data.materials.new(hex(rgb))
            m.diffuse_color = (*[linear((rgb>>s)&255) for s in (16,8,0)],1.)
            data.materials.append(m)
        for face,index in zip(data.polygons,colors):
            face.material_index = index
        ob = bpy.data.objects.new(name,data)
        scene.collection.objects.link(ob)
        if boat:
            x,y,z,yaw,pitch,roll = map(float,source.readline().split())
            ob.location = (y,x,z)
            ob.rotation_euler = Euler(tuple(map(math.radians, (pitch,roll,-yaw))), 'YXZ')
    mesh('Water')
    mesh('Glints')
    while source.tell()<Path(source.name).stat().st_size:
        mesh('Cutter',True)

bpy.ops.object.light_add(type='SUN',rotation=(math.radians(57),math.radians(-36),0))
sun = bpy.context.object.data
sun.energy = 6.
sun.color = (1,.78,.53)
sun.angle = .07
bpy.ops.object.camera_add(location=(-2,163.5,5.4))
cam = bpy.context.object
cam.rotation_euler = (Vector((16,181,3.1))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.lens = 29
scene.camera = cam
bpy.ops.render.render(write_still=True)
