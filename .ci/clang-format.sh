#!/usr/bin/env bash
set -euo pipefail

range=${COMMIT_RANGE:-origin/main...HEAD}
git diff --check "$range" -- . ':!externals/'
clang-format --version

# NUL delimiters preserve whitespace, quotes and newlines in filenames.
git diff --name-only -z --diff-filter=ACMRT "$range" -- \
    'src/*.c' 'src/*.cpp' 'src/*.h' 'src/*.hpp' | \
    xargs -0 -r clang-format --dry-run --Werror --
