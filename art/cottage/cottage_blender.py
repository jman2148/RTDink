import bpy, math, random, sys
from mathutils import Vector, noise
W,H,SPP,OUT=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
random.seed(7); R=random.uniform
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene; col=sc.collection
def mat(name,cols,scale=(3,3,3),rough=.7,bump=.3,kind='noise',detail=8,metal=0,emit=None,vary=0,dist=0.0,sheen=0):
    m=bpy.data.materials.new(name); m.use_nodes=True; n=m.node_tree.nodes; l=m.node_tree.links
    b=next(x for x in n if x.type=='BSDF_PRINCIPLED'); b.inputs['Roughness'].default_value=rough; b.inputs['Metallic'].default_value=metal
    if emit: b.inputs['Emission Color'].default_value=(*emit[0],1); b.inputs['Emission Strength'].default_value=emit[1]
    tc=n.new('ShaderNodeTexCoord'); mp=n.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=scale; l.new(tc.outputs['Object'],mp.inputs[0])
    oi=n.new('ShaderNodeObjectInfo'); cm=n.new('ShaderNodeCombineXYZ'); mu=n.new('ShaderNodeMath'); mu.operation='MULTIPLY'; mu.inputs[1].default_value=37
    l.new(oi.outputs['Random'],mu.inputs[0]); [l.new(mu.outputs[0],cm.inputs[i]) for i in range(3)]; l.new(cm.outputs[0],mp.inputs['Location'])
    t=n.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value=1; t.inputs['Detail'].default_value=detail; t.inputs['Distortion'].default_value=dist
    if kind=='wave':
        t=n.new('ShaderNodeTexWave'); t.inputs['Scale'].default_value=1; t.inputs['Distortion'].default_value=dist; t.inputs['Detail'].default_value=3
    l.new(mp.outputs[0],t.inputs['Vector'])
    fac=t.outputs[0] if kind!='wave' else t.outputs['Fac' if 'Fac' in t.outputs else 1]
    r=n.new('ShaderNodeValToRGB'); e=r.color_ramp.elements
    lo,hi=(.32,.68) if kind!='wave' else (0,1)
    e[0].position=lo; e[0].color=(*cols[0],1); e[1].position=hi; e[1].color=(*cols[-1],1)
    for i,c in enumerate(cols[1:-1]): x=e.new(lo+(hi-lo)*(i+1)/(len(cols)-1)); x.color=(*c,1)
    l.new(fac,r.inputs[0]); out=r.outputs[0]
    if vary:
        hs=n.new('ShaderNodeHueSaturation'); mr=n.new('ShaderNodeMapRange'); mr.inputs['To Min'].default_value=1-vary; mr.inputs['To Max'].default_value=1+vary
        l.new(oi.outputs['Random'],mr.inputs[0]); l.new(mr.outputs[0],hs.inputs['Value']); l.new(out,hs.inputs['Color']); out=hs.outputs[0]
    l.new(out,b.inputs['Base Color'])
    if bump:
        bp=n.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=bump; bp.inputs['Distance'].default_value=.03; l.new(fac,bp.inputs['Height']); l.new(bp.outputs[0],b.inputs['Normal'])
    return m
