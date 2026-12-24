"""Independent, skinned costume parts and toys. Z up, toward the camera is -Y.
Create each asset once. Bind an instance to either dog's matching controls.
"""
mint=mat('Fern • cotton','49b699',7,.73)
leaf=mat('Lime • leaf','9fd657',7,.72)
ivy=mat('Clover • stem','56ad66',7,.73)
daisy=mat('Daisy • petals','fff7e7',7,.72)
yolk=mat('Yolk • velvet','ffad36',7,.6)
straw=mat('Berry • silk','ed5160',7,.52)
peony=mat('Rose • ribbon','ff8296',7,.58)
wine=mat('Berry • hem','c93e53',7,.61)
seed=mat('Seed • tip','ffedaf',0,.4)
ocean=mat('Lake • twill','327c9c',7,.71)
sky=mat('Sky • edge','88dbed',7,.64)
marine=mat('Marine • knot','375a87',7,.85)
cloud=mat('Cloud • wing','d8fcff',7,.66)
lilac=mat('Bluebell • wing','a58bea',7,.74)
petunia=mat('Iris • wing','7754ba',7,.71)
apricot=mat('Apricot • petals','ff9463',7,.64)
peach=mat('Apricot • light','ffae77',7,.64)
honey=mat('Marigold • scarf','ffc13f',7,.7)
ruby=mat('Persimmon • welt','ff733e',7,.74)

def petal(name,origin,size,material,bone,angle,tilt=0,dense=4):
    def ease(x,y,z):
        return x*(1.+.208*z/size[2]),y-.04*z/size[2]*size[1],z
    orb(name,origin,size,material,bone,ease,n=dense,sub=0,rot=(tilt,angle,0),exponent=.932)

def aster(center,r,bone,petals,core,count=7,slant=0,depth=1,detail=4):
    center=V(center)
    for j in range(count):
        a=2*pi*j/count+slant
        t=r*.645
        p=center+V((sin(a)*t,.004+.005*cos(j*3),cos(a)*t))
        petal('Petal '+str(j),p,(r*.313,r*.195*depth,r*.504),petals,bone,a,.073,dense=detail)
    orb('Pollen',center+V((0,-r*.149*depth,0)),(r*.425,r*.241*depth,r*.425),core,bone,n=5,sub=0)

def daisy_clip():
    b='Hairpin'
    c=V(pivots[b])
    petal('Leaf L',c+V((-.144,.046,.071)),(.081,.033,.161),ivy,b,-.967)
    petal('Leaf R',c+V((.113,.025,.148)),(.075,.036,.136),leaf,b,.63)
    aster(c,.213,b,daisy,yolk,7,.145,1,5)

def cap():
    # Beret silhouette and a tucked-in ribbed brim, with a real tilted calyx.
    b='Beret'
    C=V(pivots[b])
    def berry(x,y,z):return x*(1.+z*.41),y*(1.-z*.31),z-.18*x
    orb('Beret',C,(.543,.47,.247),straw,b,berry,n=12,sub=0,exponent=.823)
    loop_ring('Berry welt',C+V((0,-.017,-.075)),(.48,.439),(.149,.012,1),.026,wine,b,28)
    for i in range(5):
        theta=2*pi*i/5
        p=V((.108*sin(theta),.112*cos(theta),.211-.017*sin(theta)))
        orb('Calyx '+str(i),C+p,(.083,.135,.031),ivy if i%2 else leaf,b,n=4,
            sub=0,rot=(0,.236,-theta),exponent=.88)
    stroke('Stem',[C+V((0,0,.196)),C+V((.018,.001,.289)),C+V((.072,.007,.332))],.033,ivy,b,sub=0)
    for theta in [-1.035,-.49,-.02,.445,.906]:
        p=V((.50*sin(theta),-.44*cos(theta),.077-.078*sin(theta)))
        orb('Gold seed',C+p,(.023,.024,.041),seed,b,n=3,sub=0,rot=(-.11,.11,theta))

def knot(point,scale,bone,cloth,base,center):
    C=V(point)
    for s in [-1,1]:
        def fold(x,y,z):return x,y*(1-.12*x/scale),z*(1+2.24*s*x/scale)
        orb('Ribbon wing',C+V((.147*s,0,.019))*scale,V((.142,.079,.129))*scale,cloth,bone,
            fold,n=7,sub=0,rot=(0,-s*.174,0),exponent=.69)
        petal('Fold',C+V((s*.123,-.073,.012))*scale,V((.021,.014,.091))*scale,
              base,bone,s*1.566,dense=3)
        if bone=='Bow':
            petal('Tail',C+V((s*.086,.024,-.122))*scale,V((.058,.026,.113))*scale,
                  base,bone,-s*.396,dense=4)
    orb('Rosette',C+V((0,-.035,0))*scale,V((.081,.077,.098))*scale,center,bone,
        n=5,sub=0,exponent=.74)
def ear_bow():
    knot(pivots['Bow'],.989,'Bow',peony,straw,straw)
