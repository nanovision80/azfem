// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_hdf5/hdf5_io.hpp"

#include <hdf5.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace azfem::hdf5 {

namespace {

// Passo com que o driver core aumenta o arquivo em memória.
constexpr std::size_t memory_increment = std::size_t{64} * 1024;

// Nome do arquivo em memória. Sem arquivo de apoio, o HDF5 não o usa para nada.
constexpr const char* memory_name = "resultado";

void check(herr_t status, const std::string& what) {
    if (status < 0) {
        throw Error(what + ": falha do HDF5");
    }
}

Handle memory_access() {
    Handle access(H5Pcreate(H5P_FILE_ACCESS), H5Pclose, "H5Pcreate");
    check(H5Pset_fapl_core(access.get(), memory_increment, false), "H5Pset_fapl_core");
    return access;
}

std::vector<hsize_t> shape_of(hid_t space) {
    const int rank = H5Sget_simple_extent_ndims(space);
    if (rank < 0) {
        throw Error("H5Sget_simple_extent_ndims: falha do HDF5");
    }
    std::vector<hsize_t> shape(static_cast<std::size_t>(rank));
    if (rank > 0) {
        check(H5Sget_simple_extent_dims(space, shape.data(), nullptr), "H5Sget_simple_extent_dims");
    }
    return shape;
}

std::size_t count_of(const std::vector<hsize_t>& shape) {
    std::size_t count = 1;
    for (const auto extent : shape) {
        count *= extent;
    }
    return count;
}

Handle text_type(std::size_t size, H5T_cset_t encoding) {
    Handle type(H5Tcopy(H5T_C_S1), H5Tclose, "H5Tcopy");
    check(H5Tset_size(type.get(), size), "H5Tset_size");
    check(H5Tset_strpad(type.get(), H5T_STR_NULLPAD), "H5Tset_strpad");
    check(H5Tset_cset(type.get(), encoding), "H5Tset_cset");
    return type;
}

Handle simple_space(const std::vector<hsize_t>& shape) {
    return {H5Screate_simple(static_cast<int>(shape.size()), shape.data(), nullptr), H5Sclose,
            "H5Screate_simple"};
}

// O tipo gravado no arquivo e o dos dados na memória.
struct Types {
    hid_t stored = H5I_INVALID_HID;
    hid_t memory = H5I_INVALID_HID;
};

Handle write_dataset(hid_t parent, const std::string& name, Types types,
                     const std::vector<hsize_t>& shape, const void* data) {
    const auto space = simple_space(shape);
    Handle dataset(H5Dcreate2(parent, name.c_str(), types.stored, space.get(), H5P_DEFAULT,
                              H5P_DEFAULT, H5P_DEFAULT),
                   H5Dclose, name);
    if (count_of(shape) > 0) {
        check(H5Dwrite(dataset.get(), types.memory, H5S_ALL, H5S_ALL, H5P_DEFAULT, data), name);
    }
    return dataset;
}

// Uma cadeia de tamanho fixo não pode ter tamanho 0: o texto vazio é gravado como um nulo, que
// a leitura descarta.
std::size_t text_size(std::size_t length) { return std::max<std::size_t>(length, 1); }

std::string without_padding(std::string text) {
    text.erase(text.find_last_not_of('\0') + 1);
    return text;
}

// O tipo de um conjunto de dados ou atributo, conferido pela classe.
Handle checked_type(hid_t type_id, H5T_class_t expected, const std::string& path,
                    const char* expected_name) {
    Handle type(type_id, H5Tclose, path);
    if (H5Tget_class(type.get()) != expected) {
        throw Error(path + ": deveria ser " + expected_name);
    }
    return type;
}

// Texto de tamanho fixo, lido com o tamanho e a codificação gravados.
std::string read_fixed_text(hid_t type, const std::string& path, std::size_t count,
                            const auto& read) {
    if (H5Tis_variable_str(type) != 0) {
        throw Error(path + ": deveria ser texto de tamanho fixo");
    }
    const std::size_t size = H5Tget_size(type);
    const auto memory = text_type(size, H5Tget_cset(type));
    std::string buffer(size * count, '\0');
    check(read(memory.get(), buffer.data()), path);
    return buffer;
}

} // namespace

Handle::Handle(hid_t identifier, Close close, const std::string& what)
    : identifier_(identifier), close_(close) {
    if (identifier_ < 0) {
        throw Error(what + ": falha do HDF5");
    }
}

Handle::Handle(Handle&& other) noexcept : identifier_(other.identifier_), close_(other.close_) {
    other.identifier_ = H5I_INVALID_HID;
}

Handle::~Handle() {
    if (identifier_ >= 0) {
        close_(identifier_);
    }
}

QuietErrors::QuietErrors() {
    H5Eget_auto2(H5E_DEFAULT, &function_, &data_);
    H5Eset_auto2(H5E_DEFAULT, nullptr, nullptr);
}

QuietErrors::~QuietErrors() { H5Eset_auto2(H5E_DEFAULT, function_, data_); }

