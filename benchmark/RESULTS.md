## v1.1.0 vs v1.0.1 — paired design

Two binaries run alternately; the median of the per-pair differences is
reported. 8 pairs per phase.

| phase  | v1.0.1 | v1.1.0 | median paired diff | pairs favouring v1.1.0 |
|--------|--------|--------|--------------------|------------------------|
| eval   | 83.8   | 83.4   | **-0.2 ns** (-0.2%) | 5 of 8, both signs |
| sample | 82.3   | 79.25  | **-3.15 ns** (-3.8%) | **8 of 8** |

`eval`: no measurable change. Removing the per-node std::optional from the
evaluator bought nothing. The branch was perfectly predicted and
std::optional<double> is trivially copyable and returned in registers, so
neither cost what the original estimate assumed. Tshree successive estimates
were 65%, then ~5%, then ~0%; each improvement in method shrank the effect,
which is the signature of an effect that was never there.

`sample`: a real 3.8%, with every pair in the same direction and the spread
of the differences never reaching zero. Both phases run in the same two
binaries, so no machine-wide explanation can move one and not the other.
What differs is the inner loop of Muestreo::muestrear, which lost a branch
per point, an optional to dereference, and one of its two push_back sites.

Caveat: 3.15 ns is about ten cycles, more than a predicted branch should
cost, so the branch is probably not the whole story. And a paired design
cancels drift over time but not fixed differences between two separately
compiled binaries, so an incidental code-layout contribution cannot be ruled
out from these numbers alone.

## v1.2.0
After migrating to the IR design and replacing the AST, 
the same benchmark was executed again, 20 times in a row.

phase | median | best | worst |
parse | 1558.65|1485.9| 1892.5|
eval  | 88.8   | 86.1 | 104.9 |
sample| 45.95  | 44.8 | 54.6  |

After analysing the results, we can see that, compared to the initial versions, eval is around 5 ns/op slower.
This is not surprising, as building the IR introduces a measurable overhead, which was indeed expected.

Sample, on the other hand, has been almost twice as fast. As profiling showed, 
traversing the AST was considerably expensive, so switching to the IR turned out to be a significant improvement.

After profiling more thoroughly, I realised that malloc and free operations were still a bottleneck during 

The problem was that eval(double x) had to allocate a stack of doubles on every call. Across several million evaluations, these allocations quickly added up.

To address this, I introduced a new overload:
eval(double x, double* stack)

This allows the caller to provide a preallocated buffer of the required size. The required buffer size is also exposed through the public programDepth() method.

Finally, after implementing the new API, the v1.1.2 benchmark showed the following improvement in eval:

phase | median | best | worst |
eval  | 50.3   | 49.6 | 57.0  |

that's roughly a 43.4% improvement, for each eval call

So, eval has also seen a significant performance improvement. The overhead introduced by building the IR is still noticeable, but its impact is now much smaller than it initially appeared.
### eval(double) with a stack-local buffer (estimated, not measured)

eval(double x) now uses a local std::array<double, 32>`as its workspace
when programDepth() is at most 32, and falls back to the heap only for
deeper programs. Depth here is the height of the operand stack, not the
nesting of the source text, so practically every expression takes the local path.

Estimate: removing the per-call allocation gave a 43.4% improvement when
measured with eval(double x, double* stack). The new path removes the same
allocation, so 43.4% is an upper bound; the real gain should be slightly
lower because of the size check and the buffer setup. That figure comes from
the expression and machine used in that earlier measurement, and programs
deeper than 32 see no gain. Not re-measured for this change; to confirm, run
fp_benchmark in Release before and after on the same machine.