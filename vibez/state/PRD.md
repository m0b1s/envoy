# Feature: RLQS Percentage-Based Quota Strategies

## Overview

Extend Envoy's Rate Limit Quota Service (RLQS) support so quota assignments can express and enforce a quota as a fraction of observed request volume, in addition to the existing blanket and absolute token-bucket strategies. This addresses Envoy issue #46086 by adding a backwards-compatible `RateLimitStrategy` variant based on Envoy's existing `envoy.type.v3.FractionalPercent` API conventions and implementing it in the RLQS HTTP filter.

Assumptions:

- The percentage/ratio strategy represents the allowed fraction of total observed requests in a bucket. For example, 25% means approximately 25 of every 100 requests should be allowed and the remainder denied.
- Enforcement should be deterministic and cheap on the request path, using per-bucket counters rather than random sampling, so outcomes converge to the configured fraction over observed traffic.
- `0%` is equivalent to deny all, and values at or above `100%` are equivalent to allow all, matching `FractionalPercent` cap-at-100% semantics.
- Existing `blanket_rule`, `requests_per_time_unit`, and `token_bucket` API and behavior must remain backwards compatible.
- Generated files must not be edited manually.

## Success Criteria

- [ ] All tasks complete
- [ ] All tests passing for affected RLQS and API targets
- [ ] Build succeeds for affected targets
- [ ] No blockers

## Tasks

### Task-001: Add percentage quota strategy API

**Priority**: High
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] `api/envoy/type/v3/ratelimit_strategy.proto` imports `envoy/type/v3/percent.proto`.
- [ ] `RateLimitStrategy` contains a new nested message for percentage/ratio quotas using `envoy.type.v3.FractionalPercent`.
- [ ] The new strategy is added to the existing `oneof strategy` with a new field number that preserves backwards compatibility.
- [ ] Proto comments document request-volume semantics, 0%, 100%, convergence expectations, and that enforcement details are implementation-specific.
- [ ] PGV validation requires the nested `FractionalPercent` message and preserves existing enum validation conventions.
- [ ] API formatting/check expectations are documented; generated files are not edited.

**Verification**:

```bash
# Validate affected API proto target builds.
bazel build --config=clang @envoy_api//envoy/type/v3:pkg_cc_proto
```

### Task-002: Add percentage quota runtime state

**Priority**: High
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] RLQS bucket cache stores shared per-bucket state required to enforce the percentage strategy across worker threads.
- [ ] State is reset when the percentage assignment changes, abandoned, expires, or falls back to a non-percentage strategy.
- [ ] State is preserved when an equivalent percentage assignment is received again, avoiding unnecessary disruption to convergence.
- [ ] Existing token bucket state carry-over behavior is unchanged.
- [ ] Thread-safety is maintained with atomics or existing Envoy-safe shared state patterns.

**Verification**:

```bash
# Build the RLQS implementation target.
bazel build --config=clang //source/extensions/filters/http/rate_limit_quota:all
```

### Task-003: Enforce percentage quota strategy in the HTTP filter

**Priority**: High
**Estimated Iterations**: 2-3

**Acceptance Criteria**:

- [ ] `RateLimitQuotaFilter::shouldAllowRequest` handles the new percentage strategy instead of failing open.
- [ ] The algorithm allows approximately the configured fraction of observed requests over time for each bucket.
- [ ] `0%` denies all requests for the bucket and `100%` or capped-above-100% allows all requests.
- [ ] Request-path overhead remains low: no locks, no avoidable allocations, and no floating point in per-request enforcement if practical.
- [ ] Existing blanket-rule and token-bucket behavior remains unchanged.
- [ ] Unsupported `RequestsPerTimeUnit` behavior remains unchanged and is not expanded in this workpackage.

**Verification**:

```bash
# Run focused filter tests after enforcement changes.
bazel test --config=clang //test/extensions/filters/http/rate_limit_quota:filter_test
```

### Task-004: Accept percentage assignments in the RLQS client

**Priority**: High
**Estimated Iterations**: 2-3

**Acceptance Criteria**:

- [ ] `GlobalRateLimitClientImpl::onQuotaResponseImpl` accepts percentage quota assignments and updates cached buckets accordingly.
- [ ] Equivalent percentage assignments preserve enforcement state; changed assignments replace/reset percentage state.
- [ ] Percentage assignments do not create token bucket limiters.
- [ ] Invalid or missing strategies continue to be rejected/fail-safe according to current RLQS behavior.
- [ ] Logs are useful and consistent with existing RLQS logging style.

**Verification**:

```bash
# Run focused client tests after assignment handling changes.
bazel test --config=clang //test/extensions/filters/http/rate_limit_quota:client_test
```

