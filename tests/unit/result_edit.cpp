// SPDX-License-Identifier: GPL-3.0-or-later

#include "result_edit.hpp"

#include <hdf5.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace azfem::test {

namespace {

void check(herr_t status, const std::string& what) {
    if (status < 0) {
        throw std::runtime_error("HDF5 falhou em " + what);
    }
}

hid_t checked(hid_t identifier, const std::string& what) {
    if (identifier < 0) {
        throw std::runtime_error("HDF5 falhou em " + what);
    }
    return identifier;
}

// Fecha o identificador no fim do escopo.
class Closer {
  public:
    using Close = herr_t (*)(hid_t);
    Closer(hid_t identifier, Close close) : identifier_(identifier), close_(close) {}
    Closer(const Closer&) = delete;
    Closer& operator=(const Closer&) = delete;
    Closer(Closer&&) = delete;
    Closer& operator=(Closer&&) = delete;
    ~Closer() { close_(identifier_); }

  private:
    hid_t identifier_;
    Close close_;
};

// O tipo gravado no arquivo e o dos dados na memória.
struct Types {
    hid_t stored = H5I_INVALID_HID;
    hid_t memory = H5I_INVALID_HID;
};

void add_dataset(hid_t file, const std::string& path, Types types, std::size_t size,
                 const void* data) {
    const hsize_t dimension = size;
    const hid_t space = checked(H5Screate_simple(1, &dimension, nullptr), path);
    const Closer close_space(space, H5Sclose);
    const hid_t dataset = checked(
        H5Dcreate2(file, path.c_str(), types.stored, space, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT),
        path);
    const Closer close_dataset(dataset, H5Dclose);
    if (size > 0) {
        check(H5Dwrite(dataset, types.memory, H5S_ALL, H5S_ALL, H5P_DEFAULT, data), path);
    }
}

} // namespace

std::vector<std::byte> edited(std::span<const std::byte> bytes,
                              const std::function<void(hid_t)>& edit) {
    const hid_t access = checked(H5Pcreate(H5P_FILE_ACCESS), "H5Pcreate");
    const Closer close_access(access, H5Pclose);
    check(H5Pset_fapl_core(access, bytes.size(), false), "H5Pset_fapl_core");
    // O HDF5 copia a imagem, mas recebe um ponteiro não constante.
    std::vector<std::byte> image(bytes.begin(), bytes.end());
    check(H5Pset_file_image(access, image.data(), image.size()), "H5Pset_file_image");
    const hid_t file = checked(H5Fopen("edição", H5F_ACC_RDWR, access), "H5Fopen");
    std::vector<std::byte> result;
    {
        const Closer close_file(file, H5Fclose);
        edit(file);
        check(H5Fflush(file, H5F_SCOPE_GLOBAL), "H5Fflush");
        const auto size = H5Fget_file_image(file, nullptr, 0);
        if (size <= 0) {
            throw std::runtime_error("HDF5 falhou em H5Fget_file_image");
        }
        result.resize(static_cast<std::size_t>(size));
        if (H5Fget_file_image(file, result.data(), result.size()) != size) {
            throw std::runtime_error("HDF5 falhou em H5Fget_file_image");
        }
    }
    return result;
}

void remove_member(hid_t file, const std::string& path) {
    check(H5Ldelete(file, path.c_str(), H5P_DEFAULT), path);
}

void remove_attribute(hid_t file, const std::string& object, const std::string& name) {
    check(H5Adelete_by_name(file, object.c_str(), name.c_str(), H5P_DEFAULT), name);
}

void add_integers(hid_t file, const std::string& path, const std::vector<std::int64_t>& values) {
    add_dataset(file, path, {.stored = H5T_STD_I64LE, .memory = H5T_NATIVE_INT64}, values.size(),
                values.data());
}

void add_reals(hid_t file, const std::string& path, const std::vector<double>& values) {
    add_dataset(file, path, {.stored = H5T_IEEE_F64LE, .memory = H5T_NATIVE_DOUBLE}, values.size(),
                values.data());
}

void set_text_attribute(hid_t file, const std::string& object, const std::string& name,
                        const std::string& value) {
    if (H5Aexists_by_name(file, object.c_str(), name.c_str(), H5P_DEFAULT) > 0) {
        check(H5Adelete_by_name(file, object.c_str(), name.c_str(), H5P_DEFAULT), name);
    }
    const hid_t type = checked(H5Tcopy(H5T_C_S1), name);
    const Closer close_type(type, H5Tclose);
    check(H5Tset_size(type, value.size()), name);
    check(H5Tset_strpad(type, H5T_STR_NULLPAD), name);
    const hid_t space = checked(H5Screate(H5S_SCALAR), name);
    const Closer close_space(space, H5Sclose);
    const hid_t attribute = checked(H5Acreate_by_name(file, object.c_str(), name.c_str(), type,
                                                      space, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT),
                                    name);
    const Closer close_attribute(attribute, H5Aclose);
    check(H5Awrite(attribute, type, value.data()), name);
}

void change_integer(hid_t file, const std::string& path, std::size_t index, std::int64_t value) {
    const hid_t dataset = checked(H5Dopen2(file, path.c_str(), H5P_DEFAULT), path);
    const Closer close_dataset(dataset, H5Dclose);
    const hid_t space = checked(H5Dget_space(dataset), path);
    const Closer close_space(space, H5Sclose);
    const auto count = H5Sget_simple_extent_npoints(space);
    if (count < 0) {
        throw std::runtime_error("HDF5 falhou em " + path);
    }
    std::vector<std::int64_t> values(static_cast<std::size_t>(count));
    check(H5Dread(dataset, H5T_NATIVE_INT64, H5S_ALL, H5S_ALL, H5P_DEFAULT, values.data()), path);
    values.at(index) = value;
    check(H5Dwrite(dataset, H5T_NATIVE_INT64, H5S_ALL, H5S_ALL, H5P_DEFAULT, values.data()), path);
}

} // namespace azfem::test
