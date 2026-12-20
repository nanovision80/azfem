// SPDX-License-Identifier: GPL-3.0-or-later

// Resultados no formato de format/RESULTS.md (DESIGN, D9 e D39): ida e volta em memória e as
// regras de leitura da seção 9, cada uma com um arquivo que a viola.

#include "example.hpp"
#include "result_edit.hpp"
#include "structured_mesh.hpp"

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"
#include "core/post/fields.hpp"
#include "core/solve/magnetostatic.hpp"
#include "io_hdf5/io_hdf5.hpp"
#include "io_json/io_json.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <hdf5.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using azfem::InvalidResult;
using azfem::read_result;
using azfem::write_result;
using Catch::Matchers::ContainsSubstring;

namespace {

struct Fixture {
    azfem::Mesh mesh;
    azfem::Solution solution;
    azfem::RunRecord run;
};

// Duas regiões, para que o índice de região importe, e uma entrada com texto fora do ASCII e
// quebras de linha dos dois tipos, que precisam voltar byte a byte.
Fixture solved_disc() {
    azfem::Problem problem;
    problem.depth = 1.0;
    problem.materials["air"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 1.0}};
    problem.regions["core"].material = "air";
    problem.regions["core"].current_density = 1e6;
    problem.regions["shell"].material = "air";
    problem.boundaries = {{.curves = {"rim"}, .potential = 0.0}};
    auto mesh = azfem::test::disc_mesh({{.region = "core", .radius = 0.005, .rings = 2},
                                        {.region = "shell", .radius = 0.01, .rings = 2}},
                                       8);
    auto solution = azfem::solve_magnetostatic(problem, mesh);
    return {.mesh = std::move(mesh),
            .solution = std::move(solution),
            .run = {.input = "{ \"title\": \"Barra em caixa de aço\" }\r\n\n",
                    .effective_input = "{\n  \"format_version\": \"1.0.0\"\n}\n",
                    .software = "teste 1.2.3"}};
}

std::vector<std::byte> fixture_bytes() {
    const auto fixture = solved_disc();
    return write_result(fixture.mesh, fixture.solution, fixture.run);
}

// A ida e volta copia os números sem conversão: os bits precisam ser iguais.
bool same_bits(const std::vector<double>& first, const std::vector<double>& second) {
    if (first.size() != second.size()) {
        return false;
    }
    for (std::size_t i = 0; i < first.size(); ++i) {
        if (std::bit_cast<std::uint64_t>(first.at(i)) !=
            std::bit_cast<std::uint64_t>(second.at(i))) {
            return false;
        }
    }
    return true;
}

template <typename Pair> std::vector<double> flattened(const std::vector<Pair>& pairs) {
    std::vector<double> values;
    for (const auto& pair : pairs) {
        values.push_back(pair.x);
        values.push_back(pair.y);
    }
    return values;
}

// A mensagem da recusa, ou vazio se os bytes forem aceitos.
std::string refusal(std::span<const std::byte> bytes) {
    try {
        (void)read_result(bytes);
    } catch (const InvalidResult& error) {
        return error.what();
    }
    return {};
}

std::string refusal_after(const std::function<void(hid_t)>& edit) {
    return refusal(azfem::test::edited(fixture_bytes(), edit));
}

std::vector<std::byte> bytes_of(std::string_view text) {
    const auto view = std::as_bytes(std::span(text));
    return {view.begin(), view.end()};
}

} // namespace

TEST_CASE("o resultado é lido de volta sem perda", "[result]") {
    const auto fixture = solved_disc();
    const auto result = read_result(write_result(fixture.mesh, fixture.solution, fixture.run));

    CHECK(same_bits(flattened(result.mesh.nodes), flattened(fixture.mesh.nodes)));
    CHECK(result.mesh.triangles == fixture.mesh.triangles);
    CHECK(result.mesh.regions == fixture.mesh.regions);
    CHECK(result.mesh.triangle_regions == fixture.mesh.triangle_regions);
    CHECK(result.mesh.curve_nodes.empty());

    CHECK(same_bits(result.solution.potential, fixture.solution.potential));
    CHECK(result.solution.converged);
    CHECK(same_bits(result.solution.residual_history, fixture.solution.residual_history));
    CHECK(same_bits(flattened(result.induction),
                    flattened(azfem::flux_density(fixture.mesh, fixture.solution))));

    CHECK(result.run.input == fixture.run.input);
    CHECK(result.run.effective_input == fixture.run.effective_input);
    CHECK(result.run.software == fixture.run.software);
}

TEST_CASE("a não convergência e o histórico ficam no resultado", "[result]") {
    auto fixture = solved_disc();
    fixture.solution.converged = false;
    fixture.solution.residual_history = {1.0, 0.5, 0.25};
    const auto result = read_result(write_result(fixture.mesh, fixture.solution, fixture.run));
    CHECK_FALSE(result.solution.converged);
    CHECK(same_bits(result.solution.residual_history, {1.0, 0.5, 0.25}));
}

TEST_CASE("a entrada efetiva preenche os padrões do solver", "[result]") {
    // O exemplo com ímã não tem bloco solver; a entrada efetiva é o que o run grava.
    const auto text = azfem::test::magnet_example_text();
    REQUIRE(text.find("\"solver\"") == std::string::npos);
    const auto effective = azfem::write_problem(azfem::read_problem(text));
    CHECK_THAT(effective, ContainsSubstring("\"nonlinear_method\": \"newton\""));
    CHECK_THAT(effective, ContainsSubstring("\"max_iterations\": 200"));
}