wood=mat('wood',[(.10,.045,.02),(.23,.11,.045),(.36,.19,.085)],(1.2,14,14),.55,.35,vary=.28,dist=.6)
woodY=mat('woodY',[(.10,.045,.02),(.22,.105,.045),(.34,.18,.08)],(14,1.1,14),.5,.35,vary=.32,dist=.6)
woodZ=mat('woodZ',[(.055,.028,.016),(.12,.06,.03),(.19,.10,.05)],(12,12,1),.65,.45,vary=.2,dist=.6)
beam=mat('beam',[(.05,.026,.015),(.11,.056,.028),(.17,.09,.045)],(1,12,12),.65,.5,vary=.2,dist=.6)
honey=mat('honey',[(.25,.115,.04),(.42,.21,.08),(.55,.30,.13)],(1.2,13,13),.38,.22,vary=.12,dist=.8)
plaster=mat('plaster',[(.50,.41,.29),(.64,.55,.41),(.72,.64,.50)],(2.2,2.2,2.2),.92,.45)
stone=mat('stone',[(.13,.125,.12),(.27,.255,.235),(.42,.39,.35)],(5,5,5),.82,.8,vary=.42)
soot=mat('soot',[(.012,.01,.009),(.05,.04,.035)],(4,4,4),.95,.5)
teal=mat('teal',[(.015,.10,.115),(.03,.19,.20)],(30,30,30),.9,.35)
ochre=mat('ochre',[(.50,.24,.045),(.66,.36,.09)],(34,34,34),.9,.35)
cream=mat('cream',[(.62,.54,.42),(.80,.73,.60)],(28,28,28),.9,.25)
rust=mat('rust',[(.30,.06,.03),(.44,.11,.05)],(32,32,32),.9,.35)
clay=mat('clay',[(.34,.13,.06),(.50,.22,.11)],(8,8,8),.5,.15,vary=.2)
glaze=mat('glaze',[(.03,.16,.19),(.08,.30,.32)],(6,6,6),.15,.05)
iron=mat('iron',[(.02,.02,.022),(.06,.06,.065)],(12,12,12),.45,.3,metal=.85)
brass=mat('brass',[(.55,.32,.08),(.75,.48,.16)],(9,9,9),.28,.1,metal=1)
leaf=mat('leaf',[(.04,.10,.03),(.11,.22,.06)],(9,9,9),.7,.2,vary=.3)
bread=mat('bread',[(.35,.15,.045),(.60,.33,.12)],(7,7,7),.8,.4)
wax=mat('wax',[(.80,.68,.46),(.88,.78,.58)],(3,3,3),.4,0,emit=((1,.55,.2),.25))
earth=mat('earth',[(.02,.022,.02),(.05,.05,.042)],(1.5,1.5,1.5),1,.6)
glass=mat('glass',[(.10,.17,.30),(.16,.25,.42)],(2,2,2),.2,0,emit=((.22,.42,.95),1.5))
flameO=mat('flameO',[(1,.3,.03),(1,.35,.04)],(1,1,1),1,0,emit=((1,.20,.02),4))
flameY=mat('flameY',[(1,.6,.2),(1,.7,.2)],(1,1,1),1,0,emit=((1,.42,.07),7))
ember=mat('ember',[(.02,.01,.01),(.9,.2,.03)],(9,9,9),1,.4,emit=((1,.13,.01),2.2))
def add(o,m,bev=0,seg=2,smooth=True):
    if m: o.data.materials.append(m)
    if smooth:
        for p in o.data.polygons: p.use_smooth=True
    if bev:
        b=o.modifiers.new('b','BEVEL'); b.width=bev; b.segments=seg; b.limit_method='ANGLE'; b.harden_normals=True
    return o
def mesh(name,v,f,m,loc=(0,0,0),rot=(0,0,0),bev=0,smooth=True):
    me=bpy.data.meshes.new(name); me.from_pydata(v,[],f); me.update(); o=bpy.data.objects.new(name,me); col.objects.link(o); o.location=loc; o.rotation_euler=rot
    return add(o,m,bev,2,smooth)
def box(c,d,m,bev=.02,rot=(0,0,0),wob=0):
    x,y,z=[a/2 for a in d]; v=[(sx*x+R(-wob,wob),sy*y+R(-wob,wob),sz*z+R(-wob,wob)) for sx in(-1,1) for sy in(-1,1) for sz in(-1,1)]
    return mesh('box',v,[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],m,c,rot,bev)
def lathe(prof,m,loc,seg=40,rot=(0,0,0)):
    v=[];f=[]
    for r,z in prof:
        for i in range(seg): a=2*math.pi*i/seg; v.append((r*math.cos(a),r*math.sin(a),z))
    for j in range(len(prof)-1):
        for i in range(seg): k=(i+1)%seg; f.append((j*seg+i,j*seg+k,(j+1)*seg+k,(j+1)*seg+i))
    f.append(tuple(range(seg))[::-1]); f.append(tuple((len(prof)-1)*seg+i for i in range(seg)))
    return mesh('lathe',v,f,m,loc,rot)
