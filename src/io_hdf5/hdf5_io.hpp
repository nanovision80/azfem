// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <hdf5.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Peças internas do io_hdf5 sobre a API C do HDF5 (DESIGN, D43): identificadores com RAII,
// arquivos em memória e leitura e gravação de conjuntos de dados e atributos. Os caminhos que
// as funções recebem servem só às mensagens de erro.
namespace azfem::hdf5 {

// Falha numa chamada do HDF5 ou num objeto fora do esperado, com o caminho dele na mensagem.
class Error : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// Um identificador do HDF5, fechado no fim da vida.
class Handle {
  public:
    using Close = herr_t (*)(hid_t);

    // Lança Error com a mensagem what se identifier for inválido.
    Handle(hid_t identifier, Close close, const std::string& what);
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    Handle(Handle&& other) noexcept;
    Handle& operator=(Handle&&) = delete;
    ~Handle();

    [[nodiscard]] hid_t get() const { return identifier_; }

  private:
    hid_t identifier_;
    Close close_;
};

// O HDF5 imprime os próprios erros na saída de erro. Enquanto este objeto existe, não imprime;
// os erros chegam como Error.
class QuietErrors {
  public:
    QuietErrors();
    QuietErrors(const QuietErrors&) = delete;
    QuietErrors& operator=(const QuietErrors&) = delete;
    QuietErrors(QuietErrors&&) = delete;
    QuietErrors& operator=(QuietErrors&&) = delete;
    ~QuietErrors();

  private:
    H5E_auto2_t function_ = nullptr;
    void* data_ = nullptr;
};

// Um arquivo novo, só em memória.
[[nodiscard]] Handle create_in_memory();

// Os bytes de um arquivo, abertos só para leitura, em memória.
[[nodiscard]] Handle open_in_memory(std::span<const std::byte> bytes);

// Os bytes do arquivo aberto.
[[nodiscard]] std::vector<std::byte> image_of(hid_t file);

[[nodiscard]] Handle create_group(hid_t parent, const std::string& name);

[[nodiscard]] Handle open_group(hid_t parent, const std::string& name, const std::string& path);

[[nodiscard]] Handle open_dataset(hid_t parent, const std::string& name, const std::string& path);

// Gravação. As dimensões vêm em shape; texto é cadeia de tamanho fixo, completada com nulos. A
// gravação de reais devolve o conjunto de dados, que recebe o atributo da unidade.
void write_integers(hid_t parent, const std::string& name, const std::vector<hsize_t>& shape,
                    std::span<const std::int64_t> values);
void write_bytes(hid_t parent, const std::string& name, std::span<const std::uint8_t> values);
[[nodiscard]] Handle write_reals(hid_t parent, const std::string& name,
                                 const std::vector<hsize_t>& shape, std::span<const double> values);
void write_text(hid_t parent, const std::string& name, std::string_view text);
void write_texts(hid_t parent, const std::string& name, const std::vector<std::string>& texts);
void write_text_attribute(hid_t object, const std::string& name, std::string_view text);
void write_integer_attribute(hid_t object, const std::string& name,
                             std::span<const std::int64_t> values);

// Um conjunto de dados lido, com as dimensões gravadas.
template <typename Value> struct Array {
    std::vector<Value> values;
    std::vector<hsize_t> shape;
};

// Leitura. Cada função confere a classe do tipo e lança Error com o caminho se ela diferir.
[[nodiscard]] Array<std::int64_t> read_integers(hid_t parent, const std::string& name,
                                                const std::string& path);
[[nodiscard]] Array<double> read_reals(hid_t parent, const std::string& name,
                                       const std::string& path);
[[nodiscard]] std::string read_text(hid_t parent, const std::string& name, const std::string& path);
[[nodiscard]] std::vector<std::string> read_texts(hid_t parent, const std::string& name,
                                                  const std::string& path);
[[nodiscard]] std::string read_text_attribute(hid_t object, const std::string& name,
                                              const std::string& path);
[[nodiscard]] Array<std::int64_t> read_integer_attribute(hid_t object, const std::string& name,
                                                         const std::string& path);

// Os nomes dos membros de um grupo e dos atributos de um objeto, em ordem alfabética.
[[nodiscard]] std::vector<std::string> members(hid_t group, const std::string& path);
[[nodiscard]] std::vector<std::string> attributes(hid_t object, const std::string& path);

} // namespace azfem::hdf5
