# Project rules and context

You are working on the Envoy proxy codebase.

- Match existing implementation patterns; avoid inventing new ones.
- Look for similar code before implementing a feature.
- Config changes often span protobufs, factories, validation, and tests.
- Preserve Envoy's threading model and request-path performance.
- Update or add tests for every behavior change.
- Never edit generated files.

## Bazel rules for Envoy proxy codebase

- Always pass `--config=clang` to Bazel commands that build, test, run, or execute configured targets (for example, `build`, `test`, `run`, `coverage`).
- Omit `--config=clang` for `bazel query`.
- Use `--config=clang` with `bazel cquery` or `bazel aquery` only when the analysis depends on the clang configuration, or when the user explicitly asks about the clang configuration.