def rod(a,b,r,m,seg=14):
    a,b=Vector(a),Vector(b); d=b-a; o=lathe([(r,0),(r,d.length)],m,a,seg); o.rotation_mode='QUATERNION'; o.rotation_quaternion=d.to_track_quat('Z','Y'); return o
def rock(c,d,m,amt=.12):
    bpy.ops.mesh.primitive_cube_add(size=1,location=c); o=bpy.context.object
    s=o.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=3; bpy.ops.object.modifier_apply(modifier='s'); off=Vector((R(0,99),R(0,99),R(0,99)))
    for v in o.data.vertices:
        p=v.co*1.0; q=Vector([math.copysign(abs(a*2)**.62,a)/2*1.12 for a in p]); q*=1+amt*noise.noise(p*3+off); v.co=Vector((q.x*d[0],q.y*d[1],q.z*d[2]))
    return add(o,m)
def grid(nx,ny,fn,m,thick=.03):
    v=[fn(i/nx,j/ny) for j in range(ny+1) for i in range(nx+1)]; f=[(j*(nx+1)+i,j*(nx+1)+i+1,(j+1)*(nx+1)+i+1,(j+1)*(nx+1)+i) for j in range(ny) for i in range(nx)]
    o=mesh('cloth',v,f,m); s=o.modifiers.new('t','SOLIDIFY'); s.thickness=thick; return o
# ---- shell
box((0,3,-.35),(60,60,.1),earth,0)
x=-4.5
while x<4.45:
    w=R(.24,.40); w=min(w,4.5-x); y=0
    while y<6:
        L=min(R(1.5,3.2),6-y); 
        if 6-y-L<.4: L=6-y
        box((x+w/2,y+L/2,-.05+R(-.006,.006)),(w-.014,L-.014,.1),woodY,.012); y+=L
    x+=w
box((0,3,-.16),(9,6,.1),soot,0)
box((0,6.15,1.5),(9.6,.3,3.2),plaster,.04); box((-4.65,3,1.5),(.3,6.3,3.2),plaster,.04); box((4.65,3,1.5),(.3,6.3,3.2),plaster,.04)
# timber frame
for px in(-4.42,-.95,2.05,4.42): box((px,5.97,1.55),(.2,.12,3.1),woodZ,.025,wob=.012)
for py in(.1,2.2,4.1): 
    for s in(-1,1): box((s*4.46,py,1.55),(.12,.2,3.1),woodZ,.025,wob=.012)
box((0,5.96,2.98),(9.2,.16,.24),beam,.03); box((1.72,5.96,.95),(5.3,.1,.14),beam,.02)
for a,b in(((-.85,5.96,1.05),(-.2,5.96,2.85)),): rod(a,b,.07,woodZ)
for s in(-1,1): box((s*4.46,3,3.0),(.16,6.2,.22),woodY,.03)
# low cut-away front wall in stone with a doorway
def course(x0,x1,z0,z1,y,dy,m=stone):
    z=z0
    while z<z1-.05:
        h=min(R(.2,.28),z1-z); xx=x0
        while xx<x1-.02:
            w=min(R(.28,.62),x1-xx); 
            if x1-xx-w<.18: w=x1-xx
            rock((xx+w/2,y+R(-.02,.02),z+h/2),(w*.97,dy*R(.95,1.08),h*.97),m); xx+=w
        z+=h
course(-4.8,-.75,-.3,.42,-.12,.34); course(.75,4.8,-.3,.42,-.12,.34)
box((0,-.1,-.06),(1.5,.5,.12),honey,.03); rock((0,-.65,-.22),(1.7,.6,.22),stone)
# ---- hearth: river stone arch with a plaster hood
hx,hy=-2.7,5.45
for s in(-1,1): course(hx+s*1.02-.36,hx+s*1.02+.36,0,1.25,hy,1.0)
box((hx,5.93,.9),(1.5,.1,1.9),soot,0)
n=11
for i in range(n):
    a=math.pi*(i+.5)/n; r=.90; rock((hx+math.cos(a)*r*.98,hy-.18,1.12+math.sin(a)*r*.62),(.30,.72,.36),stone).rotation_euler=(0,-a+math.pi/2,0)
