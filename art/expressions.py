"""Parametric 2-D ink on the skull. No floating mesh and no bitmap assets.

A named vector stores the bind-pose plane. On the back-facing patches we use a
large negative offset, so no mark ever wraps around the ears. Positions, widths
and shape parameters have the same units as the companion shader in plush.hlsl.
"""
def ink_group():
    group=bpy.data.node_groups.new('Expression • 표정 / Ink on fleece','ShaderNodeTree')
    def control(name,initial,low,high):
        p=group.interface.new_socket(name=name,in_out='INPUT',socket_type='NodeSocketFloat')
        p.default_value=initial;p.min_value=low;p.max_value=high
    group.interface.new_socket(name='UV',in_out='INPUT',socket_type='NodeSocketVector')
    for label in ('Blink','Smile','Happy','Surprise','Blush','Tongue','Drowsy'):
        control(label,.72 if label=='Smile' else 0.,0.,1.)
    control('Gaze',0.,-1.,1.)
    control('Wink',0.,-1.,1.)
    for label in ('Worry','Sulk','Squeeze','Yawn','Lick','Shine'):
        control(label,0.,0.,1.)
    for label in ('Ink','Pink','Heat','Glint'):
        group.interface.new_socket(name=label,in_out='OUTPUT',socket_type='NodeSocketFloat')
    N=group.nodes
    link=group.links.new
    inputs=N.new('NodeGroupInput')
    outputs=N.new('NodeGroupOutput')
    inputs.location=(-440.,0.)
    sep=N.new('ShaderNodeSeparateXYZ')
    sep.location=(-225.,0.)
    link(inputs.outputs['UV'],sep.inputs[0])
    bands={}
    class Field:
        def __init__(self,socket,d=0):
            self.socket=socket
            self.d=d
        def __add__(a,b):return op('ADD',a,b)
        def __radd__(a,b):return a+b
        def __sub__(a,b):return op('SUBTRACT',a,b)
        def __rsub__(a,b):return op('SUBTRACT',b,a)
        def __mul__(a,b):return op('MULTIPLY',a,b)
        def __rmul__(a,b):return a*b
        def __truediv__(a,b):return op('DIVIDE',a,b)
        def __rtruediv__(a,b):return op('DIVIDE',b,a)
        def __abs__(a):return op('ABSOLUTE',a)
    label='Coordinates'
    def op(mode,*values):
        m=N.new('ShaderNodeMath');m.operation=mode
        m.hide=True
        m.label=label
        dep=1+max([v.d if isinstance(v,Field) else 0 for v in values])
        for i,v in enumerate(values):
            if isinstance(v,Field):link(v.socket,m.inputs[i])
            else:m.inputs[i].default_value=float(v)
        m.location=(dep*179,-54*bands.get(dep,0))
        bands[dep]=bands.get(dep,0)+1
        return Field(m.outputs[0],dep)
    def square(q):return q*q
    def high(a,b):return op('MAXIMUM',a,b)
    def low(a,b):return op('MINIMUM',a,b)
    def clip(x,lo=0.,hi=1.):return high(lo,low(x,hi))
    def hypot(x,y):return op('SQRT',x*x+y*y)
    def paint(d):return clip(.5-d*410.)
    def ellipse(x,y,w,h):return paint((hypot(x/w,y/h)-1)*h)
    def knob(k):return Field(inputs.outputs[k])
    B=knob('Blink');S=knob('Smile');H=knob('Happy');O=knob('Surprise')
    X=Field(sep.outputs[0]);y=Field(sep.outputs[1]);x=abs(X)
    label='Eyes • dots to arcs'
    side=op('SIGN',X)
    wink=clip(side*knob('Wink'))
    worry=knob('Worry')*(1-H)
    sulk=knob('Sulk')*(1-H)
    shut=knob('Squeeze')
    yawn=knob('Yawn')
    lick=knob('Lick')
    bright=knob('Shine')*(1-B)*(1-H)*(1-wink)*(1-shut)
    ex=abs(X-.021*knob('Gaze'))-.231
    lid=high(high(B,H),wink)
    ex0=clip(ex,-.053*lid,.053*lid)
    bend=(.023-.052*high(H,wink))*square(ex0/.053)
    eyes=paint(hypot(ex-ex0,y-.075+.009*H+bend)-(.049-.028*lid+.016*bright+.006*worry))
    sleepy=knob('Drowsy')*(1-H)
    eyes=eyes*(1-sleepy)+ellipse(ex,y-.08,.057,.026)*sleepy
    squint=paint(hypot(ex-clip(ex,-.044,.044),y-.081+.26*ex)-.022)
    eyes=eyes*(1-sulk*(1-lid))+squint*sulk*(1-lid)
    squeeze=paint(hypot(ex-.046+1.39*clip(abs(y-.073),0,.061),high(0,abs(y-.073)-.061))-.023)
    eyes=eyes*(1-shut)+squeeze*shut
    bx=clip(ex,-.047,.044)
    brow=paint(hypot(ex-bx,y+.054-.477*bx-.002*side)-.017+.11*(1-worry))
    eyes=high(eyes,brow)
    glint=paint(hypot(ex+.018*side,y-.049)-.018)*bright
    label='Nose and stem'
    nose=ellipse(x,y-.082,.076,.059)
    stem=paint(hypot(x,y-clip(y,.082,.228))-.037)
    label='Stitched double curve'
    end=.206-.026*O-.049*worry-.034*sulk
    h=.017-.016*H+.053*worry+.032*sulk
    slope=(.115+.283*worry+.324*sulk)/hypot(end,h)
    cx=.5*end+h*slope
    cy=.204+.5*h-end*slope
    r=hypot(cx,.204-cy)
    def ly(xx):return cy+op('SQRT',high(0,r*r-square(xx-cx)))
    nx=clip(cx+r*(x-cx)/high(.0001,hypot(x-cx,y-cy)),0,end)
    height=ly(clip(x,0,end))
    w=paint(hypot(x-nx,y-ly(nx))-.039)
    jaw=ellipse(x,y-.25,.107+.046*S,.025+.147*S)*paint(height-y)
    pink=ellipse(x,y-(.281+.044*S+.008*knob('Tongue')),.087,.056)
    center=clip((S-.11)*3.9)
    smile=high(w,jaw*center)
    inside=pink*center*ellipse(x,y-.242,.099,.005+.127*S)*paint(height+.028-y)
    label='Curious O'
    surprised=ellipse(x,y-.312-.011*yawn,.114+.042*yawn,.132+.038*yawn)
    blush=ellipse(x,y-.334-.049*yawn,.064+.027*yawn,.076)
    O=high(O,yawn)
    mouth=smile*(1-O)+surprised*O
    tongue=inside*(1-O)+blush*O
    ty=y-.279+.138*lick
    tx=X-(.076+.079*op('SINE',lick*3.14))
    d=(hypot((tx+.241*ty)/.059,ty/.074)-1)*.059+.134*(1-lick)
    mouth=high(mouth,paint(d))
    tongue=high(tongue,paint(d+.013))
    label='Warm cheeks'
    heat=clip(1-square((x-.349)/.123)-square((y-.201)/.072))*knob('Blush')
    values=[high(high(nose,stem),high(mouth,eyes)),tongue,heat*heat,glint]
    outputs.location=((max(bands.keys())+1)*179,0.)
    for v,k in zip(values,('Ink','Pink','Heat','Glint')):link(v.socket,outputs.inputs[k])
    return group

