#ifndef NAPI_UTILS_H
#define NAPI_UTILS_H

#include <cstdint>
#include <string>
#include <vector>

#include "google/protobuf/message_lite.h"
#include "napi/native_api.h"

namespace NapiUtils {
napi_value GetThis(napi_env env, napi_callback_info info);
std::vector<napi_value> GetArgs(napi_env env, napi_callback_info info, size_t argc);
std::tuple<napi_value, std::vector<napi_value>> GetThisAndArgs(napi_env env, napi_callback_info info, size_t argc);
napi_value CreateUndefined(napi_env env);
template <typename T>
napi_value CreateScalarValue(napi_env env, T value) {
    napi_value result = nullptr;
    if constexpr (std::is_same_v<T, int32_t>) {
        if (napi_create_int32(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to create int32 from value");
            return nullptr;
        }
    } else if constexpr (std::is_same_v<T, uint32_t>) {
        if (napi_create_uint32(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to create uint32 from value");
            return nullptr;
        }
    } else if constexpr (std::is_same_v<T, int64_t>) {
        if (napi_create_bigint_int64(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to create int64 from value");
            return nullptr;
        }
    } else if constexpr (std::is_same_v<T, uint64_t>) {
        if (napi_create_bigint_uint64(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to create uint64 from value");
            return nullptr;
        }
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        if (napi_create_double(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to create double from value");
            return nullptr;
        }
    } else if constexpr (std::is_same_v<T, bool>) {
        if (napi_get_boolean(env, value ? 1 : 0, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to create boolean from value");
            return nullptr;
        }
    } else if constexpr (std::is_same_v<T, std::string>) {
        if (napi_create_string_utf8(env, value.c_str(), value.length(), &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to create string from value");
            return nullptr;
        }
    } else {
        napi_throw_error(env, nullptr, "Unsupported type for primitive value");
    }
    return result;
}
napi_value CreateUInt8Array(napi_env env, const char *data, size_t length);
napi_value CreateArray(napi_env env, const std::vector<napi_value> &elements);
template <typename T>
T GetScalarValue(napi_env env, napi_value value) {
    T result;
    if constexpr (std::is_same_v<T, int32_t>) {
        if (napi_get_value_int32(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to extract int32 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, uint32_t>) {
        if (napi_get_value_uint32(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to extract uint32 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, int64_t>) {
        bool lossless = true;
        if (napi_get_value_bigint_int64(env, value, &result, &lossless)) {
            napi_throw_error(env, nullptr, "Failed to extract int64 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, uint64_t>) {
        bool lossless = true;
        if (napi_get_value_bigint_uint64(env, value, &result, &lossless) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to extract uint64 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        if (napi_get_value_double(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to extract double from napi_value");
            return 0.0;
        }
    } else if constexpr (std::is_same_v<T, bool>) {
        if (napi_get_value_bool(env, value, &result) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to extract boolean from napi_value");
            return false;
        }
    } else if constexpr (std::is_same_v<T, std::string>) {
        size_t length;
        if (napi_get_value_string_utf8(env, value, nullptr, 0, &length) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to get string length from napi_value");
            return T();
        }
        std::string str(length, '\0');
        if (napi_get_value_string_utf8(env, value, &str[0], length + 1, &length) != napi_ok) {
            napi_throw_error(env, nullptr, "Failed to extract string from napi_value");
            return T();
        }
        result = str;
    } else {
        napi_throw_error(env, nullptr, "Unsupported type for extraction from napi_value");
        return T();
    }
    return result;
}
std::string GetUInt8ArrayValue(napi_env env, napi_value value);
napi_value FromBinary(napi_env env, napi_callback_info info, google::protobuf::MessageLite *impl, napi_ref ctorRef,
                      napi_finalize finalizer);
template <typename T>
napi_value ToBinary(napi_env env, napi_callback_info info) {
    static_assert(std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T must inherit from google::protobuf::MessageLite");
    auto thisArg = NapiUtils::GetThis(env, info);
    T *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    auto bin = impl->SerializeAsString();
    return NapiUtils::CreateUInt8Array(env, bin.data(), bin.size());
}
} // namespace NapiUtils

#endif // NAPI_UTILS_H
