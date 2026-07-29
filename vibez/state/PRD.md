# Feature: RLQS Percentage-Based Quota Strategies

## Overview

Address Envoy issue #46086 by extending Rate Limit Quota Service (RLQS) support beyond absolute-count strategies so a control plane can assign a quota as a fraction/percentage of observed request volume. The work will add a backwards-compatible `RateLimitStrategy` variant using Envoy's existing percentage API conventions, wire it into RLQS quota enforcement, and cover API validation, unit/integration behavior, documentation, and release notes.

Assumptions for this plan:

- The percentage strategy should be represented in `envoy.type.v3.RateLimitStrategy`, because RLQS assignments and fallback behaviors already reuse that common strategy type.
- The new strategy will use `envoy.type.v3.FractionalPercent` from `envoy/type/v3/percent.proto` rather than introducing a custom ratio type.
- A percentage strategy means "allow approximately this fraction of requests matched to the bucket and deny the remainder"; it does not change usage reporting fields or absolute-count strategy semantics.
- Enforcement should be local, low overhead, thread-safe, and compatible with assignment replacement/expiration behavior already implemented by the RLQS bucket cache.
- Generated files must not be edited manually.

## Success Criteria

- [x] All tasks complete
- [x] All tests passing
- [x] Build succeeds
- [x] No blockers

## Tasks

### Task-001: Confirm API Design and Locate Existing Patterns

**Priority**: High  
**Estimated Iterations**: 1

**Acceptance Criteria**:

- [ ] Existing RLQS assignment, fallback, cache, and filter decision paths are mapped from source files and BUILD files without Bazel graph inspection commands.
- [ ] Similar Envoy `FractionalPercent` APIs and validation constraints are reviewed from existing proto definitions.
- [ ] Final field/message names, comments, and semantics for the new `RateLimitStrategy` variant are documented before code changes.
- [ ] The plan preserves wire compatibility by only adding new proto fields and not changing existing field numbers or semantics.

**Verification**:

- Manual review: inspect `api/envoy/type/v3/ratelimit_strategy.proto`, RLQS proto usage, `source/extensions/filters/http/rate_limit_quota/*`, `test/extensions/filters/http/rate_limit_quota/*`, and their BUILD files.
- Executor summary confirms no `bazel query`, `bazel cquery`, or `bazel aquery` was used.

### Task-002: Extend the RateLimitStrategy API

**Priority**: High  
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] `api/envoy/type/v3/ratelimit_strategy.proto` imports `envoy/type/v3/percent.proto` and adds a new oneof variant for percentage/ratio-based quotas.
- [ ] The new message/field uses `type.v3.FractionalPercent` with validation consistent with Envoy conventions.
- [ ] Proto comments clearly define allow/deny semantics, `0%`, `100%`, denominator behavior, and best-effort/probabilistic enforcement expectations.
- [ ] Existing `blanket_rule`, `requests_per_time_unit`, and `token_bucket` field numbers and semantics remain unchanged.
- [ ] No generated files are edited.

**Verification**:

```bash
bazel build --config=clang @envoy_api//envoy/type/v3:pkg_cc_proto @envoy_api//envoy/service/rate_limit_quota/v3:pkg_cc_proto @envoy_api//envoy/extensions/filters/http/rate_limit_quota/v3:pkg_cc_proto
```

### Task-003: Add RLQS Percentage Enforcement Implementation

**Priority**: High  
**Estimated Iterations**: 2-4

**Acceptance Criteria**:

- [ ] `RateLimitQuotaFilter::shouldAllowRequest` handles the new percentage strategy instead of falling through or failing open.
- [ ] Enforcement uses existing Envoy random/fractional-percent utilities where practical and avoids expensive request-path work.
- [ ] `0%` denies all bucket requests and `100%` allows all bucket requests.
- [ ] Intermediate percentages allow requests according to configured fraction and deny the rest.
- [ ] Assignment replacement, expiration fallback, no-assignment fallback, and reuse-last-assignment paths can all use the new strategy through the existing `RateLimitStrategy` plumbing.
- [ ] Unsupported existing strategies keep their current behavior unless explicitly addressed by this workpackage.

**Verification**:

```bash
bazel test --config=clang //test/extensions/filters/http/rate_limit_quota:filter_test
```

### Task-004: Cover API Validation and Filter Unit Behavior

**Priority**: High  
**Estimated Iterations**: 2-3

**Acceptance Criteria**:

