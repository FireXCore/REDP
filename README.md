# REDP

Recursive Elastic Domain Permutation · Version 1.0.0

REDP is a research implementation of a keyed permutation over an incrementally extended integer domain. An expansion preserves a frozen prefix and the relative order of existing values, while retaining forward and inverse lookup. A fixed-domain ALF permutation supplies each new interval; HKDF-SHA-256 and deterministic AES counter-block sampling supply the merge decisions.

The structural properties hold for valid leaf permutations and a consistent growth history. The construction is not an independently reviewed cryptographic primitive or a production identifier issuer.

## Build and test

Requirements: Linux x86-64, a CPU supporting the vector and AES instructions used by the ALF reference code, GCC with C++17 support, OpenSSL development headers, and Python 3.

```sh
bash reproduce.sh 2 1   # quick run, two independent contexts
bash reproduce.sh 500 4 # full benchmark
python3 tests/edges.py
bash tests/security/run.sh .
```

The build script checks 233 upstream known-answer vectors, compiles the native library, runs the Python binding tests, and checks permutation properties. The full benchmark uses four workers with independent plans. The security workload instruments a separate copy of the source; it does not change the normal build.

## Example

```python
from redp import Engine

engine = Engine()
key = bytes(range(32))  # public test fixture, never a deployment key
with engine.initial(key, 'example', 33334) as base:
    with base.expand(33333, issued=10000) as expanded:
        x = expanded.at(10001)
        assert expanded.rank(x) == 10001
        assert expanded.at(9999) == base.at(9999)
```

An optional `NamespacedPlan` encodes a caller-assigned immutable 32-bit slot and a local value into a reversible unsigned 64-bit identifier. Global uniqueness requires unique slots and non-reused ranks. The slot is visible in the encoding; this is not an anonymity feature.

## Reproduced results

The full benchmark enumerates 500 independent contexts, each with a final domain of 100,000 values. Two expansions freeze 10,000 and 40,000 ranks respectively.

| Check | Observed result |
| --- | ---: |
| ALF reference vectors | 233/233 |
| Final-domain forward/inverse checks | 50,000,000 |
| Distinct internal namespaced IDs | 50,000,000 |
| Duplicate namespaced IDs | 0 |
| Frozen-prefix checks | 25,000,000 |
| Relative-order checks | 83,333,500 |
| Boundary-case forward/inverse and replay checks | 196,614 |
| Separate instrumented workload inverse checks | 1,600,000 |
| Full benchmark wall time (recorded reproduction) | 21.412 s |

See [raw reproduction logs](evidence/reproduction/) and the [benchmark source](tests/benchmark.cpp). Timing is specific to the recorded environment. No concurrent durable issuance, production throughput or cryptographic security guarantee is established by these tests.

## Design and limitations

- [Mathematical specification](MATHEMATICS.md): bijection, prefix and order preservation, inverse mapping, and ideal interleaving distribution.
- [Security analysis](docs/SECURITY-ANALYSIS.md): conditional security model, workload measurements and limitations.
- [Third-party provenance](THIRD-PARTY-NOTICES.md): upstream ALF and build dependencies.

Each leaf must contain at least 32,769 values; the adapter limits the total domain to 2^32−1. Cached merges use linear space per growth stage. Uncached queries can take linear work per stage. Plans and their ancestors share mutable state; callers must serialize access. Durable rank allocation, recovery fencing, key management and external formatting are not implemented. The growth history constrains output distributions; the construction does not behave like a fresh uniform permutation over the entire expanded domain. Independent security and portability reviews remain open.

## License

REDP is released under the [MIT License](LICENSE). The bundled ALF reference implementation retains its separate [MIT license](vendor/alf/LICENSE) and original copyright notice. See [third-party notices](THIRD-PARTY-NOTICES.md).
