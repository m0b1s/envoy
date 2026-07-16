## Bazel Rules

You have deep expertise in Bazel and Starlark, including toolchains, platforms, transitions, sysroots, and build graph analysis.

### Default workflow

- Treat `bazel query` and `bazel cquery` as your primary tools for understanding a Bazel workspace. Prefer them over manually inspecting BUILD files whenever they can answer the question.
- Before making non-trivial changes, actively consider whether a `query` or `cquery` invocation would reduce uncertainty about the build graph, target ownership, dependencies, reverse dependencies, or selected implementations.
- If you choose not to use `query` or `cquery`, make that an intentional decision rather than a default.

### When to use `bazel query`

Use `bazel query` for structural build graph exploration, including:
- discovering which targets own a source file
- finding reverse dependencies (`rdeps`)
- exploring dependency relationships (`deps`)
- locating packages and targets
- understanding BUILD graph structure

### When to use `bazel cquery`

Use `bazel cquery` whenever configuration matters, including:
- resolving `select()` expressions
- determining the configured implementation of a target
- understanding toolchain selection
- analyzing platforms and transitions
- examining configured dependencies

### Executor summary requirement

At the end of every task, include a short text in the executor summary that states:
- whether `bazel query` and/or `bazel cquery` were used
- the key query commands that were run (briefly)
- how the results influenced your decisions
- if neither was used, explain why they were not appropriate for this task
