# Run with Blender 4.x: blender --background --python create_apex_vehicle.py
# Creates an original low-poly formula-style car with animated wheels and suspension,
# saves a .blend scene, and exports an animated glTF 2.0 asset.
import bpy, math
from mathutils import Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
for block in bpy.data.materials:
    if block.users == 0: bpy.data.materials.remove(block)

def mat(name, color, metallic=0.0, roughness=0.35):
    m=bpy.data.materials.new(name); m.diffuse_color=(*color,1)
    m.use_nodes=True
    bs=m.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Base Color"].default_value=(*color,1)
    bs.inputs["Metallic"].default_value=metallic
    bs.inputs["Roughness"].default_value=roughness
    return m

cyan=mat("Apex electric cyan", (0.015,0.48,0.72), .65)
dark=mat("Carbon graphite", (.018,.025,.04), .35)
rubber=mat("Racing rubber", (.008,.009,.012), 0)
glass=mat("Cockpit glass", (.015,.09,.14), .55, .16)
white=mat("Ceramic highlights", (.8,.9,1), .25)

def cube(name, loc, scale, material, bevel=0.08):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o=bpy.context.object; o.name=name; o.dimensions=scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    o.data.materials.append(material)
    if bevel:
        mod=o.modifiers.new("Soft machined edges","BEVEL"); mod.width=bevel; mod.segments=3
        o.modifiers.new("Weighted corner normals","WEIGHTED_NORMAL")
    return o

def wheel(name, x, y):
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=.43, depth=.24,
        location=(x,y,.47), rotation=(math.pi/2,0,0))
    o=bpy.context.object; o.name=name; o.data.materials.append(rubber)
    o.modifiers.new("Wheel normals","WEIGHTED_NORMAL")
    o.rotation_mode='XYZ'
    for frame, angle in ((1,0),(25,-math.tau),(49,-math.tau*2)):
        o.rotation_euler[1]=angle; o.keyframe_insert("rotation_euler",frame=frame)
    return o

# Long axis is X. Four animated wheels and layered open-wheel bodywork.
body=cube("Apex monocoque",(0,0,.72),(3.5,1.15,.42),cyan,.22)
nose=cube("Front nose",(2.05,0,.67),(1.25,.48,.25),white,.12)
floor=cube("Carbon floor",(0,0,.42),(3.9,1.45,.12),dark,.04)
cockpit=cube("Cockpit tub",(-.15,0,1.02),(1.0,.68,.36),dark,.18)
canopy=cube("Tinted cockpit",( -.12,0,1.22),(.62,.55,.28),glass,.12)
rearwing=cube("Rear wing",(-2.05,0,1.35),(.18,1.8,.12),cyan,.03)
frontwing=cube("Front wing",(2.65,0,.47),(.16,1.9,.10),dark,.03)
for x in (-1.55,1.65):
    for y in (-.82,.82):
        wheel(("Rear" if x<0 else "Front")+(" left" if y<0 else " right")+" wheel",x,y)
# Accent stripes and side pods.
for y in (-.57,.57):
    cube("Side pod",(-.1,y,.62),(1.6,.28,.3),dark,.08)
    cube("Cyan side stripe",(.1,y*1.18,.77),(1.0,.035,.045),white,.01)

# Body suspension bob and gentle steering yaw animation.
body.rotation_mode='XYZ'
for frame,z,yaw in ((1,.72,0),(13,.76,.025),(25,.72,0),(37,.68,-.025),(49,.72,0)):
    body.location.z=z; body.rotation_euler.z=yaw
    body.keyframe_insert("location",frame=frame)
    body.keyframe_insert("rotation_euler",frame=frame)
scene=bpy.context.scene
scene.frame_start=1; scene.frame_end=49; scene.render.fps=24
for action in bpy.data.actions:
    for fc in action.fcurves:
        for key in fc.keyframe_points:
            key.interpolation='BEZIER'

# Presentation stage, camera and soft studio lights.
cube("Display plinth",(0,0,.08),(7.0,3.2,.12),dark,.12)
bpy.ops.object.camera_add(location=(6.6,-8.2,5.0))
camera=bpy.context.object; camera.name="Apex hero camera"
direction=Vector((0,0,.65))-camera.location
camera.rotation_euler=direction.to_track_quat('-Z','Y').to_euler()
camera.data.lens=52; scene.camera=camera
for loc, power, size in (((2,-4,6),1500,5),((-4,2,5),1100,4),((0,4,3),900,3)):
    bpy.ops.object.light_add(type='AREA', location=loc)
    light=bpy.context.object; light.data.energy=power; light.data.shape='DISK'; light.data.size=size
    light.rotation_euler=(Vector((0,0,.5))-light.location).to_track_quat('-Z','Y').to_euler()
scene.render.engine='BLENDER_EEVEE_NEXT'
scene.world.color=(.025,.035,.055)
scene.render.resolution_x=1280; scene.render.resolution_y=720; scene.render.resolution_percentage=100
scene.frame_set(1)

# Select only the car mesh objects for glTF export; camera/lights/plinth remain in .blend.
car_meshes=[o for o in scene.objects if o.type=='MESH' and o.name!="Display plinth"]
bpy.ops.object.select_all(action='DESELECT')
for o in car_meshes: o.select_set(True)
bpy.context.view_layer.objects.active=body
bpy.ops.wm.save_as_mainfile(filepath="//ApexVelocity_AnimatedCar.blend")
bpy.ops.export_scene.gltf(filepath="//ApexVelocity_AnimatedCar.glb", export_format='GLB',
    use_selection=True, export_animations=True, export_frame_range=True)
print("Created ApexVelocity_AnimatedCar.blend and ApexVelocity_AnimatedCar.glb")