ink_nodes=ink_group()
expressions=[]
def print_face(skull,base,retriever):
    m=base.copy()
    m.name='MAT_'+('Retriever' if retriever else 'Maltese')+'_Ink'
    m['fabric']=9 if retriever else 8
    mesh=skull.data
    mesh.materials[0]=m
    field=mesh.attributes.new('FacePlane','FLOAT_VECTOR','POINT')
    for v in mesh.vertices:
        p=v.co
        field.data[v.index].vector=(p.x,1.43-p.z,0) if p.y<-.91 else (p.x+8,1.43-p.z+8,0)
    nt=m.node_tree
    N=nt.nodes
    v=N.new('ShaderNodeAttribute');v.attribute_name='FacePlane';v.location=(-1310,716)
    g=N.new('ShaderNodeGroup');g.node_tree=ink_nodes
    g.label='Face • 표정';g.name='Face';g.location=(-1085,769);g.width=212
    g.inputs['Smile'].default_value=0. if retriever else 1.
    nt.links.new(v.outputs['Vector'],g.inputs['UV'])
    expressions.append(g)
    def mixrgb(x,label,fac,a,b):
        n=N.new('ShaderNodeMixRGB');n.blend_type='MIX'
        n.name=label;n.location=(x,740)
        nt.links.new(g.outputs[fac],n.inputs[0])
        if isinstance(a,tuple):n.inputs[1].default_value=a
        else:nt.links.new(a,n.inputs[1])
        n.inputs[2].default_value=(*rgb(b),1.)
        return n.outputs[0]
    cheeks=mixrgb(-800,'Cheeks','Heat',tuple(m.diffuse_color),'ffab98')
    inked=mixrgb(-605,'Ink','Ink',cheeks,'312328')
    lip=mixrgb(-411,'Tongue','Pink',inked,'f47864')
    result=mixrgb(-214,'Glint','Glint',lip,'fff4df')
    bs=next(n for n in N if n.type=='BSDF_PRINCIPLED')
    nt.links.new(result,bs.inputs['Base Color'])
    if 'Sheen Tint' in bs.inputs:nt.links.new(result,bs.inputs['Sheen Tint'])
    for j,ch in enumerate(('Sheen Weight','Subsurface Weight','Specular IOR Level')):
        if ch not in bs.inputs:continue
        n=N.new('ShaderNodeMath');n.operation='MULTIPLY_ADD';n.hide=True
        n.location=(-202,690-66*j)
        v=bs.inputs[ch].default_value
        n.inputs[1].default_value=-v*.95;n.inputs[2].default_value=v
        nt.links.new(g.outputs['Ink'],n.inputs[0])
        nt.links.new(n.outputs[0],bs.inputs[ch])

