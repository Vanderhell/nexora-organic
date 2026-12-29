<!-- SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 -->

# Validation — nexora-organic

## Local validation results (2026-11-30)

**GCC 16.2.0 / CMake 4.4 / Ninja on Windows:** production-only build PASS; production regression test PASS (1/1), including its existing deterministic comparison and boundary assertions. Examples PASS (2/2). The two long historical campaigns (million-step profiles and ten 100,000-round seeds) remain available through the research target. That unguarded target compiled successfully with `NEXORA_BUILD_RESEARCH=ON`; it was not executed.

**Clang 22.1.8:** strict C11 test/examples build and link PASS for Windows GNU target `x86_64-w64-windows-gnu` using MSYS2 UCRT sysroot and LLD. Examples PASS (2/2). This is not an MSVC result.

**MSVC:** NOT TESTED; `cl.exe` unavailable. **ASan/UBSan:** NOT TESTED; the local MinGW compiler lacks `libasan` and `libubsan` link runtimes. **Hardware:** NOT RUN; no hardware accessed.

## Historical evidence

Retained host records report PASS and hardware evidence is partial. A workload-specific positive result applies to one experimental mechanism. These retained records document earlier campaigns, not the current host regression. Hardware evidence is project-specific and does not establish universal MCU compatibility.

## Platform classification

| Platform | Status | Scope |
|---|---|---|
| Windows host, GCC UCRT | VERIFIED | Fresh production/test/example build; regression scope above |
| Windows host, Clang Windows GNU | VERIFIED | Fresh build/link and example execution |
| MSVC | NOT TESTED | Compiler unavailable |
| Xtensa GCC | CROSS-COMPILED / historical only | No new device execution |
| Other MCUs | NOT TESTED | No universal compatibility claim |