course(hx-1.38,hx+1.38,1.62,1.98,hy+.06,.85)
box((hx,hy-.12,2.07),(3.0,1.16,.17),honey,.04,wob=.02)
v=[(-1.15,-.45,0),(1.15,-.45,0),(1.15,.5,0),(-1.15,.5,0),(-.62,-.05,1.35),(.62,-.05,1.35),(.62,.5,1.35),(-.62,.5,1.35)]
mesh('hood',v,[(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7),(4,5,6,7)],plaster,(hx,hy,2.15),bev=.06)
for i in range(6): rock((hx-1.35+i*.54,4.62+R(-.03,.03),.03),(.55,.62,.16),stone)
box((hx,5.3,.02),(1.4,1.1,.06),soot,0)
for i,(a,z) in enumerate(((.35,.17),(-.4,.19),(.08,.36))): 
    c=Vector((hx,5.2,z)); d=Vector((math.cos(a),math.sin(a)*.6,0))*.52; rod(c-d,c+d,.095,ember if i<2 else soot)
for i in range(26): rock((hx+R(-.5,.5),5.2+R(-.25,.25),.08),(R(.06,.14),)*3,ember)
def flame(x,y,z,h,r,m):
    pr=[(r*math.sin(math.pi*min(1,t**.62))*(1-t*.35)+.002,h*t) for t in[i/16 for i in range(17)]]; o=lathe(pr,m,(x,y,z),20); ph=R(0,6)
    for q in o.data.vertices: q.co.x+=.10*h*math.sin(q.co.z/h*5+ph)*q.co.z/h; q.co.y*=.6
    o.visible_shadow=False
for i in range(8): X=R(-.42,.42); flame(hx+X,5.2+R(-.1,.12),.2,(.85-abs(X))*R(.75,1.05),R(.09,.14),flameO)
for i in range(6): X=R(-.3,.3); flame(hx+X,5.08+R(-.05,.05),.2,(.52-abs(X)*.6)*R(.75,1),R(.06,.09),flameY)
rod((hx-.7,5.1,1.05),(hx+.7,5.1,1.05),.022,iron); rod((hx+.1,5.1,1.05),(hx+.1,5.1,.92),.012,iron)
# mantel things
lathe([(.10,0),(.15,.1),(.13,.24),(.06,.32),(.08,.38)],glaze,(hx-1.0,5.15,2.16)); lathe([(.12,0),(.16,.12),(.10,.22),(.12,.26)],clay,(hx-.62,5.2,2.16)); lathe([(.09,0),(.09,.02),(.02,.04),(.02,.2),(.07,.23)],brass,(hx+.95,5.1,2.16)); lathe([(.035,0),(.035,.2)],wax,(hx+.95,5.1,2.38)); flame(hx+.95,5.1,2.58,.13,.025,flameY)
# firewood rack
for r_,k in((0,4),(1,3),(2,2)):
    for i in range(k): rod((-4.32+i*.23+r_*.115,4.35,.13+r_*.2),(-4.30+i*.23+r_*.115,5.0,.13+r_*.2),.105,woodY)
# ---- alcove bed, back right, posts and curtain
bx,by=3.35,4.35; bw,bl=1.75,2.95
for s in(-1,1):
    for e,h in((-1,1.05),(1,2.5)): 
        box((bx+s*bw/2,by+e*bl/2,h/2),(.15,.15,h),woodZ,.03); 
        if e<0: lathe([(.05,0),(.10,.05),(.10,.12),(.02,.2)],honey,(bx+s*bw/2,by+e*bl/2,h),20)
    box((bx+s*bw/2,by,.42),(.08,bl,.30),woodY,.025)
box((bx,by-bl/2,.55),(bw,.08,.62),honey,.03); box((bx,by+bl/2-.02,.95),(bw,.07,1.1),honey,.03); box((bx,by+bl/2,2.5),(bw+.3,.18,.16),beam,.03)
box((bx,by,.55),(bw-.12,bl-.1,.26),cream,.1)
def quilt(u,v):
    X=(u-.5)*(bw+.34); over=max(0,abs(X)-(bw/2-.06)); Y=by-bl/2+.05+v*1.95
    z=.74+.05*math.cos(X*1.6)+.022*noise.noise(Vector((X*3.2,Y*2.6,1)))*2+.015*math.sin(Y*7+X*3)-over*2.2
    return (bx+math.copysign(min(abs(X),bw/2+.10),X),Y+.03*math.sin(X*5),z)
