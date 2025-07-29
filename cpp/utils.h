#ifndef NAPI_UTILS_H
#define NAPI_UTILS_H

#include <cstdint>
#include <string>
#include <vector>

#include "google/protobuf/message_lite.h"
#include "hilog/log.h"
#include "napi/native_api.h"

#undef LOG_DOMAIN
#undef LOG_TAG
#define LOG_DOMAIN 0x3200   // 自定义业务域
#define LOG_TAG "PbCpp"     // 日志标签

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
            OH_LOG_ERROR(LOG_APP, "Failed to create int32 from %{public}d", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "Info: Created int32 from %{public}d", value);
        }
    } else if constexpr (std::is_same_v<T, uint32_t>) {
        if (napi_create_uint32(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to create uint32 from %{public}u", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "Info: Created uint32 from %{public}u", value);
        }
    } else if constexpr (std::is_same_v<T, int64_t>) {
        if (napi_create_bigint_int64(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to create int64 from %{public}lld", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "Info: Created int64 from %{public}lld", value);
        }
    } else if constexpr (std::is_same_v<T, uint64_t>) {
        if (napi_create_bigint_uint64(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to create uint64 from %{public}llu", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "Info: Created uint64 from %{public}llu", value);
        }
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        if (napi_create_double(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to create double from %{public}f", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "Info: Created double from %{public}f", value);
        }
    } else if constexpr (std::is_same_v<T, bool>) {
        if (napi_get_boolean(env, value ? 1 : 0, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to create boolean from from %{public}s", value ? "true" : "false");
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "Info: Created bool from %{public}s", value ? "true" : "false");
        }
    } else if constexpr (std::is_same_v<T, std::string>) {
        if (napi_create_string_utf8(env, value.c_str(), value.size(), &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to create string from %{public}s", value.c_str());
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "Info: Created string from %{public}s", value.c_str());
        }
    } else {
        OH_LOG_ERROR(LOG_APP, "Unsupported type for primitive value");
        return CreateUndefined(env);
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
            OH_LOG_ERROR(LOG_APP, "Failed to extract int32 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, uint32_t>) {
        if (napi_get_value_uint32(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to extract uint32 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, int64_t>) {
        bool lossless = true;
        if (napi_get_value_bigint_int64(env, value, &result, &lossless)) {
            OH_LOG_ERROR(LOG_APP, "Failed to extract int64 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, uint64_t>) {
        bool lossless = true;
        if (napi_get_value_bigint_uint64(env, value, &result, &lossless) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to extract uint64 from napi_value");
            return 0;
        }
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        if (napi_get_value_double(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to extract double from napi_value");
            return 0.0;
        }
    } else if constexpr (std::is_same_v<T, bool>) {
        if (napi_get_value_bool(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to extract boolean from napi_value");
            return false;
        }
    } else if constexpr (std::is_same_v<T, std::string>) {
        size_t length;
        if (napi_get_value_string_utf8(env, value, nullptr, 0, &length) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to get string length from napi_value");
            return T();
        }
        std::string str(length, '\0');
        if (napi_get_value_string_utf8(env, value, &str[0], length + 1, &length) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "Failed to extract string from napi_value");
            return T();
        }
        result = str;
    } else {
        OH_LOG_ERROR(LOG_APP, "Unsupported type for extraction from napi_value");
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
template <typename T>
T* Unwrap(napi_env env, napi_value arg) {
    static_assert(std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T must inherit from google::protobuf::MessageLite");
    T *impl = nullptr;
    napi_unwrap(env, arg, reinterpret_cast<void **>(&impl));
    if (impl == nullptr) {
        OH_LOG_ERROR(LOG_APP, "Failed to unwrap from napi_value");
    }
    return impl;
}
template <typename T, typename Stub>
napi_value Wrap(napi_env env, const T& cppValue) {
    static_assert(std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T must inherit from google::protobuf::MessageLite");
    napi_value ctor = nullptr;
    napi_value ins = nullptr;
    napi_get_reference_value(env, Stub::ctorRef, &ctor);
    napi_new_instance(env, ctor, 0, nullptr, &ins);
    T *copy = new T();
    copy->CopyFrom(cppValue);
    napi_wrap(env, ins, copy, Stub::Finalizer, nullptr, nullptr);
    return ins;
}
} // namespace NapiUtils

#endif // NAPI_UTILS_H