Handle create_in_memory() {
    const auto access = memory_access();
    return {H5Fcreate(memory_name, H5F_ACC_TRUNC, H5P_DEFAULT, access.get()), H5Fclose,
            "H5Fcreate"};
}

Handle open_in_memory(std::span<const std::byte> bytes) {
    const auto access = memory_access();
    // O HDF5 copia a imagem, mas recebe um ponteiro não constante.
    std::vector<std::byte> image(bytes.begin(), bytes.end());
    check(H5Pset_file_image(access.get(), image.data(), image.size()), "H5Pset_file_image");
    return {H5Fopen(memory_name, H5F_ACC_RDONLY, access.get()), H5Fclose, "H5Fopen"};
}

std::vector<std::byte> image_of(hid_t file) {
    check(H5Fflush(file, H5F_SCOPE_GLOBAL), "H5Fflush");
    const auto size = H5Fget_file_image(file, nullptr, 0);
    if (size <= 0) {
        throw Error("H5Fget_file_image: falha do HDF5");
    }
    std::vector<std::byte> image(static_cast<std::size_t>(size));
    if (H5Fget_file_image(file, image.data(), image.size()) != size) {
        throw Error("H5Fget_file_image: falha do HDF5");
    }
    return image;
}

Handle create_group(hid_t parent, const std::string& name) {
    return {H5Gcreate2(parent, name.c_str(), H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT), H5Gclose,
            name};
}

Handle open_group(hid_t parent, const std::string& name, const std::string& path) {
    return {H5Gopen2(parent, name.c_str(), H5P_DEFAULT), H5Gclose, path};
}

Handle open_dataset(hid_t parent, const std::string& name, const std::string& path) {
    return {H5Dopen2(parent, name.c_str(), H5P_DEFAULT), H5Dclose, path};
}

void write_integers(hid_t parent, const std::string& name, const std::vector<hsize_t>& shape,
                    std::span<const std::int64_t> values) {
    (void)write_dataset(parent, name, {.stored = H5T_STD_I64LE, .memory = H5T_NATIVE_INT64}, shape,
                        values.data());
}

void write_bytes(hid_t parent, const std::string& name, std::span<const std::uint8_t> values) {
    (void)write_dataset(parent, name, {.stored = H5T_STD_U8LE, .memory = H5T_NATIVE_UINT8},
                        {values.size()}, values.data());
}

Handle write_reals(hid_t parent, const std::string& name, const std::vector<hsize_t>& shape,
                   std::span<const double> values) {
    return write_dataset(parent, name, {.stored = H5T_IEEE_F64LE, .memory = H5T_NATIVE_DOUBLE},
                         shape, values.data());
}

void write_text(hid_t parent, const std::string& name, std::string_view text) {
    std::string buffer(text);
    buffer.resize(text_size(text.size()), '\0');
    const auto type = text_type(buffer.size(), H5T_CSET_UTF8);
    const Handle space(H5Screate(H5S_SCALAR), H5Sclose, name);
    const Handle dataset(H5Dcreate2(parent, name.c_str(), type.get(), space.get(), H5P_DEFAULT,
                                    H5P_DEFAULT, H5P_DEFAULT),
                         H5Dclose, name);
    check(H5Dwrite(dataset.get(), type.get(), H5S_ALL, H5S_ALL, H5P_DEFAULT, buffer.data()), name);
}

void write_texts(hid_t parent, const std::string& name, const std::vector<std::string>& texts) {
    std::size_t size = 1;
    for (const auto& text : texts) {
        size = std::max(size, text.size());
    }
    std::string buffer;
    for (const auto& text : texts) {
        buffer += text;
        buffer.append(size - text.size(), '\0');
    }
    const auto type = text_type(size, H5T_CSET_UTF8);
    (void)write_dataset(parent, name, {.stored = type.get(), .memory = type.get()}, {texts.size()},
                        buffer.data());
}

void write_text_attribute(hid_t object, const std::string& name, std::string_view text) {
    std::string buffer(text);
    buffer.resize(text_size(text.size()), '\0');
    const auto type = text_type(buffer.size(), H5T_CSET_ASCII);
    const Handle space(H5Screate(H5S_SCALAR), H5Sclose, name);
    const Handle attribute(
        H5Acreate2(object, name.c_str(), type.get(), space.get(), H5P_DEFAULT, H5P_DEFAULT),
        H5Aclose, name);
    check(H5Awrite(attribute.get(), type.get(), buffer.data()), name);
}

void write_integer_attribute(hid_t object, const std::string& name,
                             std::span<const std::int64_t> values) {
    const auto space = simple_space({values.size()});
    const Handle attribute(
        H5Acreate2(object, name.c_str(), H5T_STD_I64LE, space.get(), H5P_DEFAULT, H5P_DEFAULT),
        H5Aclose, name);
    check(H5Awrite(attribute.get(), H5T_NATIVE_INT64, values.data()), name);
}