q=grid(90,110,quilt,teal,.045); q.data.materials.append(ochre); q.data.materials.append(rust); q.data.materials.append(cream)
for p in q.data.polygons:
    i=p.index%90; j=p.index//90; a=i%18; b_=j%18; dd=abs(a-8.5)+abs(b_-8.5)
    p.material_index=1 if dd<3.2 else (3 if dd<5 else (0 if dd<9.5 else 2))
f=grid(60,14,lambda u,v:(bx+(u-.5)*(bw-.05),by+.42+v*.42,.80+.045*math.sin(v*math.pi)+.05*math.cos((u-.5)*2.7)+.008*math.sin(u*40)),cream,.05)
for s in(-1,1):
    o=rock((bx+s*.4,by+1.08,.86),(.72,.52,.24),cream,.05); o.rotation_euler=(.22,0,s*.06)
def curt(u,v): 
    pinch=1-.45*math.exp(-((v-.42)/.16)**2); return (bx-bw/2-.09+.055*math.sin(u*34),by+bl/2-.08-u*.75*pinch,.12+v*2.3)
grid(110,30,curt,teal,.015); rod((bx-bw/2-.09,by+bl/2,2.42),(bx-bw/2-.09,by+.3,2.42),.025,brass)
lathe([(.0,0),(.045,.01),(.045,.05),(0,.06)],brass,(bx-bw/2-.09,by+bl/2-.45,1.08),16)
# chest at the foot
box((bx,2.42,.24),(1.2,.56,.44),honey,.03); lid=lathe([(.285,0),(.285,1.24)],honey,(bx-.62,2.42,.44),32,(0,math.pi/2,0)); lid.scale=(.6,1,1)
for s in(-.42,.42): box((bx+s,2.42,.25),(.07,.59,.47),iron,.01)
box((bx,2.12,.42),(.12,.03,.14),brass,.015)
# ---- window with moonlight
wx=.55
box((wx,5.985,1.85),(1.25,.05,1.15),glass,0)
for s in(-1,1): 
    box((wx+s*.64,5.93,1.85),(.10,.16,1.3),woodZ,.02); 
    sh=box((wx+s*.98,5.90,1.85),(.52,.05,1.2),teal,.015); [box((wx+s*.98,5.865,1.85+k),(.5,.03,.08),honey,.01) for k in(-.42,.42)]
for z in(1.24,2.46): box((wx,5.93,z),(1.4,.2,.1),beam,.02)
box((wx,5.94,1.85),(.045,.05,1.2),woodZ,.008); box((wx,5.94,1.85),(1.2,.05,.045),woodZ,.008)
box((wx,5.84,1.18),(1.5,.36,.07),honey,.02)
for k,X in enumerate((-.42,.05,.45)):
    lathe([(.07,0),(.10,.16),(.11,.17)],clay,(wx+X,5.8,1.21),24)
    for i in range(26): a=R(0,6.28); r=R(.02,.15); o=rock((wx+X+math.cos(a)*r,5.8+math.sin(a)*r,1.42+R(0,.18)),(.07,.05,.10),leaf,.3); o.rotation_euler=(R(-1,1),R(-1,1),a)
# ---- trestle table, bench, stools
T=bpy.data.objects.new('T',None); col.objects.link(T); before=set(bpy.data.objects)
for i in range(4): box((0,(i-1.5)*.25,.80),(2.3,.243,.075),honey,.018,wob=.006)
for s in(-1,1):
    box((s*.82,0,.40),(.10,.62,.10),woodY,.02)
    for t in(-1,1): rod((s*.82,t*.13,.76),(s*.82,t*.42,0),.048,woodZ)
box((0,0,.40),(1.7,.09,.11),beam,.02)
box((0,-.85,.42),(1.8,.32,.065),honey,.02); [rod((s*.72,-.85+t*.08,.4),(s*.78,-.85+t*.15,0),.032,woodZ) for s in(-1,1) for t in(-1,1)]
for X in(-.45,.55): 
    lathe([(.20,0),(.215,.02),(.215,.055),(.20,.07)],honey,(X,.86,.44),36); [rod((X+.1*math.cos(a),.86+.1*math.sin(a),.44),(X+.19*math.cos(a),.86+.19*math.sin(a),0),.026,woodZ) for a in(.5,2.6,4.7)]
