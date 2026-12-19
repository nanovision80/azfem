// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/solve/magnetostatic.hpp"

#include "core/fem/material.hpp"
#include "core/fem/triangle_p1.hpp"
#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <Eigen/Sparse>
#include <Eigen/SparseCholesky>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace azfem {

namespace {

// Um pivô da fatoração abaixo desta fração do maior indica sistema singular. Com Dirichlet, a
// matriz é simétrica positiva definida e seu número de condição cresce como 1/h², ficando longe
// de 10¹² nas malhas 2D; já uma parte sem potencial fixado deixa pivôs da ordem do arredondamento,
// cerca de 10⁻¹⁶ do maior.
constexpr double singular_pivot = 1e-12;

// Dois potenciais impostos ao mesmo nó são iguais se diferirem em até 10⁻¹² do maior valor
// absoluto: a conversão de unidade erra no máximo 1 ulp, e qualquer diferença com sentido físico
// fica muito acima disso (DESIGN, D32).
constexpr double same_potential = 1e-12;

// Busca linear da seção 4.2: α começa em 1 e é dividido por dois no máximo 12 vezes.
constexpr int max_halvings = 12;

// Potencial imposto em cada nó pelas condições de Dirichlet.
std::vector<std::optional<double>> fixed_nodes(const Problem& problem, const Mesh& mesh) {
    std::vector<std::optional<double>> fixed(mesh.nodes.size());
    for (const auto& condition : problem.boundaries) {
        for (const auto& curve : condition.curves) {
            const auto nodes = mesh.curve_nodes.find(curve);
            if (nodes == mesh.curve_nodes.end() || nodes->second.empty()) {
                throw SolveError("a curva \"" + curve +
                                 "\" tem condição de contorno, mas não faz parte da malha");
            }
            for (const auto node : nodes->second) {
                auto& entry = fixed.at(node);
                // Um nó comum a duas condições, como o canto entre duas curvas, só é aceito se
                // os potenciais forem iguais.
                if (entry.has_value() &&
                    std::abs(*entry - condition.potential) >
                        same_potential *
                            std::max(std::abs(*entry), std::abs(condition.potential))) {
                    throw SolveError(
                        "a curva \"" + curve +
                        "\" divide um ponto com outra condição de potencial diferente");
                }
                entry = condition.potential;
            }
        }
    }
    return fixed;
}

std::vector<RegionModel> region_models(const Problem& problem, const Mesh& mesh) {
    std::vector<RegionModel> models;
    models.reserve(mesh.regions.size());
    for (const auto& region : mesh.regions) {
        models.push_back(region_model(problem, region));
    }
    return models;
}

// O que um triângulo precisa para o resíduo e para a matriz, no potencial dado.
struct ElementState {
    TriangleP1 element;
    double da_dx = 0.0;
    double da_dy = 0.0;
    double induction = 0.0; // |B| = |∇A|
    Reluctivity reluctivity{};
};

ElementState element_state(const Mesh& mesh, const RegionModel& model,
                           const std::vector<double>& potential, std::size_t triangle) {
    ElementState state{.element = triangle_p1(vertices(mesh, triangle))};
    const auto& nodes = mesh.triangles.at(triangle);
    for (std::size_t i = 0; i < 3; ++i) {
        state.da_dx += potential.at(nodes.at(i)) * state.element.dn_dx.at(i);
        state.da_dy += potential.at(nodes.at(i)) * state.element.dn_dy.at(i);
    }
    state.induction = std::hypot(state.da_dx, state.da_dy);
    state.reluctivity = reluctivity(model, state.induction);
    return state;
}

// r_i = ∫ J N_i + ∫ ν (B_rx ∂N_i/∂y − B_ry ∂N_i/∂x) − ∫ ν ∇A·∇N_i (DESIGN, 4.2), com ν secante.
ElementVector element_residual(const ElementState& state, const RegionModel& model) {
    const auto& element = state.element;
    const double secant = state.reluctivity.secant;
    ElementVector residual = load(element, model.current_density);
    for (std::size_t i = 0; i < 3; ++i) {
        const double magnet =
            (model.remanence.x * element.dn_dy.at(i)) - (model.remanence.y * element.dn_dx.at(i));
        const double field =
            (state.da_dx * element.dn_dx.at(i)) + (state.da_dy * element.dn_dy.at(i));
        residual.at(i) += secant * element.area * (magnet - field);
    }
    return residual;
}

// Secante: K_ij = ∫ ν ∇N_i·∇N_j. Tangente: soma-se 2 dν/d(B²) (∇A·∇N_i)(∇A·∇N_j) (DESIGN, 4.2),
// escrito aqui como (dH/dB − ν)(e·∇N_i)(e·∇N_j) com e = ∇A/|∇A|, que é a mesma coisa porque
// 2 dν/d(B²) = (dH/dB − ν)/B², e não divide por B quando B tende a zero.
ElementMatrix element_matrix(const ElementState& state, bool tangent) {
    const auto& element = state.element;
    auto matrix = stiffness(element, state.reluctivity.secant);
    const double extra = state.reluctivity.differential - state.reluctivity.secant;
    if (!tangent || !(state.induction > 0.0)) {
        return matrix;
    }
    std::array<double, 3> along{};
    for (std::size_t i = 0; i < 3; ++i) {
        along.at(i) = ((state.da_dx * element.dn_dx.at(i)) + (state.da_dy * element.dn_dy.at(i))) /
                      state.induction;
    }
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            matrix.at(i).at(j) += extra * element.area * along.at(i) * along.at(j);
        }
    }
    return matrix;
}

