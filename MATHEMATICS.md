# Mathematical model and proof boundaries

## Definition

Let P be a permutation of [0,n), Q an independent fixed-domain permutation of [0,m), and f the number of frozen ranks, 0 ≤ f ≤ n. The new domain is [0,n+m). Keep P(0),...,P(f−1) unchanged. Interleave the ordered tail P(f),...,P(n−1) with n+Q(0),...,n+Q(m−1), preserving order within each list. Repeat recursively for subsequent expansions, never decreasing the frozen count.

## Theorems (structural, conditional on valid leaf permutations)

**Bijection.** The old and new value sets are disjoint and together exhaust the enlarged interval. Each item occurs once in its own list and the interleaving consumes each item once. Consequently each enlarged-domain item has exactly one rank. Induction proves this for any finite sequence of valid growth operations.

**Prefix and order preservation.** The frozen prefix is copied exactly. The tail interleaving preserves old and new subsequence order, so the entire old permutation remains in its previous relative order. Induction proves preservation of all previously frozen ranks across valid subsequent expansions.

**Inverse.** For each recursive split, compute the counts of old and new items in the left subtree. Forward lookup selects a subtree by rank and subtracts its left length when moving right. Inverse lookup selects a subtree by the rank within the relevant cohort and adds the left length when moving right. The same deterministic split counts reconstruct the same path; base cases are inverses of the leaf permutation or the identity within a single cohort. Therefore rank(at(i))=i, and at(rank(x))=x, for valid inputs.

## Ideal interleaving distribution

For a old and b new items, let L=floor((a+b)/2). The count X of old items in the left half satisfies

P(X=x) = C(a,x) C(b,L−x) / C(a+b,L).

The implemented ideal sampler draws L items without replacement from an urn, drawing old with probability a/(a+b) and decrementing the selected count. Independent uniform bounded draws give the hypergeometric distribution above. Conditional on X, recursively choose the left and right interleavings uniformly and independently. For any fixed admissible complete interleaving with left count x, its probability is

[C(a,x) C(b,L−x) / C(a+b,L)] / [C(L,x) C(a+b−L,a−x)] = 1/C(a+b,a),

by the factorial identity. The degenerate cases a=0 or b=0 have one interleaving. Induction proves exact uniformity over the admissible interleavings **in the ideal model**, conditional on the cohort orders. This is not uniformity over all enlarged-domain permutations.

For a bound r ≤ 2^32−1, take uniform U from [0,2^32), reject U ≥ floor(2^32/r)r, and return U mod r. Each residue then has the same number of accepted preimages. No modulo bias exists under the independent uniform draw model. Concrete AES outputs are deterministic and only computationally modeled as pseudorandom; exact uniformity is not asserted for a fixed finite key space.

## Concrete construction and conditional security limits

The implementation derives 32-byte context-specific values via HKDF-SHA-256 (one expansion block), using length-prefixed context and purpose labels, generation, prior domain offset, added leaf size and frozen count. ALF receives separate 128-bit key/tweak components. Merge sampling uses AES-256 applied to distinct 128-bit blocks (64-bit binary tree path, 64-bit block counter) under the merge key. Repeated queries deliberately replay the same logical stream. This is a deterministic counter-block construction, not a claim of certification as a NIST DRBG or a general encryption mode. RFC 5869: https://www.rfc-editor.org/rfc/rfc5869 ; AES counter-block background: https://csrc.nist.gov/pubs/sp/800/38/a/final .

An eventual hybrid argument would need to replace derived context keys with independent ideal keys, replace ALF leaves with ideal permutations under the actual ALF security definition, and replace distinct AES counter-block outputs with ideal draws. The AES permutation-to-function switch introduces a birthday-bound term depending on the number of distinct blocks queried under each key. Quantifying that term, ALF's multi-context advantage, adaptive growth, side channels and state exposure is outstanding. This document proves no concrete security bound for REDP as a whole.

The appropriate ideal experiment must expose the same permitted leakage: domain and growth history as applicable, frozen prefix, and within-cohort order constraints. An observer who knows cohort boundaries can distinguish some growth histories from a fresh uniform permutation of the enlarged domain. A small output domain limits guessing resistance independently of key length. No claim that issued values hide vendor volume, that unrelated contexts never collide, or that an attacker cannot infer relationships is warranted by these proofs or by benchmark success.

## Operational boundary

Deterministic permutation uniqueness applies to distinct ranks in a valid plan. Preventing rank reuse across concurrent document creation, restore, failover, or rollback requires durable external state and allocation policy. If every state copy can be rolled back without an independent witness, the permutation alone cannot detect replay. Stable document identifiers, domain separation between unrelated allocations, formatting, global uniqueness and issuance governance are intentionally outside this core.

## Optional internal global namespace

Assign each independent allocation a unique, immutable unsigned 32-bit slot s. Do not recycle slots. For a valid local REDP value x, define G(s,x)=2^32 s+x. The low 32 bits recover x; the high 32 bits recover s. If G(s,x)=G(t,y), quotient and remainder on division by 2^32 give s=t and x=y. Combined with local REDP bijectivity, distinct ranks within one valid allocation and distinct slots across allocations cannot collide. Growing a plan preserves its frozen prefix under the same immutable slot. No changes to ALF, HKDF, AES, or interleaving are required. The unsigned 64-bit result is an internal identifier; it is not a vendor-anonymity mechanism and must not be interpreted as an anonymous external identifier. Slot uniqueness and non-reuse, canonical growth history, and durable rank allocation are external prerequisites. The numeric output can exceed signed 64-bit ranges; storage/serialization must account for that. The current adapter still limits each local plan to 2^32−1 values, not an unbounded domain.

## Security definition: history-conditioned ideal experiment

For a fixed, valid growth schedule, and a bounded query workload, compare real outputs to an ideal construction with independent uniform leaf permutations and independent uniform admissible interleavings, using the same frozen ranks, public domain boundaries and within-cohort order constraints. If global IDs are exposed, slots are also public leakage. Both experiments provide identical forward/inverse query interfaces. This does not require indistinguishability from a fresh uniform permutation over the enlarged domain. For example, if f old ranks remain frozen after expansion from n to n+m, those f output values necessarily belong to the old range. A fresh uniform permutation has that property with probability C(n,f)/C(n+m,f). Thus even without a weakness in the primitive, an unconditional fresh-permutation comparison is the wrong security target.

A conditional hybrid outline for fixed schedules is to replace the derived keys by independent keys, then replace ALF leaf permutations by ideal permutations under an explicitly suitable multi-instance/tweak security assumption, and finally replace AES counter-block streams by ideal uniform independent blocks. Under these assumptions, a triangle-inequality bound has the form Adv_REDP <= Adv_KDF + Adv_ALF,multi + sum_j (Adv_AES,j + q_j(q_j-1)/2^129), with q_j the number of distinct 128-bit input blocks observed or computed under merge key j. Replayed identical inputs must receive the same outputs in both experiments. The permutation/function switching term is conditional on a bounded workload; rejection sampling consumes a variable number of blocks, so any imposed cutoff or exceptional abort needs separate treatment. Under ideal independent streams the previously proved urn sampler yields uniform admissible interleavings. This is a proof outline, not a verified instantiation or a numerical security claim: the appropriate ALF assumptions, KDF security model, query budgets, adaptive growth, operational exposure and side channels remain unvalidated. The public namespace mapping supplies no additional secrecy.
