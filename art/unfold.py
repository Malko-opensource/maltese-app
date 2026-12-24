"""Give each editable asset a separate, non-overlapping 0–1 paint atlas.
Face animation uses an independent rest-plane vector attribute.
"""
def unwrap(target):
    view=bpy.context.view_layer
    bpy.ops.object.select_all(action='DESELECT')
    for ob in target.children:
        ob.select_set(True)
    view.objects.active=target.children[0]
    bpy.ops.object.mode_set(mode='EDIT')
    try:
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=math.radians(61),island_margin=.008,
              margin_method='SCALED',rotate_method='AXIS_ALIGNED',area_weight=.391,correct_aspect=True)
        bpy.ops.uv.select_all(action='SELECT')
        bpy.ops.uv.pack_islands(rotate=True,margin=.0038,margin_method='ADD',shape_method='CONVEX')
    finally:
        bpy.ops.object.mode_set(mode='OBJECT')
    for ob in target.children:
        mesh=ob.data
        assert mesh.uv_layers.active,ob.name
        mesh.uv_layers.active.name='Paint'
        ob.select_set(False)
for target in rigs:unwrap(target)

