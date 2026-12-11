import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from redp import Engine
eng = Engine()
key = bytes(range(32)) # public test fixture only
with eng.initial(key, 'synthetic-A', 32769) as p, eng.initial(key, 'synthetic-B', 32769) as q, eng.initial(key, 'synthetic-A', 32769) as clone:
    with p.expand(32769, 10000) as a, clone.expand(32769, 10000, False) as b, q.expand(32769, 10000) as c:
        positions = [0, 1, 9999, 10000, 10001, 16384, 32768, 32769, 50000, 65537]
        for i in positions:
            x=a.at(i)
            assert x==b.at(i) and a.rank(x)==b.rank(x)==i
            if i<10000: assert x==p.at(i)
        assert any(a.at(i)!=c.at(i) for i in positions)
        try: a.expand(32769, 9999)
        except RuntimeError: pass
        else: raise AssertionError('issued prefix rollback accepted')
        print('PASS Python binding, cached/uncached equivalence, reproducibility, prefix, context sanity, rejected decreasing frozen count')
from redp import NamespacedPlan
with eng.initial(key, 'slot-A', 32769) as a, eng.initial(key, 'slot-B', 32769) as b:
    with a.expand(32769, 10000) as grown:
        p, q, g = NamespacedPlan(a, 0), NamespacedPlan(b, 1), NamespacedPlan(grown, 0)
        for i in (0, 1, 9999, 10000, 32768):
            assert p.at(i)!=q.at(i)
            assert p.rank(p.at(i))==q.rank(q.at(i))==i
            if i<10000: assert p.at(i)==g.at(i)
        try: p.rank(q.at(0))
        except ValueError: pass
        else: raise AssertionError('cross-slot accepted')
        edge=NamespacedPlan(a, 2**32-1)
        assert edge.rank(edge.at(32768))==32768
        print('PASS namespace binding, disjoint IDs, cross-slot rejection, frozen prefix, uint32 slot edge')
