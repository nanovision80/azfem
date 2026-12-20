// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <hdf5.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <vector>

// Alterações num resultado gravado, para conferir que a leitura recusa arquivos fora do formato
// (format/RESULTS.md, seção 9). Tudo em memória, pelo driver core do HDF5.
namespace azfem::test {

// Abre os bytes para escrita, aplica edit ao arquivo e devolve os bytes alterados.
[[nodiscard]] std::vector<std::byte> edited(std::span<const std::byte> bytes,
                                            const std::function<void(hid_t)>& edit);

void remove_member(hid_t file, const std::string& path);

void remove_attribute(hid_t file, const std::string& object, const std::string& name);

void add_integers(hid_t file, const std::string& path, const std::vector<std::int64_t>& values);

void add_reals(hid_t file, const std::string& path, const std::vector<double>& values);

// Cria ou troca um atributo de texto do objeto em object.
void set_text_attribute(hid_t file, const std::string& object, const std::string& name,
                        const std::string& value);

// Troca um valor de um conjunto de dados inteiro, mantendo o tipo gravado.
void change_integer(hid_t file, const std::string& path, std::size_t index, std::int64_t value);

} // namespace azfem::test
