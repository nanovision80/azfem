// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_json/io_json.hpp"

#include "core/model/problem.hpp"
#include "io_json/check_meaning.hpp"
#include "io_json/solver_names.hpp"
#include "io_json/units.hpp"
#include "problem_schema.hpp"

#include <jsoncons/json.hpp>
#include <jsoncons/json_cursor.hpp>
#include <jsoncons_ext/jsonschema/jsonschema.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace azfem {

InvalidInput::InvalidInput(std::vector<InputIssue> issues)
    : std::runtime_error("arquivo de entrada inválido: " + std::to_string(issues.size()) +
                         " erro(s)"),
      issues_(std::move(issues)) {}

namespace {

using jsoncons::json;
namespace jsonschema = jsoncons::jsonschema;

// Caminho JSON Pointer (RFC 6901) de um filho de `parent`, com "~" e "/" escapados.
std::string child_path(const std::string& parent, std::string_view token) {
    std::string path = parent + '/';
    for (const char character : token) {
        if (character == '~') {
            path += "~0";
        } else if (character == '/') {
            path += "~1";
        } else {
            path += character;
        }
    }
    return path;
}

// Etapa 1: sintaxe.
json parse_syntax(std::string_view text) {
    try {
        return json::parse(text);
    } catch (const jsoncons::ser_error& error) {
        throw InvalidInput(
            {{.path = "",
              .message = "JSON inválido na linha " + std::to_string(error.line()) + ", coluna " +
                         std::to_string(error.column()) + ": " + error.code().message()}});
    }
}

// Etapa 1, continuação: chave repetida no mesmo objeto é erro (DESIGN, D26). O jsoncons ficaria
// com o primeiro valor em silêncio, então o texto é percorrido evento a evento.
std::vector<InputIssue> find_repeated_keys(std::string_view text) {
    struct Container {
        std::string path;
        bool is_object = false;
        std::set<std::string, std::less<>> keys;
        std::string last_key;
        std::size_t next_index = 0;
    };
    std::vector<InputIssue> issues;
    std::vector<Container> open;
    // Caminho do valor que começa agora; numa lista, consome o próximo índice.
    const auto enter_value = [&open]() -> std::string {
        if (open.empty()) {
            return {};
        }
        auto& parent = open.back();
        return parent.is_object ? child_path(parent.path, parent.last_key)
                                : child_path(parent.path, std::to_string(parent.next_index++));
    };
    jsoncons::json_string_cursor cursor(text);
    for (; !cursor.done(); cursor.next()) {
        const auto& event = cursor.current();
        switch (event.event_type()) {
        case jsoncons::staj_event_type::begin_object:
        case jsoncons::staj_event_type::begin_array: {
            Container container;
            container.path = enter_value();
            container.is_object = event.event_type() == jsoncons::staj_event_type::begin_object;
            open.push_back(std::move(container));
            break;
        }
        case jsoncons::staj_event_type::end_object:
        case jsoncons::staj_event_type::end_array:
            open.pop_back();
            break;
        case jsoncons::staj_event_type::key: {
            auto& object = open.back();
            object.last_key = event.get<std::string>();
            if (!object.keys.insert(object.last_key).second) {
                issues.push_back({.path = child_path(object.path, object.last_key),
                                  .message = "chave repetida no mesmo objeto (linha " +
                                             std::to_string(cursor.context().line()) + ")"});
            }
            break;
        }
        default:
            (void)enter_value();
            break;
        }
    }
    return issues;
}

// Os três números de "maior.menor.correção", só algarismos e sem zeros à esquerda, como no
// versionamento semântico; nada se o texto não tiver essa forma.
std::optional<std::array<std::string, 3>> version_numbers(std::string_view text) {
    std::array<std::string, 3> numbers;
    std::size_t current = 0;
    for (const char character : text) {
        if (character == '.') {
            if (++current == numbers.size()) {
                return std::nullopt;
            }
        } else if (character >= '0' && character <= '9') {
            numbers.at(current) += character;
        } else {
            return std::nullopt;
        }
    }
    const auto malformed = [](const std::string& number) {
        return number.empty() || (number.size() > 1 && number.front() == '0');
    };
    if (current != numbers.size() - 1 || std::ranges::any_of(numbers, malformed)) {
        return std::nullopt;
    }
    return numbers;
}

// Etapa 2: versão (DESIGN, D20). Ausência ou tipo errado ficam para o esquema.
std::optional<InputIssue> check_version(const json& document) {
    if (!document.is_object() || !document.contains("format_version") ||
        !document.at("format_version").is_string()) {
        return std::nullopt;
    }
    const auto version = document.at("format_version").as<std::string>();
    const auto numbers = version_numbers(version);
    if (!numbers.has_value()) {
        return InputIssue{.path = "/format_version",
                          .message = "\"" + version + "\" não está na forma maior.menor.correção"};
    }
    // Sem zeros à esquerda, comparar os textos basta e evita estouro com números enormes.
    const auto& major = numbers->at(0);
    const auto& minor = numbers->at(1);
    if (major == "1" && minor == "0") {
        return std::nullopt;
    }
    if (major == "0") {
        return InputIssue{.path = "/format_version",
                          .message = "a versão " + version +
                                     " do formato não é suportada; este programa lê a 1.0"};
    }
    return InputIssue{.path = "/format_version",
                      .message = "a versão " + version +
                                 " do formato é mais nova que a suportada por este programa (1.0)"};
}

// Etapa 3: estrutura, pelo esquema. As mensagens são as do jsoncons, em inglês (DESIGN, D22).
std::vector<InputIssue> check_structure(const json& document) {
    const auto schema = jsonschema::make_json_schema(json::parse(embedded::problem_schema));
    std::vector<InputIssue> issues;
    schema.validate(
        document,
        [&issues](const jsonschema::validation_message& message) -> jsonschema::walk_state {
            // Erros de allOf com if/then chegam agrupados; os detalhes apontam o campo exato.
            std::vector<const jsonschema::validation_message*> pending{&message};
            while (!pending.empty()) {
                const auto* const current = pending.back();
                pending.pop_back();
                if (current->details().empty()) {
                    issues.push_back({.path = current->instance_location().to_string(),
                                      .message = current->message()});
                }
                for (const auto& detail : std::views::reverse(current->details())) {
                    pending.push_back(&detail);
                }
            }
            return jsonschema::walk_state::advance;
        });
    return issues;
}

// Conversão do documento já validado para o Problem em SI. A estrutura é garantida pelo
// esquema, por isso não há verificações aqui.
double quantity(const json& value) {
    return to_si(value.at("value").as<double>(), value.at("unit").as<std::string>());
}

std::vector<double> curve_values(const json& curve) {
    const auto unit = curve.at("unit").as<std::string>();
    std::vector<double> values;
    for (const auto& value : curve.at("values").array_range()) {
        values.push_back(to_si(value.as<double>(), unit));
    }
    return values;
}

std::vector<std::string> identifiers(const json& list) {
    std::vector<std::string> result;
    for (const auto& identifier : list.array_range()) {
        result.push_back(identifier.as<std::string>());
    }
    return result;
}

Metadata to_metadata(const json& document) {
    Metadata metadata;
    if (!document.contains("metadata")) {
        return metadata;
    }
    const auto& block = document.at("metadata");
    if (block.contains("title")) {
        metadata.title = block.at("title").as<std::string>();
    }
    if (block.contains("description")) {
        metadata.description = block.at("description").as<std::string>();
    }
    return metadata;
}

Material to_material(const json& material) {
    const auto& magnetic = material.at("magnetic");
    const auto type = magnetic.at("type").as<std::string>();
    if (type == "linear") {
        return {.magnetic = LinearMagnetic{.mu_r = magnetic.at("mu_r").as<double>()}};
    }
    if (type == "magnet") {
        return {.magnetic = Magnet{.remanence = quantity(magnetic.at("remanence")),
                                   .mu_r = magnetic.at("mu_r").as<double>()}};
    }
    return {.magnetic =
                BhCurve{.b = curve_values(magnetic.at("b")), .h = curve_values(magnetic.at("h"))}};
}

Region to_region(const json& region) {
    Region result;
    result.outer = identifiers(region.at("outer"));
    result.material = region.at("material").as<std::string>();
    if (region.contains("holes")) {
        for (const auto& hole : region.at("holes").array_range()) {
            result.holes.push_back(identifiers(hole));
        }
    }
    if (region.contains("source")) {
        result.current_density = quantity(region.at("source"));
    }
    if (region.contains("magnetization_direction")) {
        result.magnetization_direction = quantity(region.at("magnetization_direction"));
    }
    return result;
}

SolverOptions to_solver(const json& document) {
    SolverOptions solver;
    if (!document.contains("solver")) {
        return solver;
    }
    const auto& block = document.at("solver");
    if (block.contains("nonlinear_method")) {
        solver.nonlinear_method =
            nonlinear_method_named(block.at("nonlinear_method").as<std::string>());
    }
    if (block.contains("tolerance")) {
        solver.tolerance = block.at("tolerance").as<double>();
    }
    if (block.contains("max_iterations")) {
        solver.max_iterations = block.at("max_iterations").as<int>();
    }
    return solver;
}

Problem to_problem(const json& document) {
    Problem problem;
    problem.metadata = to_metadata(document);
    problem.depth = quantity(document.at("physics").at("depth"));
    problem.mesh_size = quantity(document.at("mesh").at("size"));
    problem.solver = to_solver(document);
    const auto& geometry = document.at("geometry");
    const auto length_unit = geometry.at("length_unit").as<std::string>();
    for (const auto& point : geometry.at("points").object_range()) {
        const auto& coordinates = point.value();
        problem.points.emplace(point.key(),
                               Point{.x = to_si(coordinates.at(0).as<double>(), length_unit),
                                     .y = to_si(coordinates.at(1).as<double>(), length_unit)});
    }
    for (const auto& curve : geometry.at("curves").object_range()) {
        problem.curves.emplace(curve.key(),
                               Segment{.start = curve.value().at("start").as<std::string>(),
                                       .end = curve.value().at("end").as<std::string>()});
    }
    for (const auto& material : document.at("materials").object_range()) {
        problem.materials.emplace(material.key(), to_material(material.value()));
    }
    for (const auto& region : document.at("regions").object_range()) {
        problem.regions.emplace(region.key(), to_region(region.value()));
    }
    for (const auto& boundary : document.at("boundaries").array_range()) {
        problem.boundaries.push_back({.curves = identifiers(boundary.at("curves")),
                                      .potential = quantity(boundary.at("condition"))});
    }
    return problem;
}

} // namespace

Problem read_problem(std::string_view text) {
    const auto document = parse_syntax(text);
    if (auto issues = find_repeated_keys(text); !issues.empty()) {
        throw InvalidInput(std::move(issues));
    }
    if (auto issue = check_version(document); issue.has_value()) {
        throw InvalidInput({std::move(issue).value()});
    }
    if (auto issues = check_structure(document); !issues.empty()) {
        throw InvalidInput(std::move(issues));
    }
    auto problem = to_problem(document);
    if (auto issues = check_meaning(problem); !issues.empty()) {
        throw InvalidInput(std::move(issues));
    }
    return problem;
}

} // namespace azfem
