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
- identifying which tests may be affected by a change using dependency analysis (for example, with `rdeps`, `deps`, or `tests`)

### When to use `bazel cquery`

Use `bazel cquery` whenever configuration matters, including:
- resolving `select()` expressions
- determining the configured implementation of a target
- understanding toolchain selection
- analyzing platforms and transitions
- examining configured dependencies
- selecting the correct tests when configuration, platforms, transitions, or `select()` behavior can affect the dependency graph

### Executor summary requirement

At the end of every task, include a short executor summary that states:
- whether `bazel query` and/or `bazel cquery` were used
- the key query commands that were run (briefly)
- why each query was or was not used during the different steps of the task
- how the query results influenced implementation decisions
- how the affected targets were identified
- what tests were selected to run and why they provide sufficient coverage
- whether `bazel query` or `bazel cquery` did helped optimize test selection, and if not, explain why
- if neither query nor cquery was used, explain why they were not appropriate for this task
