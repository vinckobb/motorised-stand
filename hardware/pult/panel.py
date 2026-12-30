"""Pult pre displej a joystick. Lokalna sustava: u sirka, v hore po sklone, w von z celnej plochy."""
import cadquery as cq, math, os
A=40.0; W=184.0; L=112.0; H0=18.0; T=3.0            # sklon, sirka, dlzka cela, predna vyska, stena
FO=0.8; LCD=5.9; PCB=1.6                            # pena, hrubka LCD pred doskou, doska
ca,sa=math.cos(math.radians(A)),math.sin(math.radians(A)); D=L*ca; HB=H0+L*sa
pl=cq.Plane(origin=(0,0,H0),xDir=(1,0,0),normal=(0,-sa,ca))   # w=0 je vonkajsia plocha
def P(off): return cq.Workplane(cq.Plane(origin=tuple(pl.toWorldCoords((0,0,off)).toTuple()),xDir=(1,0,0),normal=(0,-sa,ca)))
def prism(x0,x1,pts): return cq.Workplane('YZ',origin=(x0,0,0)).polyline(pts).close().extrude(x1-x0)
F=4.0 # hrubka dna
outer=prism(0,W,[(0,0),(D,0),(D,HB),(0,H0)]).edges('|Z').fillet(4)
k=T/ca
inner=prism(T,W-T,[(T,-1),(D-T,-1),(D-T,HB-k-T*sa/ca),(T,H0-k+T*sa/ca)])
shell=outer.cut(inner)
# displej na sirku: konektor vpravo, FPC dole
du,dv=4.5,12.0; DW,DH=122.0,73.0
wc=(du+DW/2-0.9, dv+DH/2+2.4)
shell=shell.cut(P(-T-1).center(*wc).rect(99,57).extrude(T+2))
shell=shell.cut(P(-1.8).center(*wc).rect(99,57).workplane(offset=2.2).rect(103.4,61.4).loft(combine=True)) # skosenie
# joystick
ju,jv=155.0,50.5; pc=(ju,jv-3.0)       # stred paky / stred PCB 46x47
shell=shell.cut(P(-T-1).center(ju,jv).circle(13).extrude(T+2))
def post(wp,length,d,hole,depth):
    return wp.circle(d/2).extrude(-length)
posts=None
J=[(pc[0]+sx*19.5,pc[1]+sy*20.0) for sx in(-1,1) for sy in(-1,1)]; JL=12.0
Hx=(du+3.7,du+DW-4.0); Hv=(dv+3.4,dv+3.4+66.2); off=8.0
C=[(Hx[0],Hv[0]-off),(Hx[1],Hv[0]-off),(Hx[0],Hv[1]+off),(Hx[1],Hv[1]+off)]; CL=FO+LCD+PCB
base=P(-T+.5)
for pts,l in((J,JL),(C,CL)):
    shell=shell.union(base.pushPoints(pts).circle(3.6).extrude(-(l+.5)).intersect(outer))
    shell=shell.cut(P(-T-l-.1).pushPoints(pts).circle(1.3).extrude(l+T-1.4))
# otvory: kabel vzadu, microSD vlavo
shell=shell.cut(cq.Workplane('XY').box(24,12,12,centered=(True,True,False)).translate((ju,D,F+1)))
sd=P(-T-FO-LCD-PCB-7).center(0,dv+25.5).rect(12,20).extrude(12); shell=shell.cut(sd)
# dno so 4 blokmi, skrutky M3 z bokov
gap=.3
bottom=cq.Workplane('XY').box(W-2*T-2*gap,D-2*T-2*gap,F,centered=False).translate((T+gap,T+gap,0)).edges('|Z').fillet(1)
XS=(20.0,W-14.0); ZS=9.0
def ycyl(x,y,r,l): return cq.Workplane('XZ',origin=(x,y,ZS)).circle(r).extrude(-l)      # valec v smere +y
for x in XS:
    for s in(0,1):
        y0=T+gap if s==0 else D-T-gap-9
        bottom=bottom.union(cq.Workplane('XY').box(10,9,10.5,centered=False).translate((x-5,y0,F-.5)))
        shell=shell.cut(ycyl(x,-1 if s==0 else D-T-1,1.7,T+2))
        cone=cq.Workplane('XZ',origin=(x,0 if s==0 else D,ZS)).circle(3.1).workplane(offset=-1.8 if s==0 else 1.8).circle(1.7).loft()
        shell=shell.cut(cone)
        bottom=bottom.cut(ycyl(x,y0,1.3,9))
