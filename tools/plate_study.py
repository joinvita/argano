# SPDX-License-Identifier: GPL-3.0-only
"""Comparative solid FEA, N and mm. Experimental geometry only."""
from pathlib import Path
import argparse
import gmsh as g
import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import splu

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'v0/preliminary/plate-study'
occ = g.model.occ
BOLTS = [(x,z) for x in (-142,95) for z in (-48,20)]
CLAMP = [(x,z) for x in (-50,50) for z in (-60,40)]


def pocket(x, y, z, width, depth, height):
    box = occ.addBox(x,y,z,width,depth,height)
    occ.synchronize()
    faces = [e for _,e in g.model.getBoundary([(3,box)], recursive=False, oriented=False)]
    lines = set()
    for face in faces:
        for _,e in g.model.getBoundary([(2,face)], oriented=False):
            b = occ.getBoundingBox(1,e)
            if b[4]-b[1] > depth-.01:
                lines.add(e)
    return occ.fillet([box],sorted(lines),[10])


def geometry(part, variant):
    g.clear()
    shape = occ.importShapes(str(ROOT/f'v0/made-parts/{part}_plate.step'))
    if variant != 'original':
        if part == 'back':
            tools = pocket(-384,46,-55,225,11,92)
        else:
            tools = pocket(-122,-60,-56,74,19,92)+pocket(48,-60,-56,33,19,92)
        shape = occ.cut(shape,tools)[0]
        if variant in ('ribbed','flanged'):
            if variant == 'ribbed' and part == 'back':
                ribs = [(3,occ.addBox(-380,59,z,317,18,4)) for z in (-70,46)]
            elif variant == 'ribbed':
                ribs = [(3,occ.addBox(x,-60,z,w,32,5))
                        for x,w in [(-120,77),(43,42)] for z in (-51,-17,18)]
            if variant == 'flanged':
                if part == 'front':
                    ribs = [(3,occ.addBox(x,-60,z,w,38,6))
                            for x,w in [(-129,89),(40,46)] for z in (-55,22)]
                    ribs += [(3,occ.addBox(x,-42,z,w,20,6))
                             for x,w in [(-129,89),(40,46)] for z in (-61,28)]
                else:
                    ribs = [(3,occ.addBox(-380,59,z,332,22,4)) for z in (-71,47)]
            shape = occ.fuse(shape,ribs)[0]
    occ.synchronize()
    assert len(shape)==1 and g.model.getEntities(3)==shape
    return occ.getMass(*shape[0])*2.7e-6


def mesh(size):
    for option,value in [('Mesh.MeshSizeMax',size),('Mesh.MeshSizeMin',size/4),
                         ('Mesh.MeshSizeFromCurvature',14),('Mesh.MeshSizeExtendFromBoundary',0)]:
        g.option.setNumber(option,value)
    g.model.mesh.generate(3)
    tags,xyz,_ = g.model.mesh.getNodes()
    xyz = xyz.reshape(-1,3)[np.argsort(tags)]
    assert np.array_equal(np.sort(tags),np.arange(1,len(tags)+1))
    cells = g.model.mesh.getElementsByType(4)[1].reshape(-1,4).astype(int)-1
    return xyz,cells