std::vector<double> residual_at(const Mesh& mesh, const std::vector<RegionModel>& models,
                                const std::vector<double>& potential) {
    std::vector<double> residual(mesh.nodes.size(), 0.0);
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto& model = models.at(mesh.triangle_regions.at(triangle));
        const auto local = element_residual(element_state(mesh, model, potential, triangle), model);
        const auto& nodes = mesh.triangles.at(triangle);
        for (std::size_t i = 0; i < 3; ++i) {
            residual.at(nodes.at(i)) += local.at(i);
        }
    }
    return residual;
}

// Sistema nos nós livres: o mapa nó → incógnita e o potencial completo, com os valores fixados.
class FreeNodes {
  public:
    explicit FreeNodes(const std::vector<std::optional<double>>& fixed)
        : unknown_(fixed.size(), -1) {
        for (std::size_t node = 0; node < fixed.size(); ++node) {
            if (!fixed.at(node).has_value()) {
                unknown_.at(node) = count_++;
            }
        }
    }

    [[nodiscard]] Eigen::Index count() const { return count_; }
    [[nodiscard]] Eigen::Index unknown(std::size_t node) const { return unknown_.at(node); }

    [[nodiscard]] Eigen::VectorXd restrict(const std::vector<double>& values) const {
        Eigen::VectorXd result(count_);
        for (std::size_t node = 0; node < unknown_.size(); ++node) {
            if (unknown_.at(node) >= 0) {
                result(unknown_.at(node)) = values.at(node);
            }
        }
        return result;
    }

    [[nodiscard]] std::vector<double> moved(std::vector<double> potential,
                                            const Eigen::VectorXd& step, double alpha) const {
        for (std::size_t node = 0; node < unknown_.size(); ++node) {
            if (unknown_.at(node) >= 0) {
                potential.at(node) += alpha * step(unknown_.at(node));
            }
        }
        return potential;
    }

  private:
    std::vector<Eigen::Index> unknown_;
    Eigen::Index count_ = 0;
};

Eigen::SparseMatrix<double> free_matrix(const Mesh& mesh, const std::vector<RegionModel>& models,
                                        const std::vector<double>& potential, const FreeNodes& free,
                                        bool tangent) {
    std::vector<Eigen::Triplet<double>> entries;
    entries.reserve(9 * mesh.triangles.size());
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto& model = models.at(mesh.triangle_regions.at(triangle));
        const auto local = element_matrix(element_state(mesh, model, potential, triangle), tangent);
        const auto& nodes = mesh.triangles.at(triangle);
        for (std::size_t i = 0; i < 3; ++i) {
            const auto row = free.unknown(nodes.at(i));
            for (std::size_t j = 0; j < 3; ++j) {
                const auto column = free.unknown(nodes.at(j));
                if (row >= 0 && column >= 0) {
                    entries.emplace_back(row, column, local.at(i).at(j));
                }
            }
        }
    }
    Eigen::SparseMatrix<double> matrix(free.count(), free.count());
    matrix.setFromTriplets(entries.begin(), entries.end());
    return matrix;
}

