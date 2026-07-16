# Vibez Task Checklist

- [ ] Task-001: Extend RateLimitStrategy API for ratio quotas
  - Add new ratio/percentage strategy variant in `RateLimitStrategy` oneof
  - Reuse `envoy.type.v3.FractionalPercent`
  - Add/update validation rules and proto docs
  - Keep existing strategy variants fully compatible

- [ ] Task-002: Implement RLQS filter/runtime handling for ratio strategy
  - Parse/store new strategy in assignment handling
  - Enforce ratio strategy in request decision path
  - Preserve assignment lifecycle behavior (apply/replace/expire)
  - Maintain existing strategy behavior without regression

- [ ] Task-003: Add comprehensive RLQS tests for ratio strategy + compatibility
  - Unit tests for parsing/decisions/edge cases (0%, 100%, low-volume behavior)
  - Assignment replacement/expiry behavior tests
  - Integration coverage for end-to-end RLQS behavior
  - Run format/lint and targeted test suites

- [ ] Task-004: Update docs/changelog and finalize delivery checks
  - Update API/proto docs and relevant RLQS docs
  - Add release note fragment in `changelogs/current/`
  - Run final targeted build/test verification
