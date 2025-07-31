#ifndef NAPI_UTILS_H
#define NAPI_UTILS_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>

#include "google/protobuf/message_lite.h"
#include "google/protobuf/repeated_field.h"
#include "google/protobuf/repeated_ptr_field.h"
#include "hilog/log.h"
#include "napi/native_api.h"

#undef LOG_DOMAIN
#undef LOG_TAG
#define LOG_DOMAIN 0x3200 // 自定义业务域
#define LOG_TAG "PbCpp"   // 日志标签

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
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to create int32 from %{public}d", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Created int32 from %{public}d", value);
        }
    } else if constexpr (std::is_same_v<T, uint32_t>) {
        if (napi_create_uint32(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to create uint32 from %{public}u", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Created uint32 from %{public}u", value);
        }
    } else if constexpr (std::is_same_v<T, int64_t>) {
        if (napi_create_bigint_int64(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to create int64 from %{public}lld", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Created int64 from %{public}lld", value);
        }
    } else if constexpr (std::is_same_v<T, uint64_t>) {
        if (napi_create_bigint_uint64(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to create uint64 from %{public}llu", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Created uint64 from %{public}llu", value);
        }
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        if (napi_create_double(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to create double from %{public}f", value);
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Created double from %{public}f", value);
        }
    } else if constexpr (std::is_same_v<T, bool>) {
        if (napi_get_boolean(env, value ? 1 : 0, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to create boolean from from %{public}s", value ? "true" : "false");
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Created bool from %{public}s", value ? "true" : "false");
        }
    } else if constexpr (std::is_same_v<T, std::string>) {
        if (napi_create_string_utf8(env, value.c_str(), value.size(), &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to create string from %{public}s", value.c_str());
            return CreateUndefined(env);
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Created string from %{public}s", value.c_str());
        }
    } else {
        OH_LOG_ERROR(LOG_APP, "[NU] Unsupported type for primitive value");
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
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to extract int32");
            return 0;
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Extracted int32 %{public}d", result);
        }
    } else if constexpr (std::is_same_v<T, uint32_t>) {
        if (napi_get_value_uint32(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to extract uint32");
            return 0;
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Extracted uint32 %{public}u", result);
        }
    } else if constexpr (std::is_same_v<T, int64_t>) {
        bool lossless = true;
        if (napi_get_value_bigint_int64(env, value, &result, &lossless)) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to extract int64");
            return 0;
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Extracted int64 %{public}lld", result);
        }
    } else if constexpr (std::is_same_v<T, uint64_t>) {
        bool lossless = true;
        if (napi_get_value_bigint_uint64(env, value, &result, &lossless) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to extract uint64");
            return 0;
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Extracted uint64 %{public}llu", result);
        }
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        if (napi_get_value_double(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to extract double");
            return 0.0;
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Extracted float/double %{public}f", result);
        }
    } else if constexpr (std::is_same_v<T, bool>) {
        if (napi_get_value_bool(env, value, &result) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to extract boolean");
            return false;
        } else {
            OH_LOG_INFO(LOG_APP, "[NU] Extracted bool %{public}s", result ? "true" : "false");
        }
    } else if constexpr (std::is_same_v<T, std::string>) {
        size_t length;
        if (napi_get_value_string_utf8(env, value, nullptr, 0, &length) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to get string length");
            return T();
        }
        std::string str(length, '\0');
        if (napi_get_value_string_utf8(env, value, &str[0], length + 1, &length) != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to extract string");
            return T();
        } else {
            result = str;
            OH_LOG_INFO(LOG_APP, "[NU] Extracted string %{public}s", result.c_str());
        }
    } else {
        OH_LOG_ERROR(LOG_APP, "[NU] Unsupported type for extraction");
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
T *Unwrap(napi_env env, napi_value arg) {
    static_assert(std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T must inherit from google::protobuf::MessageLite");
    T *impl = nullptr;
    napi_unwrap(env, arg, reinterpret_cast<void **>(&impl));
    if (impl == nullptr) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to unwrap from napi_value");
    }
    return impl;
}
template <typename T, typename Stub>
napi_value Wrap(napi_env env, const T &cppValue) {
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
napi_value CreateArrayWithValues(napi_env env, const google::protobuf::RepeatedPtrField<std::string> &elements,
                                 bool isBytes = false);
template <typename T, typename Stub>
napi_value CreateArrayWithValues(napi_env env, const google::protobuf::RepeatedPtrField<T> &elements) {
    static_assert(std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T must inherit from google::protobuf::MessageLite");
    napi_value result = nullptr;
    napi_status status = napi_create_array_with_length(env, elements.size(), &result);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to create array from elements");
        return CreateUndefined(env);
    }
    for (size_t i = 0; i < elements.size(); ++i) {
        status = napi_set_element(env, result, i, NapiUtils::Wrap<T, Stub>(env, elements[i]));
        if (status != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to set element %{public}llu in array", i);
            return CreateUndefined(env);
        }
    }
    return result;
}
template <typename T>
napi_value CreateArrayWithValues(napi_env env, const google::protobuf::RepeatedField<T> &elements) {
    static_assert(!std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T mustn't inherit from google::protobuf::MessageLite");
    napi_value result = nullptr;
    napi_status status = napi_create_array_with_length(env, elements.size(), &result);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to create array from elements");
        return CreateUndefined(env);
    }
    for (size_t i = 0; i < elements.size(); ++i) {
        status = napi_set_element(env, result, i, NapiUtils::CreateScalarValue<T>(env, elements[i]));
        if (status != napi_ok) {
            OH_LOG_ERROR(LOG_APP, "[NU] Failed to set element %{public}llu in array", i);
            return CreateUndefined(env);
        }
    }
    return result;
}
void SetFromArrayValue(napi_env env, google::protobuf::RepeatedPtrField<std::string> &repeated, napi_value array,
                       bool isBytes = false);
template <typename T>
void SetFromArrayValue(napi_env env, google::protobuf::RepeatedPtrField<T> &repeated, napi_value array) {
    static_assert(std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T must inherit from google::protobuf::MessageLite");
    repeated.Clear();
    uint32_t length = 0;
    napi_get_array_length(env, array, &length);
    for (uint32_t i = 0; i < length; ++i) {
        napi_value element = nullptr;
        napi_get_element(env, array, i, &element);
        T *ins = nullptr;
        napi_unwrap(env, element, reinterpret_cast<void **>(&ins));
        *repeated.Add() = *ins;
    }
}
template <typename T>
void SetFromArrayValue(napi_env env, google::protobuf::RepeatedField<T> &repeated, napi_value array) {
    static_assert(!std::is_base_of_v<google::protobuf::MessageLite, T>,
                  "T mustn't inherit from google::protobuf::MessageLite");
    repeated.Clear();
    uint32_t length = 0;
    napi_get_array_length(env, array, &length);
    for (uint32_t i = 0; i < length; ++i) {
        napi_value element = nullptr;
        napi_get_element(env, array, i, &element);
        repeated.Add(NapiUtils::GetScalarValue<T>(env, element));
    }
}

// Create NAPI object from C++ map
template<typename KeyType, typename ValueType>
napi_value CreateMapObject(napi_env env, const std::map<KeyType, ValueType>& cppMap) {
    napi_value result = nullptr;
    napi_status status = napi_create_object(env, &result);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to create map object");
        return CreateUndefined(env);
    }

    for (const auto& pair : cppMap) {
        napi_value key = nullptr;
        napi_value value = nullptr;

        // Convert key to NAPI value
        if constexpr (std::is_same_v<KeyType, std::string>) {
            key = CreateScalarValue<std::string>(env, pair.first);
        } else if constexpr (std::is_arithmetic_v<KeyType>) {
            key = CreateScalarValue<KeyType>(env, pair.first);
        } else {
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map key type");
            continue;
        }

        // Convert value to NAPI value
        if constexpr (std::is_arithmetic_v<ValueType> || std::is_same_v<ValueType, std::string> || std::is_same_v<ValueType, bool>) {
            value = CreateScalarValue<ValueType>(env, pair.second);
        } else {
            // For complex types like messages, you'd need specific handling
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map value type");
            continue;
        }

        if (key != nullptr && value != nullptr) {
            // For string keys, use named property
            if constexpr (std::is_same_v<KeyType, std::string>) {
                status = napi_set_named_property(env, result, pair.first.c_str(), value);
            } else {
                // For numeric keys, convert to string first
                std::string keyStr = std::to_string(pair.first);
                status = napi_set_named_property(env, result, keyStr.c_str(), value);
            }

            if (status != napi_ok) {
                OH_LOG_ERROR(LOG_APP, "[NU] Failed to set map property");
            }
        }
    }

    return result;
}

// Extract C++ map from NAPI object
template<typename KeyType, typename ValueType>
std::map<KeyType, ValueType> GetMapValue(napi_env env, napi_value value) {
    std::map<KeyType, ValueType> result;

    // Check if it's an object
    napi_valuetype valueType;
    napi_status status = napi_typeof(env, value, &valueType);
    if (status != napi_ok || valueType != napi_object) {
        OH_LOG_ERROR(LOG_APP, "[NU] Expected object for map conversion");
        return result;
    }

    // Get property names
    napi_value propertyNames = nullptr;
    status = napi_get_property_names(env, value, &propertyNames);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to get property names");
        return result;
    }

    // Get array length
    uint32_t length = 0;
    status = napi_get_array_length(env, propertyNames, &length);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to get property names length");
        return result;
    }

    // Iterate through properties
    for (uint32_t i = 0; i < length; i++) {
        napi_value propertyName = nullptr;
        status = napi_get_element(env, propertyNames, i, &propertyName);
        if (status != napi_ok) {
            continue;
        }

        napi_value propertyValue = nullptr;
        status = napi_get_property(env, value, propertyName, &propertyValue);
        if (status != napi_ok) {
            continue;
        }

        // Convert key
        KeyType key;
        if constexpr (std::is_same_v<KeyType, std::string>) {
            key = GetScalarValue<std::string>(env, propertyName);
        } else if constexpr (std::is_arithmetic_v<KeyType>) {
            std::string keyStr = GetScalarValue<std::string>(env, propertyName);
            if constexpr (std::is_integral_v<KeyType>) {
                key = static_cast<KeyType>(std::stoll(keyStr));
            } else {
                key = static_cast<KeyType>(std::stod(keyStr));
            }
        } else {
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map key type for extraction");
            continue;
        }

        // Convert value
        ValueType val;
        if constexpr (std::is_arithmetic_v<ValueType> || std::is_same_v<ValueType, std::string> || std::is_same_v<ValueType, bool>) {
            val = GetScalarValue<ValueType>(env, propertyValue);
        } else {
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map value type for extraction");
            continue;
        }

        result[key] = val;
    }

    return result;
}

template<typename ProtoMapType>
napi_value CreateProtoMapObject(napi_env env, const ProtoMapType& protoMap) {
    napi_value result = nullptr;
    napi_status status = napi_create_object(env, &result);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to create proto map object");
        return CreateUndefined(env);
    }

    for (const auto& pair : protoMap) {
        napi_value key = nullptr;
        napi_value value = nullptr;

        using KeyType = typename ProtoMapType::key_type;
        using ValueType = typename ProtoMapType::mapped_type;

        // 转换key - 支持protobuf所有有效的key类型
        if constexpr (std::is_same_v<KeyType, std::string>) {
            key = CreateScalarValue<std::string>(env, pair.first);
        } else if constexpr (std::is_integral_v<KeyType>) {
            key = CreateScalarValue<KeyType>(env, pair.first);
        } else {
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map key type");
            continue;
        }

        // 转换value - 支持除map外的所有类型
        if constexpr (std::is_arithmetic_v<ValueType> || std::is_same_v<ValueType, std::string> || std::is_same_v<ValueType, bool>) {
            value = CreateScalarValue<ValueType>(env, pair.second);
        } else if constexpr (std::is_base_of_v<google::protobuf::MessageLite, ValueType>) {
            // 对于消息类型，需要特殊处理
            // 这里假设每个消息类型都有对应的Stub类
            value = Wrap<ValueType, typename ValueType::Stub>(env, pair.second);
        } else if constexpr (std::is_enum_v<ValueType>) {
            value = CreateScalarValue<int32_t>(env, static_cast<int32_t>(pair.second));
        } else {
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map value type");
            continue;
        }

        if (key != nullptr && value != nullptr) {
            if constexpr (std::is_same_v<KeyType, std::string>) {
                status = napi_set_named_property(env, result, pair.first.c_str(), value);
            } else {
                // 数字key转为字符串属性名
                std::string keyStr = std::to_string(pair.first);
                status = napi_set_named_property(env, result, keyStr.c_str(), value);
            }

            if (status != napi_ok) {
                OH_LOG_ERROR(LOG_APP, "[NU] Failed to set proto map property");
            }
        }
    }

    return result;
}

// 改进的map字段设置函数
template<typename MessageType, typename MapFieldType>
void SetProtoMapField(napi_env env, MessageType* message, MapFieldType* mapField, napi_value napiMap) {
    using KeyType = typename MapFieldType::key_type;
    using ValueType = typename MapFieldType::mapped_type;

    // 验证输入是对象
    napi_valuetype valueType;
    napi_status status = napi_typeof(env, napiMap, &valueType);
    if (status != napi_ok || valueType != napi_object) {
        OH_LOG_ERROR(LOG_APP, "[NU] Expected object for map field");
        return;
    }

    // 清空现有map
    mapField->clear();

    // 获取属性名
    napi_value propertyNames = nullptr;
    status = napi_get_property_names(env, napiMap, &propertyNames);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to get property names");
        return;
    }

    uint32_t length = 0;
    status = napi_get_array_length(env, propertyNames, &length);
    if (status != napi_ok) {
        OH_LOG_ERROR(LOG_APP, "[NU] Failed to get property names length");
        return;
    }

    // 遍历属性
    for (uint32_t i = 0; i < length; i++) {
        napi_value propertyName = nullptr;
        status = napi_get_element(env, propertyNames, i, &propertyName);
        if (status != napi_ok) continue;

        napi_value propertyValue = nullptr;
        status = napi_get_property(env, napiMap, propertyName, &propertyValue);
        if (status != napi_ok) continue;

        // 转换key
        KeyType key;
        if constexpr (std::is_same_v<KeyType, std::string>) {
            key = GetScalarValue<std::string>(env, propertyName);
        } else if constexpr (std::is_integral_v<KeyType>) {
            std::string keyStr = GetScalarValue<std::string>(env, propertyName);
            try {
                if constexpr (std::is_signed_v<KeyType>) {
                    key = static_cast<KeyType>(std::stoll(keyStr));
                } else {
                    key = static_cast<KeyType>(std::stoull(keyStr));
                }
            } catch (const std::exception& e) {
                OH_LOG_ERROR(LOG_APP, "[NU] Failed to convert key: %{public}s", e.what());
                continue;
            }
        } else {
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map key type");
            continue;
        }

        // 转换value
        ValueType val;
        if constexpr (std::is_arithmetic_v<ValueType> || std::is_same_v<ValueType, std::string> || std::is_same_v<ValueType, bool>) {
            val = GetScalarValue<ValueType>(env, propertyValue);
        } else if constexpr (std::is_base_of_v<google::protobuf::MessageLite, ValueType>) {
            ValueType* unwrapped = Unwrap<ValueType>(env, propertyValue);
            if (unwrapped) {
                val.CopyFrom(*unwrapped);
            } else {
                continue;
            }
        } else if constexpr (std::is_enum_v<ValueType>) {
            int32_t enumValue = GetScalarValue<int32_t>(env, propertyValue);
            val = static_cast<ValueType>(enumValue);
        } else {
            OH_LOG_ERROR(LOG_APP, "[NU] Unsupported map value type");
            continue;
        }

        // 设置到protobuf map中
        (*mapField)[key] = val;
    }
}

} // namespace NapiUtils

#endif // NAPI_UTILS_H
