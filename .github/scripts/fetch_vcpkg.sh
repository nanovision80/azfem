#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Obtém o vcpkg no commit do builtin-baseline do vcpkg.json (D4, D15) e exporta VCPKG_ROOT
# para os passos seguintes da CI. Roda no bash do Linux e no Git Bash do Windows.
set -euo pipefail

# O commit é lido do vcpkg.json para não ser repetido aqui.
commit=$(sed -n 's/.*"builtin-baseline": *"\([0-9a-f]*\)".*/\1/p' vcpkg.json)
if [[ -z $commit ]]; then
    echo "::error file=vcpkg.json::builtin-baseline não encontrado"
    exit 1
fi

root="${RUNNER_TEMP}/vcpkg"
# No Windows, RUNNER_TEMP tem barras invertidas; git, bash e CMake aceitam a forma D:/a/...
if command -v cygpath >/dev/null; then
    root=$(cygpath -m "$root")
fi

git init -q "$root"
git -C "$root" fetch -q --depth 1 https://github.com/microsoft/vcpkg "$commit"
git -C "$root" checkout -q FETCH_HEAD
"$root/bootstrap-vcpkg.sh" -disableMetrics
echo "VCPKG_ROOT=$root" >> "$GITHUB_ENV"
