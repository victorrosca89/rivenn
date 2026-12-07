# Contributing to RIVEN OS

Thanks for helping build RIVEN OS. It is experimental kernel software; please keep changes focused and document their actual verification level.

## Before opening a pull request

- Explain the problem and the architectural layer being changed.
- Distinguish implemented behavior from future work in documentation.
- Do not claim hardware support based only on a successful compile.
- Avoid destructive storage operations. The current installer must remain a non-writing preview.
- Keep the freestanding kernel free of hosted C library assumptions.
- Run the GitHub Actions ISO build and report whether it passed.

## Kernel safety

Changes involving memory management, boot protocol structures, interrupts, storage, or DMA require careful review. Never enable disk writes by default. Destructive operations must eventually require explicit device identity, a clear confirmation step, and a tested failure/recovery strategy.