def new_leaf():
    c=V(pivots['Sprout'])
    stem=[c+V((0,0,-.098)),c+V((0,0,.037)),c+V((.041,0,.159)),c+V((.013,0,.255))]
    stroke('Sprout stem',stem,.03,ivy,'Sprout')
    for s in [-1,1]:
        a=s*(1.246 if s<0 else .953)
        p=stem[-1]+V((sin(a),.016,cos(a)))*.175
        petal('New leaf',p,(.102,.061,.215),leaf if s<0 else mint,'Leaf',a,.23,dense=7)
        stroke('Leaf vein',[stem[-1]+V((0,-.009,0)),p+V((0,-.063,0)),p+V((s*.061,-.056,.035))],
               .010,ivy if s<0 else leaf,'Leaf',sub=0)

def satchel():
    c=V(pivots['Belt'])
    points=[c+V((.614*cos(a),.387*cos(a),.577*sin(a))) for a in [i*2*pi/40 for i in range(40)]]
    tube('Butter webbing',points,(.042,.017),honey,'Belt',axis=(-.63,1,0),steps=8,sub=0,loop=True)
    c=V(pivots['Bag'])
    def bag_piece(name,offset,radius,material,n):
        orb(name,c+V(offset),radius,material,'Bag',n=n,sub=0,exponent=.565)
    bag_piece('Aqua bag',(0,0,0),(.273,.109,.205),mint,9)
    bag_piece('Flap',(0,-.089,.055),(.26,.054,.129),sky,8)
    for s in (-1,1):
        loop_ring('D ring',c+V((s*.214,.018,.164)),(.031,.05),(0,-1,0),.013,gold,'Bag',14)
    aster(c+V((0,-.166,-.005)),.102,'Bag',daisy,yolk,6,.17,.91,3)

def scarf():
    c=V(pivots['Lapel'])
    loop_ring('Kerchief',c,(.512,.525),(0,-.51,.875),(.092,.04),honey,'Lapel',36)
    loop_ring('Piping',c+V((0,.022,-.064)),(.506,.543),(0,-.51,.875),.014,ruby,'Lapel',34)
    p=V(pivots['Tie'])
    def corner(x,y,z):return x*(.91+2.27*z),y+.19*z,z
    orb('Bib',p,(.298,.061,.209),honey,'Tie',corner,n=8,sub=0,exponent=.74)
    aster(p+V((0,-.072,.011)),.088,'Tie',daisy,ruby,5,.11,.64,3)
def sailor():
    loop_ring('Sailor collar',pivots['Lapel'],(.512,.525),(0,-.51,.875),(.077,.049),marine,'Lapel',38)
    loop_ring('Braid',V(pivots['Lapel'])+V((0,.013,-.026)),(.519,.533),(0,-.51,.875),.013,sky,'Lapel',36)
    knot(V(pivots['Tie'])+V((0,-.024,.086)),.893,'Tie',sky,ocean,daisy)

def gift():
    stroke('Green stem',[(0,0,-.29),(.006,0,.054),(-.04,.004,.216),(.005,.003,.492)],.026,ivy,'Hip')
    petal('Leaf',(.093,0,.084),(.072,.036,.159),leaf,'Hip',1.19,dense=6)
    petal('Leaf',(-.109,.012,.196),(.061,.052,.132),mint,'Hip',-.925,dense=5)
    aster((.005,-.025,.496),.227,'Hip',apricot,butter,7,.12,1,6)

def butterfly():
    orb('Butterfly',(0,0,0),(.036,.037,.127),petunia,'Hip',n=5,sub=0)
    for s,b in ((-1,'Ear.L'),(1,'Ear.R')):
        petal('Forewing',(.137*s,0,.093),(.122,.028,.178),lilac,b,s*.79,.13,7)
        petal('Hindwing',(.111*s,.006,-.055),(.089,.026,.131),sky,b,s*2.21,0,5)
        petal('Wing mark',(.164*s,-.027,.121),(.054,.012,.08),cloud,b,s*.84,0,4)
        stroke('Antenna',[(s*.008,0,.1),(s*.021,0,.161),(s*.063,0,.184)],.006,petunia,'Hip',sub=0)
        orb('Tip',(s*.064,0,.184),(.016,.019,.016),petunia,'Hip',n=3,sub=0)

catalog=[
    ('Daisy • 데이지',daisy_clip), ('Strawberry • 딸기 베레모',cap),
    ('Ribbon • 리본',ear_bow), ('Sprout • 새싹',new_leaf),
    ('Bag • 소풍 가방',satchel), ('Scarf • 손수건',scarf), ('Sailor • 마린 리본',sailor),
    ('Gift • 꽃 한 송이',gift), ('Butterfly • 나비',butterfly)]
for index,(label,create) in enumerate(catalog):
    prefix='A%02d'%index
    main=section=collection('Look • '+label)
    rig=armature(label)
    create()
    rigs.append(rig)

