#!/usr/bin/env python3
"""How much the lock of arm.py holds: small cubes, linear elasticity, one force on each part. python3 strength.py [case ...]

Matte PLA from a printer (maker's sheet): 32 MPa along the layers, 25 across them (there y). Steps of the cubes make single peaks too high, so the
hardest 0.5 % are left out. It knows nothing of blows, age and bad layers: keep a reserve of 2 at least."""
import sys
sys.dont_write_bytecode = True
import numpy as np
import arm as a
import smooth as s
import drop as d
E, NU, ALONG, ACROSS = 2500., .35, 32., 25.

def brick(h):                            # stiffness of one cube with eight corners, and its strain in the middle
    lam, mu = E * NU / (1 + NU) / (1 - 2 * NU), E / 2 / (1 + NU); D = np.diag([lam + 2 * mu] * 3 + [mu] * 3); D[:3, :3] += lam * (1 - np.eye(3))
    c = np.array([(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]) * 2 - 1
    def B(q):
        g = np.stack([c[:, i] * np.prod([1 + q[j] * c[:, j] for j in range(3) if j != i], 0) / 8 for i in range(3)], 1) * 2 / h; b = np.zeros((6, 24))
        for n in range(8): x, y, z = g[n]; b[:, 3 * n:3 * n + 3] = [[x, 0, 0], [0, y, 0], [0, 0, z], [y, x, 0], [0, z, y], [z, 0, x]]
        return b
    g = 3 ** -.5; return sum(B(q).T @ D @ B(q) for q in c * g) * h ** 3 / 8, D @ B((0, 0, 0))
def solve(f, lo, hi, h, hold, push, force):
    ax = [np.arange(p + h / 2, q, h) for p, q in zip(lo, hi)]; X = np.meshgrid(*ax, indexing='ij'); solid = f(*X) < 0; n = np.array(solid.shape)
    seen = solid & hold(*X, h)                                                                                  # only what hangs together with the held side
    while True:
        g = seen.copy()
        for i in range(3):
            p = np.moveaxis(seen, i, 0); q = np.moveaxis(g, i, 0); q[1:] |= p[:-1]; q[:-1] |= p[1:]
        g &= solid
        if g.sum() == seen.sum(): break
        seen = g
    solid = seen; at = np.argwhere(solid); N = n + 1; corner = np.array([(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)])
    node = ((at[:, None] + corner[None]) @ [N[1] * N[2], N[2], 1]); used, node = np.unique(node, return_inverse=True); node = node.reshape(-1, 8); dof = (node[:, :, None] * 3 + np.arange(3)).reshape(len(at), 24); m = 3 * len(used)
    K, S = brick(h); P = np.array([x[solid] for x in X]); fixed = np.unique(dof[hold(*P, h)]); w = push(*P, h, solid, at); b = np.zeros(m); share = np.asarray(force, float) / w.sum() / 8
    np.add.at(b, dof[w].reshape(-1), np.tile(share, w.sum() * 8)); b[fixed] = 0
    diag = np.bincount(dof.ravel(), np.tile(np.diag(K), len(at)), m); diag[fixed] = 1
    def A(u): v = u.copy(); v[fixed] = 0; r = np.bincount(dof.ravel(), (v[dof] @ K).ravel(), m); r[fixed] = 0; return r
    u, r = np.zeros(m), b.copy(); z = r / diag; q = z.copy(); rz = r @ z; first = np.sqrt(b @ b)
    for step in range(4000):
        t = A(q); k = rz / (q @ t); u += k * q; r -= k * t
        if np.sqrt(r @ r) < 1e-4 * first: break
        z = r / diag; new = r @ z; q = z + new / rz * q; rz = new
    sg = u[dof] @ S.T; T = np.zeros((len(at), 3, 3)); T[:, 0, 0], T[:, 1, 1], T[:, 2, 2] = sg[:, 0], sg[:, 1], sg[:, 2]; T[:, 0, 1] = T[:, 1, 0] = sg[:, 3]; T[:, 1, 2] = T[:, 2, 1] = sg[:, 4]; T[:, 0, 2] = T[:, 2, 0] = sg[:, 5]
    top = np.linalg.eigvalsh(T)[:, 2]; free = ~w & ~hold(*P, 3 * h); use = np.maximum(top / ALONG, np.hypot(np.maximum(sg[:, 1], 0), np.hypot(sg[:, 3], sg[:, 4])) / ACROSS) * free; hard = np.quantile(use, .995); worst = P[:, np.argsort(use)[-max(3, len(use) // 200)]]
    return len(at), step, hard, worst, np.abs(u).max(), w.sum()
way = lambda x, y, z: s.eye(x, y, z)[0]
def above(solid, at, k): q = at + [0, 0, k]; q[:, 2] = np.clip(q[:, 2], 0, solid.shape[2] - 1); return ~solid[tuple(q.T)]
CASES = {                                # force: 50 N, about 5 kg, on each part
    'back, block below the pin': (a.back, (8, 6, 8), (24, 25, 23.6), .3, lambda x, y, z, h: (y < 6 + h) | (x < 8 + h), lambda x, y, z, h, so, at: above(so, at, 1) & (way(x, y, z + h) < .1) & (x > 11.3) & (x < 15.3) & (z < 12.5), (0, 0, -50)),
    'front, ear above the pin': (a.front, (8, 6, 4), (27, 26.6, 17.4), .3, lambda x, y, z, h: (y < 6 + h) | (x < 8 + h) | (z < 4 + h), lambda x, y, z, h, so, at: above(so, at, -1) & (way(x, y, z - h) < .1) & (z > 13), (0, 0, 50)),
    'back, tongue below': (a.back, (-22, -57, 11), (22, -26, 23.7), .35, lambda x, y, z, h: y > -26 - h, lambda x, y, z, h, so, at: above(so, at, 1) & (y < -54.3) & (z < 13.2), (0, 0, -100)),
    'front, ledge below': (a.front, (-18, -57, 4), (18, -44, 15.2), .3, lambda x, y, z, h: (y > -44 - h) | (z < 4 + h), lambda x, y, z, h, so, at: above(so, at, -1) & (y > -55.35) & (y < -54.2) & (z > 13) & (z < 14) & (np.abs(x) < 12), (0, 0, 100)),
    'pin': (lambda x, y, z: a.pin(x, y, z), (10.8, 16, 9), (20.5, 23, 13.4), .2, lambda x, y, z, h: (z > 13.3 - 2 * h) & (x > 15.9) & (x < 18.2), lambda x, y, z, h, so, at: above(so, at, -1) & (x > 11.5) & (x < 15.3) & (y > 18.6), (0, 0, 50)),
}
def run(name):
    f, lo, hi, h, hold, push, force = CASES[name]; n, step, hard, at, move, w = solve(f, lo, hi, h, hold, push, force); N = abs(force[2]); print(f'  {name:26s} {N:4.0f} N: uses {100 * hard:4.0f} % of its strength, breaks at about {N / hard / 9.81:5.1f} kg; weakest near {np.round(at, 1).tolist()}; bends {move:.2f} mm ({n} cubes, {step} steps, {w} pushed)', flush=True)
if __name__ == '__main__':
    from multiprocessing import get_context
    with get_context('fork').Pool(4) as pool: pool.map(run, [n for n in CASES if len(sys.argv) < 2 or any(q in n for q in sys.argv[1:])], 1)
