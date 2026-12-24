"""Runtime LOD derivation and topology checks. Loaded by studio.py inside Blender."""
from collections import Counter

def audit_mesh(ob,mesh,label):
    bm=bmesh.new()
    try:
        bm.from_mesh(mesh)
        bad=sum(not e.is_manifold or not e.is_contiguous for e in bm.edges)
        loose=sum(not v.link_faces for v in bm.verts)
        area0=sum(f.calc_area()<1.e-11 for f in bm.faces)
        dup=len(bmesh.ops.find_doubles(bm,verts=list(bm.verts),dist=1e-6)["targetmap"])
        flips=bm.calc_volume(signed=True)<0
        influences=[sum(a.weight>.00001 for a in v.groups) for v in mesh.vertices]
        mass=max(abs(sum(g.weight for g in v.groups)-1) for v in mesh.vertices)
        out=dict(part=ob.name,faces=len(mesh.polygons),tris=len(mesh.loop_triangles),
                 boundary_or_flipped=bad,loose=loose,degenerate=area0,coincident=dup,
                 negative_volume=bool(flips),max_weights=max(influences),max_weight_error=round(mass,7))
        if bad or loose or area0 or flips or dup or max(influences)>4 or min(influences)<1 or mass>.0001:
            raise ValueError(f'{label}: {out}')
        return out
    finally:
        bm.free()

def runtime_lod(ob):
    # Keep the hand-shaped loops along the eyelids, mouth and the moving ears.
    # Reduce smooth patches and small separate components at the source.
    mod=next((m for m in ob.modifiers if m.type=='SUBSURF'),None)
    if not mod:return
    if any(k in ob.name for k in ['Mittens','Barrel','Party_hat']):
        mod.levels=min(1,mod.levels)
    elif 'Wag' in ob.name:
        mod.levels=1
    else:
        mod.levels=0

def summarize(table,name,limit):
    n=sum(r['tris'] for r in table)
    if n>limit:print('by part',sorted([(r['tris'],r['part']) for r in table],reverse=True))
    if n>limit:raise ValueError(f'{name} has {n} triangles (budget {limit})')
    print(f'{name} {n:,} tris in {len(table)} pieces (limit {limit:,})')
    return {'name':name,'triangle_budget':limit,'triangles':n,'pieces':len(table),'surfaces':table}

def export_pack(path,rigs,lod):
    report=[]
    with open(path,'wb') as stream:
        stream.write(b'MRP5')
        stream.write(struct.pack('<I',len(pivots)))
        for k,v in pivots.items():stream.write(struct.pack('<16s3f',k.encode(),*v))
        for k in pivots:stream.write(struct.pack('<3f',*upright[k]))
        for j,rig in enumerate(rigs):
            saved=[]
            if lod:
                for ob in rig.children:
                    for mod in ob.modifiers:
                        if mod.type=='SUBSURF':
                            saved.append((mod,mod.levels))
                    runtime_lod(ob)
            try:
                table=export_mesh(rig,stream)
                budget=(40000 if lod else 100000) if j<2 or j in [13,14] else (5000 if lod else 15000)
                report.append(summarize(table,rig.name,budget))
            finally:
                for mod,level in saved:mod.levels=level
    return report

