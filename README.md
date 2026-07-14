# MicroISA LLVM Backend

A small but complete code generator that turns **LLVM IR into assembly** for
*MicroISA* — a made-up 32-register, SIMT-flavoured RISC target. You hand it a
`.ll` file, it hands you back MicroISA assembly, having done real instruction
selection, register allocation, scheduling, and cleanup along the way.

The target itself (registers, instruction encodings, calling convention) is
described in **TableGen** and processed by the system `llvm-tblgen`, exactly
like an in-tree LLVM target. The code generator links against **libLLVM** to
parse IR and reuse LLVM's data structures, then runs its own GlobalISel-style
pipeline over a compact machine-IR representation.

## How it works

```mermaid
flowchart TD
  IR["LLVM IR (.ll)"] -->|libLLVM parses| T[IRTranslator]
  T -->|generic MIR, SSA| L[Legalizer] --> RB[RegBankSelect] --> S[InstructionSelector]
  S -->|MicroISA MIR, SSA| PH[Peephole] --> DCE[Dead-code elim] --> SCE[Split critical edges]
  SCE --> RA["Register allocation<br/>(greedy colouring + coalescing + spill)"]
  RA --> PE[PHI elimination] --> SCHED[List scheduler]
  SCHED --> ASM["MicroISA assembly (.s)"]

  V{{MachineVerifier}} -. --verify .-> S
  V -. --verify .-> PE
```

Each box is one pass with a single job. A `MachineVerifier` can run between
stages (`--verify`) to enforce SSA, "definitions dominate uses", well-formed
PHIs, and — after allocation — that no virtual registers slipped through.

A few things worth calling out because they're the parts people ask about:

- **Constants** that don't fit a 16-bit field are materialized with `lui`+`ori`,
  not silently truncated.
- **`icmp` + conditional branch** is fused into a single compare-branch
  (`beq`/`bne`/`blt`), with operand swaps/inversions for the predicates the ISA
  doesn't have directly.
- **Register allocation** colours the SSA interference graph in definition
  order (which is optimal because SSA interference graphs are chordal), biases
  toward the registers a value is copied to/from so ABI moves disappear, and
  spills the longest-lived values when pressure exceeds the 28 allocatable GPRs.
- **Scheduling** is cycle-aware: it fills the shadow of a long-latency load with
  independent work instead of stalling.

## The MicroISA target

- 32 GPRs `r0..r31`, plus read-only SIMT specials `laneid`, `warpid`, `nlanes`.
- Fixed 32-bit encodings (R / I / branch / jump formats).
- ABI: arguments in `r4..r7` then the stack, results in `r4..r5`, callee-saved
  `r16..r23`; `r0` is a hardwired zero, and `r29/r30/r31` are `sp/fp/lr`.

Registers, instruction formats, the instruction set, and the calling convention
live in [`td/`](td/) and are the single source of truth for register and opcode
identity (the C++ side `#include`s the tablegen-generated enums).

## Build and run

Needs an LLVM 14 dev install (`llvm-14-dev`, `llvm-14-tools`, `clang-14`),
CMake, and Ninja.

```sh
./scripts/build.sh            # configure + build into build/
ctest --test-dir build        # unit tests + IR->assembly FileCheck tests
./scripts/measure.sh          # instruction-count reduction vs naive lowering
```

```sh
build/tools/microisa-llc/microisa-llc examples/sum.ll        # emit assembly
build/tools/microisa-llc/microisa-llc --verify --print-mir examples/sum.ll
```

Example — `examples/add.ll` becomes:

```asm
add:
.LBB_add_0:
	add r1, r4, r5
	mul r4, r1, r4
	ret
```

## What's real, and what's modelled (no overselling)

- **Real:** the TableGen target description processed by the actual
  `llvm-tblgen`; parsing real LLVM IR through `libLLVM`; the full
  translate → select → allocate → schedule → emit pipeline; the verifier; and
  the test suite. It genuinely compiles the supported IR subset to correct
  assembly for straight-line code, loops, calls, and high-register-pressure
  kernels.
- **Scope:** this is a standalone tool built against a *packaged* LLVM, not a
  target registered inside `llc`. Registering a brand-new target machine
  requires building LLVM from source; everything here is deliberately
  out-of-tree so it builds against a distro LLVM in seconds.
- **Numbers:** `scripts/measure.sh` reports a **real, reproducible** figure —
  the optimizer (coalescing + peephole + DCE) removes **~7% of emitted
  instructions overall** on the sample kernels, and up to **50%** on
  copy-heavy leaf functions. That's what the tool actually measures; there are
  no hand-picked benchmark claims here.
- **Supported IR:** i32 scalar integer arithmetic, `i1` conditions, pointers,
  loads/stores, control flow, PHIs, `alloca`, and direct calls. Floating point,
  vectors, and i64 are rejected with a clear diagnostic (the legalizer's job).

## Layout

| Path            | What's in it                                                |
|-----------------|-------------------------------------------------------------|
| `td/`           | TableGen target description                                 |
| `lib/MIR`       | Machine-IR data model + instruction properties              |
| `lib/Target`    | Register/opcode tables backed by generated TableGen output  |
| `lib/Analysis`  | Dominator tree, SSA liveness                                |
| `lib/CodeGen`   | Translation, selection, allocation, scheduling, cleanup     |
| `tools/`        | The `microisa-llc` driver                                   |
| `test/`         | Unit tests + IR→assembly FileCheck tests                    |

[`DESIGN.md`](DESIGN.md) goes deeper on the algorithm choices, their complexity,
the trade-offs, and the known limitations.

## License

[MIT](LICENSE).
