# Workpackage

Goal: Address Envoy issue #46086 by extending RLQS to support percentage/ratio-based quota strategies in addition to existing absolute-count strategies.

Scope:
- Extend the RLQS API to allow expressing quotas as a fraction/percentage of observed request volume.
- Follow existing Envoy conventions for percentage-based APIs (e.g. `envoy.type.v3.FractionalPercent`) where appropriate.
- Ensure the design remains backwards compatible with existing `RateLimitStrategy` variants.
- Update API definitions, validation, implementation, and tests together.

Out of scope:
- Unrelated RLQS refactors.
- Changes to existing absolute-count semantics.
- Control plane policy decisions beyond representing and enforcing percentage-based strategies.