z=.838
lathe([(.13,0),(.17,.02),(.24,.13),(.255,.14),(.22,.12),(.12,.04)],glaze,(-.62,.05,z)); [rock((-.62+R(-.1,.1),.05+R(-.1,.1),z+.14),(.12,.12,.11),rust if i%3 else ochre,.03) for i in range(8)]
box((.12,-.12,z+.012),(.52,.30,.025),beam,.01); lo=rock((.10,-.12,z+.10),(.40,.20,.17),bread,.06); [box((.02+k*.09,-.12,z+.185),(.018,.15,.01),cream,.004,(0,0,.4)) for k in range(3)]
lathe([(.085,0),(.12,.08),(.115,.18),(.065,.26),(.08,.32)],clay,(.62,.14,z)); [lathe([(.05,0),(.058,.1),(.05,.1),(.045,.02)],clay,(X,Y,z),22) for X,Y in((.42,.24),(-.2,.26),(.88,-.18))]
lathe([(.09,0),(.095,.015),(.03,.03),(.03,.05)],brass,(-.18,.02,z)); lathe([(.032,0),(.032,.17)],wax,(-.18,.02,z+.05)); flame(-.18,.02,z+.22,.13,.025,flameY)
for o in set(bpy.data.objects)-before:
    if o.parent is None: o.parent=T
T.location=(.35,2.35,0); T.rotation_euler=(0,0,math.radians(-9))
# ---- woven oval rug by the fire
rings=[teal,cream,teal,ochre,teal,rust,cream,rust]
for i,m in enumerate(rings):
    r=1.0-i*.115; v=[];fc=[];S=160;K=8
    for a in range(S):
        A=2*math.pi*a/S; rr=r-.057
        for k in range(K): B=2*math.pi*k/K; w=.004*math.sin(a*1.9+k); v.append(((rr+(.062+w)*math.cos(B))*math.cos(A)*1.38,(rr+(.062+w)*math.cos(B))*math.sin(A)*.78,.024+(.026+w)*math.sin(B)))
    for a in range(S):
        for k in range(K): fc.append((a*K+k,((a+1)%S)*K+k,((a+1)%S)*K+(k+1)%K,a*K+(k+1)%K))
    mesh('ring',v,fc,m,(-2.55,3.35,0))
# wingback-ish reading chair replaced by a simple rocking chair
cx,cy=-3.65,2.55; b0=set(bpy.data.objects); C=bpy.data.objects.new('C',None); col.objects.link(C); b0.add(C)
box((0,0,.44),(.56,.52,.05),honey,.02); rock((0,0,.50),(.5,.46,.1),rust,.04)
for s in(-1,1):
    rod((s*.24,-.22,.06),(s*.25,-.22,.72),.024,woodZ); rod((s*.24,.22,.06),(s*.25,.34,1.18),.026,woodZ); box((s*.27,.02,.73),(.06,.6,.035),honey,.012)
    P=[(s*.25,-.52+i*.115,.02+((i-4.5)/4.5)**2*.12) for i in range(10)]; [rod(P[i],P[i+1],.022,woodZ) for i in range(9)]
for i in range(5): rod((-.18+i*.09,.23,.46),(-.18+i*.09,.33,1.12),.013,honey)
box((0,.335,1.14),(.60,.05,.13),honey,.02)
for o in set(bpy.data.objects)-b0:
    if o.parent is None: o.parent=C
C.location=(cx,cy,0); C.rotation_euler=(0,0,math.radians(138))
# basket with yarn, ladder, shelf, herbs
for i in range(9): 
    r=.20+.05*math.sin(i/9*3); bpy.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=.024,location=(-1.0,3.9,.03+i*.036),major_segments=48,minor_segments=8); add(bpy.context.object,ochre if i%4==3 else honey)
