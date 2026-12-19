// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

namespace azfem {

// Solução do problema magnetostático: o potencial vetor A em cada nó da malha, em Wb/m.
struct Solution {
    std::vector<double> potential;
};

} // namespace azfem
