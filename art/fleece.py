"""Short-pile, tapered curve groom. Built after the clean desktop export.
The face mask is a float attribute in bind space and follows the armature.
"""
def groom_group(name,base,length,density):
    hair=bpy.data.materials.new('MAT_Fibre_'+name)
    if not hair.node_tree:hair.use_nodes=True
    hair.diffuse_color=base.diffuse_color
    bs=next(n for n in hair.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    bs.inputs['Base Color'].default_value=base.diffuse_color
    bs.inputs['Roughness'].default_value=.8
    bs.inputs['Sheen Weight'].default_value=.31
    # A small amount of transmission keeps dense roots soft.
    bs.inputs['Transmission Weight'].default_value=.14
    group=bpy.data.node_groups.new('GN_Fleece_'+name,'GeometryNodeTree')
    for d in ['INPUT','OUTPUT']:
        group.interface.new_socket(name='Geometry',in_out=d,socket_type='NodeSocketGeometry')
    def node(kind,x,y):
        n=group.nodes.new(kind);n.location=(x,y)
        return n
    def wire(a,ai,b,bi):group.links.new(a.outputs[ai],b.inputs[bi])
    source=node('NodeGroupInput',-1030,160)
    output=node('NodeGroupOutput',700,160)
    mask=node('GeometryNodeInputNamedAttribute',-1020,-46)
    mask.data_type='FLOAT'
    mask.inputs[0].default_value='Fleece'
    multiply=node('ShaderNodeMath',-808,-32)
    multiply.operation='MULTIPLY'
    multiply.inputs[1].default_value=density
    wire(mask,0,multiply,0)
    scatter=node('GeometryNodeDistributePointsOnFaces',-374,70)
    wire(source,0,scatter,'Mesh')
    wire(multiply,0,scatter,'Density')
    line=node('GeometryNodeCurvePrimitiveLine',-835,-394)
    line.inputs['Start'].default_value=(0,0,-.001)
    line.inputs['End'].default_value=(length*.285,length*.162,length)
    taper=node('GeometryNodeSetCurveRadius',-349,-408)
    wire(line,0,taper,0)
    u=node('GeometryNodeSplineParameter',-857,-643)
    width=node('ShaderNodeMath',-613,-560)
    width.operation='MULTIPLY_ADD'
    width.inputs[1].default_value=-.00127
    width.inputs[2].default_value=.00142
    wire(u,0,width,0);wire(width,0,taper,'Radius')
    profile=node('GeometryNodeCurvePrimitiveCircle',-326,-653)
    profile.inputs['Resolution'].default_value=3
    profile.inputs['Radius'].default_value=1.
    blade=node('GeometryNodeCurveToMesh',-114,-601)
    wire(taper,0,blade,'Curve');wire(profile,0,blade,'Profile Curve')
    if 'Scale' in blade.inputs:wire(width,0,blade,'Scale')
    blade.inputs['Fill Caps'].default_value=True
    tint=node('GeometryNodeSetMaterial',86,-442)
    tint.inputs['Material'].default_value=hair
    wire(blade,0,tint,0)
    inst=node('GeometryNodeInstanceOnPoints',162,58)
    wire(scatter,'Rotation',inst,'Rotation');wire(scatter,0,inst,'Points')
    wire(tint,0,inst,'Instance')
    noise=node('FunctionNodeRandomValue',-75,-42)
    noise.data_type='FLOAT_VECTOR'
    noise.inputs[0].default_value=(.70,.69,.42)
    noise.inputs[1].default_value=(1.22,1.27,1.21)
    wire(noise,0,inst,'Scale')
    realize=node('GeometryNodeRealizeInstances',359,22)
    wire(inst,0,realize,0)
    join=node('GeometryNodeJoinGeometry',553,149)
    wire(source,0,join,0);wire(realize,0,join,0);wire(join,0,output,0)
    return group

grooms={}
for j,rig in enumerate(rigs[:2]+rigs[13:15]):
    i=j%2
    for ob in rig.children:
        mat=ob.data.materials[0]
        if mat['fabric'] not in [1,2,8,9]:continue
        if 'Piping' in ob.name or 'Confetti' in ob.name:continue
        if mat['fabric'] in (8,9):mat=vanilla if i else ivory
        if mat.name not in grooms:
            grooms[mat.name]=groom_group(mat.name[4:],mat,.019 if i else .026,9600 if i else 13750)
        mesh=ob.data
        attr=mesh.attributes.new('Fleece','FLOAT','POINT')
        for v in mesh.vertices:
            x,y,z=v.co
            a=1.
            if j>=2:x,y,z=head_bind.inverted()@v.co
            if 'Cheeks' in ob.name and y<-.903:
                a=cubic((sqrt((x/.46)**2+((z-1.24)/.327)**2)-.798)*2.93)
            attr.data[v.index].value=a
        mod=ob.modifiers.new('Fleece • render only','NODES')
        mod.node_group=grooms[mat.name]
        mod.show_viewport=False

