# Project rules and context

Your are working on the Envoy proxy codebase.

- Match existing implementation patterns; avoid inventing new ones.
- Look for similar code before implementing a feature.
- Config changes often span protobufs, factories, validation, and tests.
- Preserve Envoy's threading model and request-path performance.
- Update or add tests for every behavior change.
- Never edit generated files.