### Task-005: Add unit tests for percentage strategy behavior

**Priority**: High
**Estimated Iterations**: 2-4

**Acceptance Criteria**:

- [ ] Filter tests cover 0%, representative fractional percentages, 100%, and numerator greater than denominator/capped behavior.
- [ ] Client tests cover accepting percentage assignments, preserving equivalent state, replacing changed state, and interaction with token bucket/blanket assignments.
- [ ] Tests verify per-bucket isolation and expected allowed/denied counts for deterministic enforcement.
- [ ] Existing RLQS tests continue to pass without semantic changes.

**Verification**:

```bash
# Run RLQS unit tests.
bazel test --config=clang \
  //test/extensions/filters/http/rate_limit_quota:filter_test \
  //test/extensions/filters/http/rate_limit_quota:client_test \
  //test/extensions/filters/http/rate_limit_quota:config_test
```

### Task-006: Add integration/API validation coverage

**Priority**: Medium
**Estimated Iterations**: 2-4

**Acceptance Criteria**:

- [ ] API validation/build coverage confirms the new `RateLimitStrategy` variant is valid and backwards compatible.
- [ ] RLQS integration or persistence coverage demonstrates a percentage assignment received over RLQS is enforced on requests.
- [ ] Tests include at least one non-trivial `FractionalPercent` denominator such as `HUNDRED`, `TEN_THOUSAND`, or `MILLION` where practical.
- [ ] Test fixtures avoid editing generated files and follow existing Envoy test style.

**Verification**:

```bash
# Run broader affected RLQS tests.
bazel test --config=clang \
  //test/extensions/filters/http/rate_limit_quota:integration_test \
  //test/extensions/filters/http/rate_limit_quota:filter_persistence_test
```

### Task-007: Documentation, changelog, and final validation

**Priority**: Medium
**Estimated Iterations**: 1-2

**Acceptance Criteria**:

- [ ] API comments are sufficient for generated API docs.
- [ ] `changelogs/current.yaml` includes a user-facing change note for RLQS percentage-based quota strategies if required by Envoy contribution policy.
- [ ] Formatting/lint expectations for touched files are satisfied.
- [ ] Affected targets are identified with Bazel query and final validation commands are recorded.
- [ ] `vibez/state/TASKS.md` and `vibez/state/PROGRESS.md` are updated with completion status and key decisions.

**Verification**:

```bash
# Final focused validation for the workpackage.
bazel test --config=clang \
  //test/extensions/filters/http/rate_limit_quota:filter_test \
  //test/extensions/filters/http/rate_limit_quota:client_test \
  //test/extensions/filters/http/rate_limit_quota:config_test \
  //test/extensions/filters/http/rate_limit_quota:integration_test \
  //test/extensions/filters/http/rate_limit_quota:filter_persistence_test
```

## Technical Constraints

- Language: C++ and Protocol Buffers
- Framework: Envoy HTTP filter and RLQS client implementation
- Build/Test: Bazel; always pass `--config=clang` to `bazel build` and `bazel test`
- API style: Envoy v3 API conventions; use `envoy.type.v3.FractionalPercent` for percentage APIs
- Validation: PGV annotations in proto definitions; no manual edits to generated files
- Style: Envoy C++ style, existing RLQS patterns, inclusive language policy

## Architecture Notes

- API shape: add a new backwards-compatible `RateLimitStrategy` oneof variant rather than changing existing absolute-count strategy semantics.
- Data flow: RLQS server sends `RateLimitQuotaResponse.BucketAction.QuotaAssignmentAction.rate_limit_strategy`; global RLQS client validates/translates the strategy into cached bucket state; worker-thread HTTP filter consults cached state to allow or deny each request; existing usage counters continue reporting allowed/denied totals.
- Enforcement pattern: maintain per-bucket shared atomic counters for percentage decisions and use integer arithmetic against the `FractionalPercent` denominator from `ProtobufPercentHelper::fractionalPercentDenominatorToInt` or equivalent existing helper.
- Affected implementation files are expected to include `source/extensions/filters/http/rate_limit_quota/quota_bucket_cache.h`, `filter.cc`, and `global_client_impl.cc`.
- Affected focused tests are expected to include `filter_test.cc`, `client_test.cc`, and likely `integration_test.cc` or `filter_persistence_test.cc`.
- Bazel exploration already confirmed the focused RLQS test targets under `//test/extensions/filters/http/rate_limit_quota:all`.

## Out of Scope

- Implementing or changing `RequestsPerTimeUnit` RLQS enforcement.
- Changing existing token bucket or blanket-rule semantics.
- Control plane policy decisions for choosing percentages.
- Unrelated RLQS refactors or performance rewrites.
- Editing generated proto/code artifacts manually.