# vyvod kabla vlavo k stlpiku
shell=shell.cut(cq.Workplane('XY').box(12,18,9,centered=(True,True,False)).translate((0,38,F+.5)))
for x in(40,W-40):
    for y in(D/2,):
        bottom=bottom.cut(cq.Workplane('XY').center(x,y).circle(2.2).extrude(F)).cut(cq.Workplane('XY',origin=(x,y,F-2.3)).circle(2.2).workplane(offset=2.31).circle(4.5).loft())
# prichytka 4x: diera na skrutku a cap do otvoru displeja
clip=cq.Workplane('XY').slot2D(off+8,8,90).extrude(3).translate((0,off/2,0))
clip=clip.cut(cq.Workplane('XY').circle(1.7).extrude(3)).union(cq.Workplane('XY',origin=(0,off,3)).circle(1.35).extrude(1.4))
# atrapy (skutocny displej ma v rohoch otvory, preto capy hlasia prienik 8 mm3)
disp=P(-T-FO-LCD-PCB).center(du+DW/2,dv+DH/2).rect(DW,DH).extrude(PCB).union(P(-T-FO-LCD).center(du+4+111.1/2,dv+DH/2).rect(110,68).extrude(LCD)).union(P(-T-FO-LCD-PCB-7.6).center(du+DW-5,dv+DH/2).rect(9,18).extrude(7.6))
joyb=P(-T-JL-PCB).center(*pc).rect(46,47).extrude(PCB).union(P(-T-JL).center(ju,jv).rect(15,15).extrude(11.2)).union(P(-T-JL).center(ju,jv).circle(2).extrude(18.95)).union(P(-T-JL-PCB-15).center(ju,pc[1]-16.7).rect(21,10).extrude(15)).union(P(-T-JL-PCB-9.8-6).center(ju,pc[1]+18.8).rect(18,6).extrude(15.8))
clips=[]
for i,(u,v) in enumerate(C):
    q=clip if v<dv else clip.rotate((0,0,0),(0,0,1),180)
    lp=cq.Plane(origin=tuple(pl.toWorldCoords((u,v,-T-CL-3)).toTuple()),xDir=(1,0,0),normal=(0,-sa,ca))
    clips.append(cq.Workplane(obj=q.val().moved(cq.Location(lp))))
def vol(a,b):
    r=a.intersect(b); return round(sum(s.Volume() for s in r.solids().vals()),2)
if __name__=='__main__':
    print('vonkajsie',W,round(D,1),round(HB,1),'telesa',shell.solids().size(),bottom.solids().size(),shell.val().isValid(),bottom.val().isValid())
    for n,o in(('displej',disp),('joystick',joyb)):
        print(n,'x skelet',vol(shell,o),'x dno',vol(bottom,o),'x prichytky',[vol(c,o) for c in clips])
    print('displej x joystick',vol(disp,joyb),'dno x skelet',vol(shell,bottom),'prichytky x skelet',[vol(c,shell) for c in clips],'x joystick',[vol(c,joyb) for c in clips])
    print('min z',round(disp.val().BoundingBox().zmin,1),round(joyb.val().BoundingBox().zmin,1))
    o=os.path.join(os.path.dirname(os.path.abspath(__file__)),'')
    a=cq.Assembly(name='pult')
    for n,s,c in[('skelet',shell,'gray30'),('dno',bottom,'gray50'),('displej-atrapa',disp,'green'),('joystick-atrapa',joyb,'red')]+[(f'prichytka{i+1}',c,'orange') for i,c in enumerate(clips)]: a.add(s,name=n,color=cq.Color(c))
    a.export(o+'pult-zostava.step')
    pr=shell.rotate((0,0,0),(1,0,0),180-A); b=pr.val().BoundingBox(); pr=pr.translate((-b.xmin,-b.ymin,-b.zmin))
    for n,s in(('skelet',pr),('dno',bottom),('prichytka-4x',clip)): cq.exporters.export(s,o+n+'.stl',tolerance=.05,angularTolerance=.2); 
