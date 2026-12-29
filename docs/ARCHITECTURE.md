<!-- SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 -->

# Architecture — nexora-organic

Production target includes only core sources declared in CMake and public headers in `include/`. Tests, benchmarks, and experiments are separate optional targets. Context is caller-owned; private structures remain implementation details unless explicitly public.

Maintains a bounded binary network using local interaction and deterministic organization mechanisms.

See [API reference](API_REFERENCE.md), [contract](CONTRACT.md), and source for state representation and complexity drivers.
