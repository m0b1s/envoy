# Feature: RLQS Percentage/Ratio-Based Quota Strategy

## Overview

Extend Envoy RLQS to support percentage/ratio-based quota assignment in addition to existing absolute-count strategies. This enables control planes to express quotas as a fraction of observed request volume while keeping existing RLQS API and behavior backwards compatible.

## Success Criteria

- [ ] All tasks complete
- [ ] All tests passing
- [ ] Build succeeds
- [ ] No blockers

## Tasks

### Task-001: Extend RateLimitStrategy API for ratio quotas

**Priority**: High  
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] `api/envoy/type/v3/ratelimit_strategy.proto` adds a new percentage/ratio strategy variant in `RateLimitStrategy`.
- [ ] API uses Envoy percentage conventions (`envoy.type.v3.FractionalPercent`) for numerator/denominator representation.
- [ ] Proto validation rules are defined for required fields and valid ranges.
- [ ] Inline proto documentation clearly defines semantics and compatibility expectations.
- [ ] Existing strategy variants (`blanket_rule`, `requests_per_time_unit`, `token_bucket`) remain unchanged and wire-compatible.

**Verification**:

```bash
bazel test //test/extensions/filters/http/rate_limit_quota:config_test
```

### Task-002: Implement RLQS filter/runtime handling for ratio strategy

**Priority**: High  
**Estimated Iterations**: 2-3

**Acceptance Criteria**:

- [ ] RLQS assignment application path recognizes and stores the new ratio strategy.
- [ ] Request allow/deny decision path enforces ratio semantics deterministically and safely under concurrency.
- [ ] Expiry/replacement behavior remains consistent with existing assignment lifecycle semantics.
- [ ] No regression in existing `blanket_rule`, `token_bucket`, and `requests_per_time_unit` behavior.
- [ ] Error handling is explicit for malformed or unsupported assignments.

**Verification**:

```bash
bazel test //test/extensions/filters/http/rate_limit_quota:client_test
bazel test //test/extensions/filters/http/rate_limit_quota:filter_test
```

### Task-003: Add comprehensive RLQS tests for ratio strategy + compatibility

**Priority**: High  
**Estimated Iterations**: 2-4

**Acceptance Criteria**:

- [ ] Unit tests cover strategy parsing, assignment updates, and request decisions for representative ratio values.
- [ ] Edge cases are covered (0%, 100%, small numerators/denominators, replacement and expiry transitions).
- [ ] Integration tests validate end-to-end RLQS behavior with ratio assignments.
- [ ] Backward compatibility tests confirm existing strategy behavior remains unchanged.
- [ ] Quality checks pass (formatting, linting, compile, tests).

**Verification**:

```bash
bazel test //test/extensions/filters/http/rate_limit_quota:integration_test
tools/local_fix_format.sh
```

### Task-004: Update docs/changelog and finalize delivery checks

**Priority**: Medium  
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] API/proto docs and comments describe the new ratio strategy and expected behavior.
- [ ] User-facing change has a release note fragment under `changelogs/current/`.
- [ ] Any RLQS filter/config docs impacted by the new strategy are updated.
- [ ] Final targeted build/tests pass for touched areas.

**Verification**:

- Manual test: Validate example RLQS assignment using the new ratio field in test config.
- Automated: `bazel test //test/extensions/filters/http/rate_limit_quota/...`

## Technical Constraints

- Language: C++ and Protobuf
- Framework: Envoy extension architecture (HTTP RLQS filter)
- Build/Test: Bazel + GoogleTest
- Style: Envoy style/lint/format requirements (`tools/local_fix_format.sh`)

## Architecture Notes

- Strategy model: extend `envoy.type.v3.RateLimitStrategy` with an additional oneof option for ratio quotas.
- API compatibility: preserve existing field numbers/semantics; add new behavior without changing old behavior.
- Enforcement path: integrate ratio strategy in RLQS filter decision logic and assignment cache lifecycle.
- Data flow: RLQS server sends `QuotaAssignmentAction.rate_limit_strategy`; data plane stores assignment and enforces allow/deny on request path.
- Assumption: ratio strategy applies as an assignment-level quota policy for bucket request decisions and should converge to configured ratio over reported traffic.

## Out of Scope

- Unrelated RLQS refactors.
- Changes to existing absolute-count strategy semantics.
- Control plane policy logic beyond representing and enforcing ratio-based strategy assignments.
