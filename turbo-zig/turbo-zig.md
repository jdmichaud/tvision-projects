The purpose of this project is to implement Turbo Zig, the Zig version of the
suite of Borland tools from the 90s: Turbo Pasca, Turbo C, etc...

Turbo Zig must use tvision-zig as its GUI element. Turbo Zig will behave more or
less the same way as Turbo Pascal and will rely on zig to power it. The "project"
file will be the `build.zig` file used in any zig project to drive the compilation.

## Zig project management

Regarding project configuration, everything is based on `build.zig`. For this
I see two different viable approaches:
1. Custom build runner — Zig's build system has a two-phase architecture:
   configure (evaluate build.zig to produce a Build graph) then execute (run the
   graph). The --build-runner flag lets you substitute a custom runner. You
   could write one that serializes the graph to JSON — all the Compile steps,
   their source files, include paths, linked libraries, install artifacts, etc.
   — without actually building anything.
2. Instrument the std.Build API — Since the build system is a Zig library, you
   could theoretically provide a modified std.Build that records everything.
   Like a "tracing allocator" but for build steps.

Let me know what you think is the most viable long term in term of stability.
Keep in mind that we also might want to change that `build.zig` which means that
this work is akin as a form of serialization/deserialization.

Please research this part in a sub agent to have a better understanding of what
to do and how.

## UI

The UI shall be based on tvision-zig (in this folder). tvision might not yet be
ready so if you find any limitation, please let me know and I'll fix them for
you.

The purpose is to follow the Turbo Pascal UI. The following menu are present (&
indicate the shortcut letter):
- File
  - &Load (F3)
  - &New
  - &Save (F2)
  - &Save all
  - &OS Shell
  - &Quit (Alt-X)
- Run
  - &Run (Ctrl-F9)
  - &Program Reset (F2)
  - &Go to Cursor (F4)
  - &Trace Into (F7)
  - &Step Over (F8)
  - &User Screen (Alf-F5)
- Compile
  - &Compile (Alt-F9)
  - &Make (F9)
- Options
  - &Compiler
  - &Linker
  - &Environment
  - &Directories
  - &Parameters
- Debug
  - &Evaluate (Ctrl-F4)
  - &Call Stack (Ctrl-F3)
  - &Find Procedure (Ctrl-P)
- Break/Watch
  - &Add Watch (Ctrl-F7)
  - &Delete Watch
  - &Edit Watch
  - &Remove All Watches
  ------
  - &Toggle Breakpoint (Ctrl-F8)
  - &Clear All Breakpoint
  - &View Next Breakpoint

In the status line.
- F1-Help
- F2-Zoom
- F6-Switch
- F7-Trace
- F8-Step
- F9-Make
- F10-Menu

The status line shall contain:
- The "Num" indicator to indicate if we have activated the numerical keys
- The line and column of the cursor.

Please research the Turbo Pascal Manual in this folder for more information on
what all those commands do using a sub agent.

## Compiling

Like in Turbo Pascal, a popup will display the current progress of the compilation
indicating the memory being used and the free memory. The feedback can be provided
by the progress IPC mechanism implemented in zig:
https://andrewkelley.me/post/zig-new-cli-progress-bar-explained.html. Briefly
this is how it works:
  - Parent creates a non-blocking pipe, passes the write end as a 4th fd (after
    stdin/stdout/stderr)
  - Sets ZIG_PROGRESS=<fd> in the child's environment
  - Child writes a binary message (1 byte node count, 48 bytes per node with
    completed/total/name, 1 byte per node for parent edge)
  - Messages capped at 4096 bytes (one page) for atomic pipe writes
  - Non-blocking: if the pipe is full, the child drops the message — next write
    has fresh data
  - All zig ecosystem tools participate cooperatively in this protocol


## Debugging

We need live debugging using gdb machine interface. Like in Turbo Pascal, a
indicator will show the next line to be executed and debug action (step by step, 
step into, etc.) can be executed. A watch window will open when adding a watch.
A "memory" window can also be open to see the content of memory in hexadecimal.

Please research this part in order to know what need to be done in a sub agent.

## General instruction

You should rely on tests a lot. Every feature should be tested. In order to test
you can get inspiration from `tvision-zig/test/README.md`.

Do not use files from tvision-zig directly, add it as dependency. Eventually,
these folder will be independent project and the transition should be as easy
as possible.

In case you find an issue with tvision-zig, please do not take any initiative.
Write the problem in ISSUES.md and it will be treated offline.

## Conclusion

Prepare a plan. Write this plan to PLAN.md.