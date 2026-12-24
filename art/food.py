"""Flared ceramic bowl with non-overlapping rolled lip and a separate meal.
The bone named Chest lowers the food in the dish after each bite.
"""
import random as _random
porcelain=mat("Lagoon • porcelain","60c6ba",10,.34)
porcelain_rim=mat("Milk • porcelain","fff2d8",0,.39)
biscuit=mat("Honey • biscuit","eaaa56",0,.75)
malt=mat("Malt • biscuit","b86e3f",0,.81)
meat=mat("Pumpkin","ff8e46",0,.79)
crumb=mat("Cheese","ffdd81",0,.8)
main=section=collection('Breakfast • 밥그릇')
rig=armature('Meal • 식사')
prefix='Meal'
profile=[(.06,.008),(.302,.008),(.351,.009),(.372,.022),
         (.372,.051),(.338,.182),(.316,.254),(.293,.266),
         (.265,.266),(.247,.25),(.239,.158),(.231,.081),(.205,.059),(.061,.059)]
verts=[];faces=[];n=36
for i,(r,z) in enumerate(profile):
    for j in range(n):
        verts.append((r*cos(tau:=j*2*pi/n),r*sin(tau),z))
        if i:
            a=i*n+j;b=i*n+(j+1)%n
            faces.append((a-n,b-n,b,a))
for i in [0,len(profile)-1]:faces.append(tuple(range(i*n,i*n+n)))
build('Porcelain',verts,faces,porcelain,'Hip',1)
loop_ring('Lip',(0,0,.25),(.302,.302),(0,0,1),.022,porcelain_rim,'Hip',36)
# Glazed bone emblem on the front.
for sign in [-1,1]:
    for d in [-1,1]:
        orb('Bone end',(sign*.086,-.347,.126+d*.027),(.037,.015,.035),porcelain_rim,'Hip',n=3,sub=0)
orb('Bone',(0,-.351,.126),(.097,.017,.024),porcelain_rim,'Hip',n=4,sub=0,exponent=.7)
orb('Biscuit base',(0,0,.179),(.232,.232,.067),biscuit,'Chest',n=5,sub=0)
rand=_random.Random(567)
for ring,count in enumerate((10,6,1)):
    for j in range(count):
        r=[.177,.092,0][ring]
        a=2*pi*j/count+ring
        x=r*cos(a);y=r*sin(a)
        z=.228+.031*ring+rand.uniform(-.008,.011)
        orb('Bite',(x,y,z),(.054,.058,.051),rand.choice([malt,biscuit,meat,crumb]),
            'Chest',n=3,sub=0,rot=(rand.random(),rand.random(),rand.random()),exponent=.736)
rigs.append(rig)


lake=mat("Water • glints","7dcce5",0,.21)
main=section=collection('Water • 물')
rig=armature('Water • 물')
prefix='Water'
orb('Water',(0,0,.215),(.244,.244,.034),lake,'Hip',n=9,sub=0,exponent=.817)
stroke('Glint',[(-.159,.06,.239),(-.117,.106,.242),(-.077,.117,.241)],.008,linen,'Hip',sub=0)
stroke('Glint',[(.156,-.06,.239),(.11,-.104,.242),(.086,-.115,.241)],.007,cloud,'Hip',sub=0)
rigs.append(rig)

