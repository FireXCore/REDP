"""Boundary cases for growth, replay, and Python API validation."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from redp import Engine, NamespacedPlan

engine = Engine()
key = bytes(range(32))
n = 32769
for frozen in (0, n - 1, n):
    with engine.initial(key, 'edge-fixture', n) as base:
        with base.expand(n, frozen) as grown:
            with engine.initial(key, 'edge-fixture', n) as replay:
                with replay.expand(n, frozen) as other:
                    old_rank = 0
                    seen = set()
                    for i in range(2*n):
                        x = grown.at(i)
                        assert 0 <= x < 2*n and x not in seen
                        seen.add(x)
                        assert grown.rank(x) == i and other.at(i) == x
                        if i < frozen:
                            assert base.at(i) == x
                        if x < n:
                            assert base.rank(x) == old_rank
                            old_rank += 1
                    assert old_rank == n
                    for bad in (-1, 2*n):
                        for op in (grown.at, grown.rank):
                            try:
                                op(bad)
                            except ValueError:
                                pass
                            else:
                                raise AssertionError('out-of-range query accepted')
                    for bad_slot in (-1, 2**32):
                        try:
                            NamespacedPlan(grown, bad_slot)
                        except ValueError:
                            pass
                        else:
                            raise AssertionError('invalid slot accepted')
    print(f'PASS frozen={frozen} full_domain={2*n} replay/inverse/order/range')