Array<std::int64_t> read_integers(hid_t parent, const std::string& name, const std::string& path) {
    const auto dataset = open_dataset(parent, name, path);
    (void)checked_type(H5Dget_type(dataset.get()), H5T_INTEGER, path, "inteiro");
    const Handle space(H5Dget_space(dataset.get()), H5Sclose, path);
    Array<std::int64_t> array{.values = {}, .shape = shape_of(space.get())};
    array.values.resize(count_of(array.shape));
    if (!array.values.empty()) {
        check(H5Dread(dataset.get(), H5T_NATIVE_INT64, H5S_ALL, H5S_ALL, H5P_DEFAULT,
                      array.values.data()),
              path);
    }
    return array;
}

Array<double> read_reals(hid_t parent, const std::string& name, const std::string& path) {
    const auto dataset = open_dataset(parent, name, path);
    (void)checked_type(H5Dget_type(dataset.get()), H5T_FLOAT, path, "real");
    const Handle space(H5Dget_space(dataset.get()), H5Sclose, path);
    Array<double> array{.values = {}, .shape = shape_of(space.get())};
    array.values.resize(count_of(array.shape));
    if (!array.values.empty()) {
        check(H5Dread(dataset.get(), H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT,
                      array.values.data()),
              path);
    }
    return array;
}

std::string read_text(hid_t parent, const std::string& name, const std::string& path) {
    const auto dataset = open_dataset(parent, name, path);
    const auto type = checked_type(H5Dget_type(dataset.get()), H5T_STRING, path, "texto");
    const Handle space(H5Dget_space(dataset.get()), H5Sclose, path);
    if (!shape_of(space.get()).empty()) {
        throw Error(path + ": deveria ser um texto só");
    }
    return without_padding(
        read_fixed_text(type.get(), path, 1, [&dataset](hid_t memory, char* buffer) {
            return H5Dread(dataset.get(), memory, H5S_ALL, H5S_ALL, H5P_DEFAULT, buffer);
        }));
}

std::vector<std::string> read_texts(hid_t parent, const std::string& name,
                                    const std::string& path) {
    const auto dataset = open_dataset(parent, name, path);
    const auto type = checked_type(H5Dget_type(dataset.get()), H5T_STRING, path, "texto");
    const Handle space(H5Dget_space(dataset.get()), H5Sclose, path);
    const auto shape = shape_of(space.get());
    if (shape.size() != 1) {
        throw Error(path + ": deveria ser uma lista de textos");
    }
    const std::size_t count = shape.front();
    const auto buffer =
        read_fixed_text(type.get(), path, count, [&dataset](hid_t memory, char* data) {
            return H5Dread(dataset.get(), memory, H5S_ALL, H5S_ALL, H5P_DEFAULT, data);
        });
    const std::size_t size = H5Tget_size(type.get());
    std::vector<std::string> texts;
    texts.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        texts.push_back(without_padding(buffer.substr(i * size, size)));
    }
    return texts;
}

std::string read_text_attribute(hid_t object, const std::string& name, const std::string& path) {
    const Handle attribute(H5Aopen(object, name.c_str(), H5P_DEFAULT), H5Aclose, path);
    const auto type = checked_type(H5Aget_type(attribute.get()), H5T_STRING, path, "texto");
    const Handle space(H5Aget_space(attribute.get()), H5Sclose, path);
    if (!shape_of(space.get()).empty()) {
        throw Error(path + ": deveria ser um texto só");
    }
    return without_padding(
        read_fixed_text(type.get(), path, 1, [&attribute](hid_t memory, char* buffer) {
            return H5Aread(attribute.get(), memory, buffer);
        }));
}

Array<std::int64_t> read_integer_attribute(hid_t object, const std::string& name,
                                           const std::string& path) {
    const Handle attribute(H5Aopen(object, name.c_str(), H5P_DEFAULT), H5Aclose, path);
    (void)checked_type(H5Aget_type(attribute.get()), H5T_INTEGER, path, "inteiro");
    const Handle space(H5Aget_space(attribute.get()), H5Sclose, path);
    Array<std::int64_t> array{.values = {}, .shape = shape_of(space.get())};
    array.values.resize(count_of(array.shape));
    check(H5Aread(attribute.get(), H5T_NATIVE_INT64, array.values.data()), path);
    return array;
}

std::vector<std::string> members(hid_t group, const std::string& path) {
    std::vector<std::string> names;
    const auto collect = [](hid_t /*group*/, const char* name, const H5L_info2_t* /*info*/,
                            void* data) -> herr_t {
        static_cast<std::vector<std::string>*>(data)->emplace_back(name);
        return 0;
    };
    check(H5Literate2(group, H5_INDEX_NAME, H5_ITER_INC, nullptr, collect, &names), path);
    return names;
}

std::vector<std::string> attributes(hid_t object, const std::string& path) {
    std::vector<std::string> names;
    const auto collect = [](hid_t /*object*/, const char* name, const H5A_info_t* /*info*/,
                            void* data) -> herr_t {
        static_cast<std::vector<std::string>*>(data)->emplace_back(name);
        return 0;
    };
    check(H5Aiterate2(object, H5_INDEX_NAME, H5_ITER_INC, nullptr, collect, &names), path);
    return names;
}

} // namespace azfem::hdf5
