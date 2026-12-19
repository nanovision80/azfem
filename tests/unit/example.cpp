// SPDX-License-Identifier: GPL-3.0-or-later

#include "example.hpp"

#include "example_problem.hpp"
#include "io_json/io_json.hpp"
#include "magnet_example.hpp"

#include <jsoncons/json.hpp>
#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace azfem::test {

std::string example_text() { return std::string(embedded::example_problem); }

std::string magnet_example_text() { return std::string(embedded::magnet_example); }

// Os parâmetros são todos textos; nas chamadas, o JSON Pointer e o valor JSON se distinguem à
// vista. NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
std::string with(std::string_view text, std::string_view pointer, std::string_view value) {
    auto document = jsoncons::ojson::parse(text);
    const std::string location(pointer);
    auto new_value = jsoncons::ojson::parse(value);
    if (jsoncons::jsonpointer::contains(document, location)) {
        jsoncons::jsonpointer::replace(document, location, std::move(new_value));
    } else {
        jsoncons::jsonpointer::add(document, location, std::move(new_value));
    }
    return document.to_string();
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): mesmo motivo de with.
std::string without(std::string_view text, std::string_view pointer) {
    auto document = jsoncons::ojson::parse(text);
    jsoncons::jsonpointer::remove(document, std::string(pointer));
    return document.to_string();
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): mesmo motivo de with.
std::string replaced(std::string_view text, std::string_view original,
                     std::string_view replacement) {
    std::string result(text);
    const auto position = result.find(original);
    if (position == std::string::npos || result.find(original, position + 1) != std::string::npos) {
        throw std::logic_error("o trecho deve aparecer exatamente uma vez: " +
                               std::string(original));
    }
    result.replace(position, original.size(), replacement);
    return result;
}

std::vector<InputIssue> issues_of(std::string_view text) {
    try {
        (void)read_problem(text);
    } catch (const InvalidInput& error) {
        return error.issues();
    }
    return {};
}

std::vector<std::string> paths_of(std::string_view text) {
    std::vector<std::string> paths;
    for (const auto& issue : issues_of(text)) {
        paths.push_back(issue.path);
    }
    return paths;
}

} // namespace azfem::test
