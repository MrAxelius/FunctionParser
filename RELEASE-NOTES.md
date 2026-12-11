

\## Added



\### New public methods



\- \*\*`eval(double x, double \*stack)`\*\*: new overload of `eval`. `stack` is a caller-provided buffer that must hold at least `programDepth()` elements. By avoiding internal memory management, it makes repeated evaluations faster.

\- \*\*`programDepth()`\*\*: new public function that returns the number of elements required by the buffer passed to the new `eval` overload.



The existing `eval(double x)` remains available and unchanged. It is expected to be slower, since it manages memory internally on every call.



\## Changed



\### Internal representation



The internal representation of the expression has been changed from an AST to an opcode-based IR.



Instead of walking the tree and allocating memory for each node on every evaluation, the maximum memory required is now computed at parse time and reused during evaluation. This benefits any workload that evaluates the same expression many times — notably the sample program, which previously performed numerous tree walks per evaluation and now operates on a flat array.



No changes to the existing public API or observable behavior.



\## Roadmap



\### Functionality



The library is expected to grow to support two, and eventually three, variables.



\### Optimizations



Constant folding will be the main line of work for now, as it is the most reasonable next step.