TEST_CASE("bytes que não formam um resultado são recusados", "[result][read]") {
    CHECK_FALSE(refusal(bytes_of("isto não é HDF5")).empty());
    CHECK_FALSE(refusal({}).empty());
}

TEST_CASE("leitura: membro ou atributo faltando é recusado", "[result][read]") {
    using azfem::test::remove_attribute;
    using azfem::test::remove_member;
    CHECK_THAT(refusal_after([](hid_t file) { remove_member(file, "/run/residuals"); }),
               ContainsSubstring("/run/residuals"));
    CHECK_THAT(refusal_after([](hid_t file) { remove_member(file, "/VTKHDF/CellData/B"); }),
               ContainsSubstring("/VTKHDF/CellData/B"));
    CHECK_THAT(refusal_after([](hid_t file) { remove_attribute(file, "/run", "status"); }),
               ContainsSubstring("/run@status"));
}

TEST_CASE("leitura: membro ou atributo desconhecido é recusado", "[result][read]") {
    CHECK_THAT(
        refusal_after([](hid_t file) { azfem::test::add_integers(file, "/run/extra", {1}); }),
        ContainsSubstring("/run/extra"));
    CHECK_THAT(refusal_after([](hid_t file) {
                   azfem::test::set_text_attribute(file, "/VTKHDF/PointData/A", "note", "x");
               }),
               ContainsSubstring("/VTKHDF/PointData/A@note"));
}

TEST_CASE("leitura: classe de tipo ou dimensão diferente é recusada", "[result][read]") {
    const auto nodes = solved_disc().mesh.nodes.size();
    CHECK_THAT(refusal_after([nodes](hid_t file) {
                   azfem::test::remove_member(file, "/VTKHDF/PointData/A");
                   azfem::test::add_integers(file, "/VTKHDF/PointData/A",
                                             std::vector<std::int64_t>(nodes, 0));
               }),
               ContainsSubstring("/VTKHDF/PointData/A"));
    CHECK_THAT(refusal_after([nodes](hid_t file) {
                   azfem::test::remove_member(file, "/VTKHDF/PointData/A");
                   azfem::test::add_reals(file, "/VTKHDF/PointData/A",
                                          std::vector<double>(nodes - 1, 0.0));
               }),
               ContainsSubstring("/VTKHDF/PointData/A"));
    CHECK_THAT(refusal_after([nodes](hid_t file) {
                   azfem::test::change_integer(file, "/VTKHDF/NumberOfPoints", 0,
                                               static_cast<std::int64_t>(nodes) + 1);
               }),
               ContainsSubstring("/VTKHDF/NumberOfPoints"));
}

TEST_CASE("leitura: Type ou unidade diferente é recusado", "[result][read]") {
    using azfem::test::set_text_attribute;
    CHECK_THAT(
        refusal_after([](hid_t file) { set_text_attribute(file, "/VTKHDF", "Type", "PolyData"); }),
        ContainsSubstring("/VTKHDF@Type"));
    CHECK_THAT(refusal_after([](hid_t file) {
                   set_text_attribute(file, "/VTKHDF/CellData/B", "unit", "mT");
               }),
               ContainsSubstring("/VTKHDF/CellData/B@unit"));
}

TEST_CASE("leitura: célula, deslocamento ou índice fora da regra é recusado", "[result][read]") {
    using azfem::test::change_integer;
    const auto fixture = solved_disc();
    const auto nodes = static_cast<std::int64_t>(fixture.mesh.nodes.size());
    const auto regions = static_cast<std::int64_t>(fixture.mesh.regions.size());
    CHECK_THAT(refusal_after([](hid_t file) { change_integer(file, "/VTKHDF/Types", 0, 3); }),
               ContainsSubstring("/VTKHDF/Types"));
    CHECK_THAT(refusal_after([](hid_t file) { change_integer(file, "/VTKHDF/Offsets", 1, 4); }),
               ContainsSubstring("/VTKHDF/Offsets"));
    CHECK_THAT(refusal_after(
                   [nodes](hid_t file) { change_integer(file, "/VTKHDF/Connectivity", 0, nodes); }),
               ContainsSubstring("/VTKHDF/Connectivity"));
    CHECK_THAT(refusal_after([regions](hid_t file) {
                   change_integer(file, "/VTKHDF/CellData/region", 0, regions);
               }),
               ContainsSubstring("/VTKHDF/CellData/region"));
}

TEST_CASE("leitura: estado desconhecido ou histórico vazio é recusado", "[result][read]") {
    CHECK_THAT(refusal_after([](hid_t file) {
                   azfem::test::set_text_attribute(file, "/run", "status", "maybe");
               }),
               ContainsSubstring("/run@status"));
    CHECK_THAT(refusal_after([](hid_t file) {
                   azfem::test::remove_member(file, "/run/residuals");
                   azfem::test::add_reals(file, "/run/residuals", {});
               }),
               ContainsSubstring("/run/residuals"));
}

TEST_CASE("leitura: versão do formato", "[result][read][version]") {
    const auto with_version = [](const std::string& version) {
        return refusal_after([version](hid_t file) {
            azfem::test::set_text_attribute(file, "/run", "format_version", version);
        });
    };
    CHECK(with_version("1.0.7").empty());
    CHECK_THAT(with_version("1.1.0"), ContainsSubstring("mais nova"));
    CHECK_THAT(with_version("2.0.0"), ContainsSubstring("mais nova"));
    CHECK_THAT(with_version("0.9.0"), ContainsSubstring("não é suportada"));
    CHECK_THAT(with_version("1.0"), ContainsSubstring("maior.menor.correção"));
}