[rock((-1.0+dx,3.9+dy,.36),(.19,.19,.18),m,.02) for dx,dy,m in((-.09,0,teal),(.09,.05,rust),(.02,-.09,cream))]
for z_ in(1.55,2.05):
    box((-4.35,1.15,z_),(.30,1.5,.05),woodY,.015)
    for i in range(6):
        Y=.55+i*.24; m=random.choice([clay,glaze,clay,cream,brass]); s=R(.75,1.1); lathe([(.06*s,0),(.09*s,.08*s),(.08*s,.17*s),(.045*s,.21*s),(.055*s,.24*s)],m,(-4.33,Y,z_+.025),24)
box((-4.2,1.15,.45),(.52,1.6,.9),wood,.03); box((-4.2,1.15,.93),(.62,1.75,.07),honey,.025); [box((-3.925,1.15+s*.4,.47),(.03,.68,.66),honey,.02) for s in(-1,1)]; [lathe([(.02,0),(.03,.03)],brass,(-3.91,1.15+s*.12,.5),12,(0,math.pi/2,0)) for s in(-1,1)]
lathe([(.18,0),(.26,.14),(.27,.15),(.23,.13),(.15,.03)],glaze,(-4.2,.85,.97)); lathe([(.10,0),(.14,.12),(.07,.24),(.09,.3)],clay,(-4.2,1.6,.97))
rod((-.75,5.72,2.72),(2.0,5.72,2.72),.022,iron)
for X in(-.62,-.36,1.5,1.78):
    for i in range(34): a=R(0,6.28); t=R(0,1); o=rock((X+math.cos(a)*.10*t,5.70+math.sin(a)*.08*t,2.62-t*.42),(.045,.03,.13),leaf if X!=1.5 else ochre,.3); o.rotation_euler=(R(-.4,.4),R(-.4,.4),a)
box((0,.62,.012),(1.15,.62,.03),ochre,.012); box((0,.62,.016),(1.0,.48,.032),teal,.012)
# ---- light
def lamp(kind,loc,e,c,size=.2,rot=None,**k):
    d=bpy.data.lights.new('l',kind); d.energy=e; d.color=c
    if kind=='AREA': d.size=size
    elif kind=='POINT': d.shadow_soft_size=size
    o=bpy.data.objects.new('l',d); col.objects.link(o); o.location=loc
    if rot: o.rotation_euler=rot
    o.visible_camera=False
    return o
lamp('POINT',(hx,4.75,.62),190,(1,.40,.12),.22); lamp('POINT',(hx,5.15,.75),50,(1,.36,.09),.15)
tm=T.location; lamp('POINT',(.17,2.40,1.30),26,(1,.60,.27),.05); lamp('POINT',(hx+.95,4.95,2.75),9,(1,.60,.27),.05)
lamp('AREA',(wx,5.70,1.95),95,(.38,.56,1),1.0,(math.radians(-62),0,0))
lamp('AREA',(3,-3.5,8),330,(.52,.62,1),5,(math.radians(32),math.radians(14),0)); lamp('AREA',(-4,-2,8),130,(1,.80,.60),5,(math.radians(25),math.radians(-20),0))
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True
bg=next(x for x in w.node_tree.nodes if x.type=='BACKGROUND'); bg.inputs[0].default_value=(.10,.13,.22,1); bg.inputs[1].default_value=.35
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); col.objects.link(co); sc.camera=co
co.location=(0,-9.6,11.2); tgt=Vector((0,2.95,.55)); co.rotation_euler=(tgt-co.location).to_track_quat('-Z','Y').to_euler(); cam.lens=50
sc.render.engine='CYCLES'; c=sc.cycles; c.device='CPU'; c.samples=SPP; c.use_adaptive_sampling=True; c.adaptive_threshold=.03; c.max_bounces=6; c.sample_clamp_indirect=4
try: c.use_denoising=True; c.denoiser='OPENIMAGEDENOISE'
except Exception as e: print('nodenoise',e)
sc.render.resolution_x=W; sc.render.resolution_y=H; sc.render.resolution_percentage=100; sc.render.filepath=OUT; sc.render.image_settings.file_format='PNG'
sc.view_settings.view_transform='AgX'
try: sc.view_settings.look='AgX - Medium High Contrast'
except Exception as e: print(e)
sc.view_settings.exposure=.35
bpy.ops.render.render(write_still=True); print('done',len(bpy.data.objects))
