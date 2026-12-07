# Changelog

## 0.4.0-dev — reconstruction

- Reworked repository documentation and GitHub Actions build workflow.
- Added colored console line rendering and the `Riven@admin -$_` prompt.
- Added RAM-backed `touch` and `whoami` commands.
- Added a safe, non-writing `install.riv --true` preview.
- Added an explicitly limited Pascal-to-RIV bootstrap translator for literal `writeln` statements.
- Added basic Shift handling for alphabetic input.
- Added architecture, roadmap, contribution, and security documentation.

This is a development snapshot, not a stable release. It has passed a freestanding C syntax check against a minimal local Limine API stub, but the full Limine ISO build and hardware boot have not been verified in this environment.
