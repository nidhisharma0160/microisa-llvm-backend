# Design notes

This document explains *why* the compiler is built the way it is, what each
piece costs, where the edges are, and the questions that tend to come up.

## Why an out-of-tree tool instead of an `llc` target

A brand-new LLVM target has to be compiled *into* the LLVM libraries: the target
registry, the TableGen'd tables, and the `TargetMachine` are all linked in at
LLVM build time. Registering one therefore means building LLVM from source.

That's a lot of machinery to demonstrate the interesting parts — selection,
allocation, scheduling. So MicroISA is a standalone tool that links a
distro-packaged `libLLVM`, parses IR with it, and runs its own codegen pipeline.
The **target description is still real TableGen** run through the real
`llvm-tblgen`; only the "plug into `llc`" step is skipped. Everything downstream
of IR parsing is implemented here.

## The machine IR

One data model (`lib/MIR`) is used from translation all the way to emission.
`Register` mirrors `llvm::Register` (a physical id, or a virtual index with the
high bit set). Instructions store operands with def/use flags, defs first. Both
generic (pre-selection) and target opcodes flow through the same `MInstr`; they
occupy disjoint numeric ranges so a simple predicate tells them apart.

Blocks hold instructions in a `std::list` so passes can insert and erase without
invalidating references other passes hold.

## Pass by pass

### IRTranslator — `O(instructions)`
Walks each `llvm::Function` in three passes: create blocks and pre-allocate a
vreg for every value (so forward references and loop PHIs resolve), translate
bodies, then wire PHIs. Arguments and returns go through the ABI; constants and
GEPs are materialized on demand. Unsupported constructs (fp, vectors, i64,
indirect calls) set an error and the function is skipped — the honest analogue
of "legalization failed".

**Edge cases handled:** constants that appear as PHI inputs are materialized in
the *predecessor* (not the PHI block); GEPs fold a constant byte offset and
allow one variable index; `alloca` becomes a stack slot addressed by a frame
pseudo.

### Legalizer / RegBankSelect
The type system is uniformly i32/pointer and there's a single GPR bank, so these
are thin: the legalizer is a legality gate (and the natural home for widening/
narrowing if the type system grew), and RegBankSelect confirms the bank. They're
present because they're real stages of this pipeline shape, not because they do
heavy lifting here.

### InstructionSelector — `O(instructions)`
Generic → target opcodes. The parts worth knowing:
- **Constant materialization:** fits in `simm16` → `addi rd, zero, imm`;
  otherwise `lui` + `ori` (two instructions, two vregs, still SSA).
- **Compare-branch fusion:** an `icmp` feeding a single `brcond` becomes a
  compare-branch. Predicates the ISA lacks (`sle`, `sge`) are handled by
  swapping operands and inverting which side is the fall-through.
- **Standalone `icmp`** (result used arithmetically) lowers to `slt`-based
  sequences; `eq`/`ne` go through a subtract-and-test.

### SSA destruction — `O(instructions + edges)`
Critical edges are split first so PHI copies can be placed on single-successor
blocks; then PHIs become copies at the end of each predecessor. Doing this
*after* allocation keeps the whole pipeline in SSA for as long as possible,
which is what makes the allocator simple (see below).

### Register allocation — `O(V·E)` interference, greedy colouring
This is the most interesting pass.

- **Liveness** is computed by a path-based SSA algorithm: each use is traced
  backwards to its (single, dominating) definition; PHI operands count as uses
  at the end of the matching predecessor. Loops terminate via a per-variable
  visited check.
- **Interference** is built by a backwards walk of each block, tracking live
  virtual *and* physical registers so ABI registers at call/return boundaries
  constrain colours correctly. Calls make everything live across them interfere
  with the caller-saved set.
- **Colouring** processes vregs in **definition order**. SSA interference graphs
  are chordal, and definition order is a perfect elimination order, so greedy
  colouring uses exactly `max-pressure` colours — no spurious spills. This is
  the single most important correctness/quality decision in the allocator; an
  arbitrary order (e.g. by degree) is *not* optimal and was the source of a real
  non-termination bug during development.
- **Coalescing** is done by biasing: a value copied to/from a physical register
  prefers that register, so ABI moves collapse to self-moves and vanish.
- **Spilling** picks the *longest-lived* values (highest interference degree) —
  the ones live *through* the pressure point — because spilling a value only
  helps where it isn't being used. Reload temporaries are never re-spilled,
  which guarantees termination.

### List scheduler — `O(region²)` per region
Per call/terminator-delimited region it builds a dependence DAG (RAW/WAR/WAW,
plus conservative "keep memory ops ordered if either is a store"), then does
cycle-aware list scheduling: at each cycle it issues the ready instruction on
the longest critical path, and when everything ready is still waiting on a
producer's latency it advances time. That's what lets an independent `addi`
slide into the shadow of a 3-cycle load.

### Peephole + DCE
Copy propagation through virtual copies and identity folding (`add rd, rs, zero`
→ copy), then dead-code elimination to a fixpoint. On these kernels the
coalescing allocator already removes most copies, so these passes mostly clean
up residue — which is exactly why `measure.sh` attributes the bulk of the
reduction to coalescing rather than overselling the peephole.

## Known limitations (deliberate)

- i32-centric: no fp/vector/i64. The translator rejects them cleanly.
- The unsigned compare predicates aren't selected (the ISA has only signed
  `slt`/`blt`); they'd need `sltu`/`bltu` instructions.
- PHI copies are emitted sequentially per predecessor; a parallel-copy cycle
  (two PHIs swapping registers in the same predecessor) would need a scratch —
  rare for loop-closing PHIs, and documented rather than silently wrong.
- Scheduling is within single-block regions; it doesn't move instructions across
  branches.

## Questions that come up

**Is this really GlobalISel?** It's GlobalISel-*shaped* — the same
IRTranslator → Legalizer → RegBankSelect → Select stages over machine IR — but
implemented here rather than using LLVM's `GISel` classes (those need a
registered target). The concepts and data flow are the same.

**Why greedy colouring instead of linear scan?** Because SSA interference is
chordal, greedy-in-definition-order *is* optimal and is simpler to reason about
than linear scan with live-interval splitting. It also makes the coalescing and
spill heuristics easy to slot in.

**How do you know the output is correct?** The `MachineVerifier` checks SSA and
dominance before allocation and "no vregs" after; the FileCheck tests assert the
shape of the emitted assembly for arithmetic, loops, wide immediates, calls, and
spilling; and the unit tests pin down dominance, liveness, verification, and the
scheduler's latency/ordering behaviour.

**What would it take to make it an `llc` target?** Build LLVM from source, add
`lib/Target/MicroISA`, register the `TargetMachine`, and let the in-tree
GlobalISel passes drive the tablegen'd `InstructionSelect`. The target
description here is already in the right shape for that.
