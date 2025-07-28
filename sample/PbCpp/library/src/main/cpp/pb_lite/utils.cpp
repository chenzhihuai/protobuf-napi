#include "utils.h"

napi_value NapiUtils::GetThis(napi_env env, napi_callback_info info) {
    napi_value thisArg;
    auto status = napi_get_cb_info(env, info, nullptr, nullptr, &thisArg, nullptr);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to get this");
        return nullptr;
    }
    return thisArg;
}

std::vector<napi_value> NapiUtils::GetArgs(napi_env env, napi_callback_info info, size_t argc) {
    std::vector<napi_value> args(argc, nullptr);
    auto status = napi_get_cb_info(env, info, &argc, args.data(), nullptr, nullptr);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to get args");
        return {};
    }
    args.resize(argc);
    return args;
}

std::tuple<napi_value, std::vector<napi_value>> NapiUtils::GetThisAndArgs(napi_env env, napi_callback_info info,
                                                                          size_t argc) {
    napi_value thisArg = nullptr;
    std::vector<napi_value> args(argc, nullptr);
    auto status = napi_get_cb_info(env, info, &argc, args.data(), &thisArg, nullptr);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to get this and args");
        return {};
    }
    args.resize(argc);
    return {thisArg, std::move(args)};
}

napi_value NapiUtils::CreateUndefined(napi_env env) {
    napi_value undefined;
    auto status = napi_get_undefined(env, &undefined);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to get undefined");
        return nullptr;
    }
    return undefined;
}

napi_value NapiUtils::CreateUInt8Array(napi_env env, const char *data, size_t length) {
    napi_value buffer = nullptr;
    void *bufferData = nullptr;
    napi_status status = napi_create_arraybuffer(env, length, &bufferData, &buffer);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to create arraybuffer from data");
        return nullptr;
    }
    std::memcpy(bufferData, data, length);
    napi_value result = nullptr;
    status = napi_create_typedarray(env, napi_uint8_array, length, buffer, 0, &result);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to create uint8array from arraybuffer");
        return nullptr;
    }
    return result;
}

std::string NapiUtils::GetUInt8ArrayValue(napi_env env, napi_value value) {
    bool isTypedArray = false;
    napi_is_typedarray(env, value, &isTypedArray);
    if (!isTypedArray) {
        napi_throw_type_error(env, nullptr, "Expected Uint8Array");
        return {};
    }

    napi_typedarray_type type;
    size_t byteLength = 0;
    void *data = nullptr;

    if (auto status = napi_get_typedarray_info(env, value, &type, &byteLength, &data, nullptr, nullptr);
        status != napi_ok || type != napi_uint8_array) {
        napi_throw_error(env, nullptr, ("Failed to extract UInt8Array from napi_value, status: " + std::to_string(status) + ", actual type: " + std::to_string(type)).c_str());
        return {};
    }
    
    return std::string(reinterpret_cast<const char *>(data), byteLength);
}

napi_value NapiUtils::CreateArray(napi_env env, const std::vector<napi_value> &elements) {
    napi_value result = nullptr;
    napi_status status = napi_create_array_with_length(env, elements.size(), &result);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to create array from elements");
        return nullptr;
    }
    for (size_t i = 0; i < elements.size(); ++i) {
        status = napi_set_element(env, result, i, elements[i]);
        if (status != napi_ok) {
            napi_throw_error(env, nullptr, ("Failed to set element " + std::to_string(i) + " in array").c_str());
            return nullptr;
        }
    }
    return result;
}

napi_value NapiUtils::FromBinary(napi_env env, napi_callback_info info, google::protobuf::MessageLite *impl,
                                 napi_ref ctorRef, napi_finalize finalizer) {
    auto args = NapiUtils::GetArgs(env, info, 1);
    napi_value ctor = nullptr;
    napi_value thisArg = nullptr;
    napi_get_reference_value(env, ctorRef, &ctor);
    napi_new_instance(env, ctor, 0, nullptr, &thisArg);

    napi_typedarray_type type;
    size_t length = 0;
    void *dataPtr = nullptr;
    napi_get_typedarray_info(env, args[0], &type, &length, &dataPtr, nullptr, nullptr);

    impl->ParseFromArray(dataPtr, length);
    napi_wrap(env, thisArg, impl, finalizer, nullptr, nullptr);
    return thisArg;
}
