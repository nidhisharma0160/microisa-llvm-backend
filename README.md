# MicroISA LLVM Backend

An out-of-tree code generator that lowers LLVM IR to assembly for **MicroISA**, a
32-register, SIMT-style RISC target. The target is described in TableGen and
processed by the system `llvm-tblgen`; the code generator links against
`libLLVM` to parse IR and then runs a GlobalISel-style pipeline over a compact
machine-IR representation.

The project is built against a distro LLVM (14.x) rather than a patched LLVM
source tree, so it is a standalone tool (`microisa-llc`) instead of a target
registered inside `llc`. Everything downstream of IR parsing — instruction
selection, register allocation, scheduling, and cleanup — is implemented here.

## Pipeline

```
LLVM IR (.ll)
  │  parseIRFile (libLLVM)
  ▼
IRTranslator ──► Legalizer ──► RegBankSelect ──► InstructionSelector
  │  generic MIR       │  i32-legal MIR    │  banked        │  MicroISA MIR (SSA)
  ▼
Liveness (dominator/SSA) ──► Register Allocation (greedy + spilling)
  ▼
List Scheduler ──► Peephole ──► Dead-Code Elimination ──► AsmPrinter
  ▼
MicroISA assembly (.s)
```

A `MachineVerifier` runs between stages (`--verify`) to enforce SSA, def
dominates use, well-formed PHIs, and, after allocation, the absence of virtual
registers.

## The MicroISA target

- 32 general-purpose registers `r0..r31` plus read-only SIMT specials
  (`laneid`, `warpid`, `nlanes`).
- Fixed 32-bit encodings with R/I/branch/jump formats.
- Integer ABI: arguments in `r4..r7` then the stack, results in `r4..r5`,
  callee-saved `r16..r23`; `r0` is a hardwired zero, `r29/r30/r31` are
  `sp/fp/lr`.

The register file, register classes, instruction set, and calling convention
live in [`td/`](td/) and are the single source of truth for register and opcode
identity.

## Building

Requires an LLVM 14 development install (`llvm-14-dev`, `llvm-14-tools`,
`clang-14`), CMake, and Ninja.

```sh
./scripts/build.sh          # configures and builds into build/
ctest --test-dir build      # runs unit and IR->assembly tests
```

## Usage

```sh
build/tools/microisa-llc/microisa-llc examples/saxpy.ll -o saxpy.s
build/tools/microisa-llc/microisa-llc --verify --print-after-all kernel.ll
```

## Layout

| Path            | Contents                                                    |
|-----------------|-------------------------------------------------------------|
| `td/`           | TableGen target description (registers, instrs, ABI)        |
| `include/`      | Public headers (MIR model, analyses, passes, target)        |
| `lib/MIR`       | Machine-IR data model and instruction properties            |
| `lib/Target`    | Register/opcode tables backed by generated TableGen output  |
| `lib/Analysis`  | Dominator tree, SSA liveness                                |
| `lib/CodeGen`   | Translation, selection, allocation, scheduling, cleanup     |
| `tools/`        | `microisa-llc` driver                                        |
| `test/`         | Unit tests and IR->assembly `FileCheck` tests               |

See [`DESIGN.md`](DESIGN.md) for algorithm choices, complexity, and known
limitations.

## License

[MIT](LICENSE).