def loads(part, xyz):
    x,y,z = xyz.T
    def holes(positions):
        return [np.abs(np.hypot(x-a,z-b)-4.25)<.01 for a,b in positions]
    fixed = np.logical_or.reduce(holes(BOLTS if part=='front' else CLAMP))
    def distribute(mask):
        assert mask.sum() and not np.any(mask & fixed)
        return mask.astype(float)/mask.sum()
    if part=='front':
        # Reactions on the two seats from a lateral force at y=-114.1.
        seats = np.abs(np.hypot(x,z+21.5)-39)<.01
        a,b = distribute(seats & (y<=-55.99)),distribute(seats & (y>=-52.01))
        lateral = (114.1-47)/14
        force = lateral*a+(1-lateral)*b
        axial = distribute((np.abs(y+56)<.01)&(np.hypot(x,z+21.5)<=39.01))
    else:
        pads = [distribute(mask) for mask in holes(BOLTS)]
        axial = sum(pads)/4
        force = axial
    cases = {}
    for axis in range(3):
        f = np.zeros_like(xyz)
        f[:,axis] = axial if axis==1 else force
        if part=='back' and axis!=1:
            # Transfer the moment from the exit to the frame bolt group.
            arm = np.array([p[axis//2] for p in BOLTS],float)
            arm -= arm.mean()
            f[:,1] = 163.1*sum(a*p for a,p in zip(arm,pads))/(arm@arm)
        if part=='back':
            # Offset between bolt centroid and rope centre, in the x-z plane.
            for j,offset in [(0,23.5),(2,-7.5)]:
                arm = np.array([p[j//2] for p in BOLTS],float)
                arm -= arm.mean()
                f[:,axis] += offset*sum(a*p for a,p in zip(arm,pads))/(arm@arm)
        cases['xyz'[axis]] = f
    if part=='back':
        f = np.zeros_like(xyz)
        f[:,1] = distribute((x < -350)&(np.abs(y-47)<.01))
        cases['tail'] = f
    return ~np.repeat(fixed,3),cases


def solve(part, size):
    xyz,t = mesh(size)
    free, cases = loads(part,xyz)
    # Linear tetrahedra, engineering shear strains.
    xyz4 = xyz[t]
    jac = xyz4[:,1:]-xyz4[:,:1]
    vol = np.linalg.det(jac)/6
    assert vol.min()>0
    inv = np.linalg.inv(jac).transpose(0,2,1)
    grad = np.concatenate((-inv.sum(axis=1,keepdims=True),inv),axis=1)
    B = np.zeros((len(t),6,12))
    for k in range(3):
        B[:,k,k::3] = grad[:,:,k]
        j = (k+1)%3
        B[:,3+k,k::3] = grad[:,:,j]
        B[:,3+k,j::3] = grad[:,:,k]
    E,nu = 69000.,.33
    mu = E/(2*(1+nu))
    C = np.diag([2*mu]*3+[mu]*3)
    C[:3,:3] += 2*mu*nu/(1-2*nu)
    dofs = (3*t[:,:,None]+np.arange(3)).reshape(-1,12)
    Ke = (B.transpose(0,2,1)@C@B)*vol[:,None,None]
    K = coo_matrix((Ke.ravel(),(np.repeat(dofs,12,axis=1).ravel(),np.tile(dofs,(1,12)).ravel())),
                   shape=(xyz.size,xyz.size)).tocsc()
    lu = splu(K[free][:,free],permc_spec='COLAMD',diag_pivot_thresh=0)
    for name,F in cases.items():
        f = F.ravel()*(100 if name=='tail' else 264*9.80665)
        u = np.zeros_like(f)
        u[free] = lu.solve(f[free])
        assert np.linalg.norm((K@u-f)[free])<1e-5
        s = (C@B@u[dofs][:,:,None])[:,:,0]
        vm = np.sqrt(.5*((s[:,:3]-np.roll(s[:,:3],1,axis=1))**2).sum(axis=1)+3*(s[:,3:]**2).sum(axis=1))
        order = np.argsort(vm)
        p99 = vm[order[np.searchsorted(np.cumsum(vol[order]),.99*vol.sum())]]
        yield name,len(t),np.linalg.norm(u.reshape(-1,3),axis=1).max(),f@u,p99,vm.max()


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--export',action='store_true')
    parser.add_argument('--size',type=float,default=6)
    parser.add_argument('--design',choices=['original','pocket','ribbed','flanged'])
    parser.add_argument('--part', choices=['front','back'])
    args = parser.parse_args()
    g.initialize([])
    g.option.setNumber('General.Terminal',0)
    g.option.setNumber('General.NumThreads',1)
    print('part,design,mm,kg,case,tets,max_mm,compliance_Nmm,p99_MPa,peak_MPa')
    for part in ('front','back'):
        if args.part and args.part != part:
            continue
        for variant in ('original','pocket','ribbed','flanged'):
            if args.design and args.design != variant:
                continue
            kg = geometry(part,variant)
            if args.export and variant != 'original':
                OUT.mkdir(parents=True,exist_ok=True)
                g.write(str(OUT/f'{part}-{variant}.step'))
            for name,n,*values in solve(part,args.size):
                print(part,variant,args.size,round(kg,5),name,n,*[round(x,6) for x in values],sep=',',flush=True)
    g.finalize()