- [ ] Unit tests cover percentage strategy allow-all (`100%`), deny-all (`0%`), and at least one partial percentage case.
- [ ] Tests verify usage counters increment allowed/denied counts consistently with percentage decisions.
- [ ] Tests cover percentage strategy when delivered by RLQS assignment and when used as configured fallback rate limits.
- [ ] Validation/config tests cover valid percentage strategy configuration and invalid inputs rejected by proto validation if applicable.
- [ ] Tests are deterministic and do not rely on flaky random distribution assertions.

**Verification**:

```bash
bazel test --config=clang //test/extensions/filters/http/rate_limit_quota:filter_test //test/extensions/filters/http/rate_limit_quota:config_test
```

### Task-005: Add Integration Coverage for RLQS Assignments

**Priority**: Medium  
**Estimated Iterations**: 2-4

**Acceptance Criteria**:

- [ ] Integration tests demonstrate an RLQS response assigning a percentage strategy to a bucket.
- [ ] Tests verify over-quota requests receive the configured deny behavior while allowed requests continue upstream.
- [ ] Tests verify usage reports include allowed and denied request counts after percentage enforcement.
- [ ] Existing absolute-count/token-bucket and blanket-rule integration behavior remains unchanged.

**Verification**:

```bash
bazel test --config=clang //test/extensions/filters/http/rate_limit_quota:integration_test //test/extensions/filters/http/rate_limit_quota:filter_persistence_test
```

### Task-006: Update Documentation and Release Notes

**Priority**: Medium  
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] RLQS/filter documentation describes the new percentage quota strategy and includes a concise YAML example.
- [ ] API comments are sufficient for generated API docs and follow Envoy documentation style.
- [ ] `changelogs/current.yaml` includes a release note for the user-facing RLQS/API behavior change.
- [ ] Documentation avoids unrelated RLQS refactors or policy guidance outside representing/enforcing the strategy.

**Verification**:

- Manual doc review: confirm links, field names, and examples match the proto.
- Automated smoke test:

```bash
bazel test --config=clang //test/extensions/filters/http/rate_limit_quota:filter_test
```

### Task-007: Final Build, Test, and Workpackage Closure

**Priority**: High  
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] Relevant RLQS unit and integration tests pass with `--config=clang`.
- [ ] Relevant API proto packages build with `--config=clang`.
- [ ] Formatting/lint expectations from touched files are satisfied.
- [ ] `vibez/state/TASKS.md` and `vibez/state/PROGRESS.md` reflect completed work.
- [ ] Executor summary documents Bazel target selection without build graph inspection.

**Verification**:

```bash
bazel build --config=clang @envoy_api//envoy/type/v3:pkg_cc_proto @envoy_api//envoy/service/rate_limit_quota/v3:pkg_cc_proto @envoy_api//envoy/extensions/filters/http/rate_limit_quota/v3:pkg_cc_proto
bazel test --config=clang //test/extensions/filters/http/rate_limit_quota:filter_test //test/extensions/filters/http/rate_limit_quota:config_test //test/extensions/filters/http/rate_limit_quota:client_test //test/extensions/filters/http/rate_limit_quota:integration_test //test/extensions/filters/http/rate_limit_quota:filter_persistence_test
```

## Technical Constraints

- Language: C++ and Protocol Buffers
- Framework: Envoy HTTP filter extension and RLQS API
- Testing: Envoy Bazel-based C++ unit/integration tests using GoogleTest/GoogleMock
- Style: Envoy C++/proto style; use existing utilities and patterns; never edit generated files
- Build: Always pass `--config=clang` to allowed Bazel build/test/run commands
- Bazel exploration: Do not use `bazel query`, `bazel cquery`, `bazel aquery`, or equivalent build graph inspection commands

## Architecture Notes

- API layer: add a backwards-compatible `RateLimitStrategy` oneof variant for percentage-based quota assignment using `FractionalPercent`.
- RLQS transport layer: keep `RateLimitQuotaResponse.BucketAction.QuotaAssignmentAction.rate_limit_strategy` unchanged so existing assignment flow carries the new strategy without additional RLQS response fields.
- Enforcement layer: extend the existing RLQS filter request decision switch in `RateLimitQuotaFilter::shouldAllowRequest`.
- State layer: reuse `CachedBucket` assignment/fallback storage where possible; add only minimal state if deterministic or efficient percentage enforcement requires it.
- Data flow: RLQS server sends percentage strategy in assignment → bucket cache stores assignment → request path evaluates percentage strategy → allowed/denied counters update → usage reports continue reporting allowed and denied totals.

## Out of Scope

- Unrelated RLQS refactors.
- Changes to existing absolute-count/token-bucket or blanket-rule semantics.
- Control plane policy decisions for computing percentages.
- Manual edits to generated protobuf or documentation artifacts.
- Broad changes to Envoy rate limiting APIs beyond the minimum needed for RLQS percentage quota representation and enforcement.
