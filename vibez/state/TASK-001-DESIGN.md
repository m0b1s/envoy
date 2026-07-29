# Task-001: RLQS Percentage-Based Quota Design Mapping

## Manual review performed

- No Bazel build graph inspection commands were used. Targets and ownership were identified by
  directly reading source files and nearby `BUILD`/`BUILD.bazel` files.
- API files reviewed:
  - `api/envoy/type/v3/ratelimit_strategy.proto`
  - `api/envoy/type/v3/percent.proto`
  - `api/envoy/service/rate_limit_quota/v3/rlqs.proto`
  - `api/envoy/extensions/filters/http/rate_limit_quota/v3/rate_limit_quota.proto`
- RLQS implementation and tests reviewed:
  - `source/extensions/filters/http/rate_limit_quota/*`
  - `test/extensions/filters/http/rate_limit_quota/*`
  - related `BUILD` files in those directories and generated API package `BUILD` files.

## Existing RLQS paths

### API and config plumbing

- `api/envoy/type/v3/ratelimit_strategy.proto` defines `RateLimitStrategy` with a required `oneof`
  containing `blanket_rule = 1`, `requests_per_time_unit = 2`, and `token_bucket = 3`.
- `api/envoy/service/rate_limit_quota/v3/rlqs.proto` carries assignments through
  `RateLimitQuotaResponse.BucketAction.QuotaAssignmentAction.rate_limit_strategy = 3`; this can
  carry a new `RateLimitStrategy` oneof variant without changing the RLQS response envelope.
- `api/envoy/extensions/filters/http/rate_limit_quota/v3/rate_limit_quota.proto` reuses
  `RateLimitStrategy` for configured `NoAssignmentBehavior.fallback_rate_limit = 1` and
  `ExpiredAssignmentBehavior.fallback_rate_limit = 2`.

### Filter decision path

- `RateLimitQuotaFilter::decodeHeaders()` in
  `source/extensions/filters/http/rate_limit_quota/filter.cc` performs matcher lookup and delegates
  to `recordBucketUsage()`.
- `recordBucketUsage()` generates a `BucketId`, looks up the bucket via `RateLimitClient::getBucket`,
  and either creates a new bucket or calls `processCachedBucket()`.
- New buckets build a `default_action` from `no_assignment_behavior.fallback_rate_limit` or default
  to `blanket_rule: ALLOW_ALL`; only `blanket_rule: DENY_ALL` currently denies the initial request
  before a cache entry exists.
- `processCachedBucket()` calls `shouldAllowRequest()`, increments
  `QuotaUsage.num_requests_allowed` or `num_requests_denied`, and returns a local deny response when
  the strategy rejects.
- `shouldAllowRequest()` switches on `RateLimitStrategy::strategy_case()`:
  - `kBlanketRule`: allow/deny all.
  - `kTokenBucket`: consume one token from `CachedBucket::token_bucket_limiter`.
  - `kRequestsPerTimeUnit`: unsupported; logs a warning and allows.
  - `STRATEGY_NOT_SET`: logs an error and allows.

### Assignment, fallback, and cache paths

- `CachedBucket` in `quota_bucket_cache.h` stores the active `cached_action`, configured
  `fallback_action`, no-assignment `default_action`, usage counters, expiration timers, and an
  optional `AtomicTokenBucketImpl` for token-bucket assignments.
- `GlobalRateLimitClientImpl::onQuotaResponseImpl()` in `global_client_impl.cc` receives RLQS
  assignments, validates bucket presence, pointer-swaps a new `CachedBucket`, initializes or carries
  token-bucket state for `kTokenBucket`, accepts `kBlanketRule`, rejects unsupported
  `kRequestsPerTimeUnit`, and starts assignment TTL timers.
- `onActionExpirationTimer()` either reverts to `default_action` or builds a cached fallback action
  from `fallback_action`, including token-bucket state when the fallback is a token bucket.
- `onFallbackExpirationTimer()` clears the cached fallback and reverts to `default_action`.
- `GlobalRateLimitClientImpl::buildReports()` and `getUsageFromBucket()` aggregate allowed/denied
  counters into `RateLimitQuotaUsageReports`; no usage-report schema change is needed for a
  percentage strategy.

## BUILD and test target mapping

- API package targets were identified from generated API `BUILD` files:
  - `@envoy_api//envoy/type/v3:pkg_cc_proto`
  - `@envoy_api//envoy/service/rate_limit_quota/v3:pkg_cc_proto`
  - `@envoy_api//envoy/extensions/filters/http/rate_limit_quota/v3:pkg_cc_proto`