Eigen::VectorXd solve_linear(const Eigen::SparseMatrix<double>& matrix,
                             const Eigen::VectorXd& right_side) {
    const Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> factorization(matrix);
    const auto pivots = factorization.vectorD();
    if (factorization.info() != Eigen::Success ||
        pivots.minCoeff() <= singular_pivot * pivots.cwiseAbs().maxCoeff()) {
        throw SolveError("o potencial não está fixado em alguma parte do domínio");
    }
    return factorization.solve(right_side);
}

} // namespace

std::vector<double> magnetostatic_residual(const Problem& problem, const Mesh& mesh,
                                           const std::vector<double>& potential) {
    return residual_at(mesh, region_models(problem, mesh), potential);
}

// Estado e direção, ver o cabeçalho.
// NOLINTBEGIN(bugprone-easily-swappable-parameters)
std::vector<double> tangent_product(const Problem& problem, const Mesh& mesh,
                                    const std::vector<double>& potential,
                                    const std::vector<double>& direction)
// NOLINTEND(bugprone-easily-swappable-parameters)
{
    const auto models = region_models(problem, mesh);
    std::vector<double> product(mesh.nodes.size(), 0.0);
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto& model = models.at(mesh.triangle_regions.at(triangle));
        const auto local = element_matrix(element_state(mesh, model, potential, triangle), true);
        const auto& nodes = mesh.triangles.at(triangle);
        for (std::size_t i = 0; i < 3; ++i) {
            for (std::size_t j = 0; j < 3; ++j) {
                product.at(nodes.at(i)) += local.at(i).at(j) * direction.at(nodes.at(j));
            }
        }
    }
    return product;
}

Solution solve_magnetostatic(const Problem& problem, const Mesh& mesh) {
    const auto models = region_models(problem, mesh);
    const auto fixed = fixed_nodes(problem, mesh);
    const FreeNodes free(fixed);
    const bool newton = problem.solver.nonlinear_method == NonlinearMethod::newton;

    // A começa em zero nos nós livres, que é onde r₀ é calculado (DESIGN, 4.2).
    std::vector<double> potential;
    potential.reserve(fixed.size());
    for (const auto& value : fixed) {
        potential.push_back(value.value_or(0.0));
    }
    Eigen::VectorXd residual = free.restrict(residual_at(mesh, models, potential));
    const double initial = residual.norm();

    Solution solution;
    if (!(initial > 0.0)) {
        // Sem fonte e com potencial fixado nulo, A = 0 já é a solução.
        solution.converged = true;
        solution.residual_history = {0.0};
        solution.potential = std::move(potential);
        return solution;
    }
    solution.residual_history = {1.0};
    for (int iteration = 0; iteration < problem.solver.max_iterations &&
                            solution.residual_history.back() >= problem.solver.tolerance;
         ++iteration) {
        const auto step =
            solve_linear(free_matrix(mesh, models, potential, free, newton), residual);
        // Busca linear da seção 4.2: com φ′(α) = −d·r(A + αd), α começa em 1 e é dividido por
        // dois enquanto φ′(α) > ½|φ′(0)|.
        const double limit = 0.5 * std::abs(step.dot(residual));
        double alpha = 1.0;
        auto trial = free.moved(potential, step, alpha);
        Eigen::VectorXd trial_residual = free.restrict(residual_at(mesh, models, trial));
        for (int halving = 0; halving < max_halvings && -step.dot(trial_residual) > limit;
             ++halving) {
            alpha /= 2.0;
            trial = free.moved(potential, step, alpha);
            trial_residual = free.restrict(residual_at(mesh, models, trial));
        }
        potential = std::move(trial);
        residual = std::move(trial_residual);
        solution.residual_history.push_back(residual.norm() / initial);
    }
    solution.converged = solution.residual_history.back() < problem.solver.tolerance;
    solution.potential = std::move(potential);
    return solution;
}

} // namespace azfem