- RLQS implementation targets were identified from
  `source/extensions/filters/http/rate_limit_quota/BUILD`:
  - `//source/extensions/filters/http/rate_limit_quota:rate_limit_quota` owns `filter.cc/h`.
  - `:global_client_lib` owns assignment processing, fallback, reports, and timers.
  - `:quota_bucket_cache` owns `CachedBucket` and usage state.
  - `:config`, `:client_lib`, `:matcher_lib`, and `:filter_persistence` support config creation,
    worker access, matcher actions, and persistent TLS stores.
- RLQS tests were identified from `test/extensions/filters/http/rate_limit_quota/BUILD`:
  - `//test/extensions/filters/http/rate_limit_quota:filter_test` covers request decisions and
    usage counter updates.
  - `//test/extensions/filters/http/rate_limit_quota:config_test` covers filter config creation.
  - `//test/extensions/filters/http/rate_limit_quota:client_test` covers assignment/cache/fallback
    handling in the global client.
  - `//test/extensions/filters/http/rate_limit_quota:integration_test` covers end-to-end RLQS
    assignment and usage-report behavior.
  - `//test/extensions/filters/http/rate_limit_quota:filter_persistence_test` covers cached
    assignment persistence across LDS/filter updates.

## Similar `FractionalPercent` APIs and validation patterns

- `api/envoy/type/v3/percent.proto` defines `FractionalPercent` with `numerator = 1` and
  `denominator = 2`; denominator defaults to `HUNDRED`, supports `HUNDRED`, `TEN_THOUSAND`, and
  `MILLION`, and values with numerator greater than denominator are documented as capped at 100%.
- Existing APIs use `FractionalPercent` directly for probability/percentage fields such as endpoint
  `drop_percentage`, fault `percentage`, kill-request `probability`, and trace sampling
  `sampling_percentage`.
- Runtime-gated percentages use `config.core.v3.RuntimeFractionalPercent` with
  `(validate.rules).message = {required: true}` on `default_value`, but the new strategy should not
  be runtime-derived because the RLQS assignment itself is the control-plane decision.
- Implementation helpers already exist in `source/common/protobuf/utility.{h,cc}`:
  `ProtobufPercentHelper::evaluateFractionalPercent()` and
  `fractionalPercentDenominatorToInt()`.

## Selected API design for subsequent tasks

Extend `envoy.type.v3.RateLimitStrategy` only by adding a new import and a new `oneof` arm:

```proto
import "envoy/type/v3/percent.proto";

message RateLimitStrategy {
  // Best-effort limit expressed as the fraction of requests matched to the bucket that should be
  // allowed. Requests selected outside the configured percentage are denied.
  message RequestsPercentage {
    // Fraction of requests to allow. If set to 0%, deny all requests. If set to 100%, allow all
    // requests. Percentages between 0% and 100% may be enforced probabilistically and should
    // converge on the configured percentage over time. If the numerator is greater than the
    // denominator, the percentage is capped at 100% as defined by FractionalPercent.
    FractionalPercent allowed_request_percentage = 1 [(validate.rules).message = {required: true}];
  }

  oneof strategy {
    RequestsPercentage requests_percentage = 4;
  }
}
```

Semantics:

- `requests_percentage.allowed_request_percentage` is the fraction of requests in this bucket to
  allow; the remainder are over quota and receive the existing RLQS deny behavior.
- `0%` is equivalent to `blanket_rule: DENY_ALL`; `100%` is equivalent to
  `blanket_rule: ALLOW_ALL` for request decisions.
- Intermediate values are best-effort/probabilistic and should use Envoy's existing
  `FractionalPercent` evaluation utilities rather than floating-point request-path work.
- The strategy does not change RLQS usage-report fields: allowed and denied counters continue to be
  reported as today.
- The strategy can be used wherever `RateLimitStrategy` is already accepted: RLQS assignment,
  no-assignment fallback, expired-assignment fallback, and reused last assignment.

## Wire-compatibility plan

- Preserve existing `RateLimitStrategy` field numbers and semantics:
  - `blanket_rule = 1`
  - `requests_per_time_unit = 2`
  - `token_bucket = 3`
- Add only `requests_percentage = 4` to the existing `oneof strategy`; do not renumber, remove,
  reserve, or reinterpret existing fields.
- Do not add new RLQS request/response fields; reuse the existing `rate_limit_strategy` field.
- Do not edit generated files manually.
