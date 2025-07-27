#include "utils.h"

napi_value NapiUtils::ObtainThis(napi_env env, napi_callback_info info)
{
    napi_value thisArg;
    auto status = napi_get_cb_info(env, info, nullptr, nullptr, &thisArg, nullptr);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to get thisArg");
        return nullptr;
    }
    return thisArg;
}

napi_value NapiUtils::ObtainUndefined(napi_env env)
{
    napi_value undefined;
    auto status = napi_get_undefined(env, &undefined);
    if (status != napi_ok) {
        napi_throw_error(env, nullptr, "Failed to get undefined");
        return nullptr;
    }
    return undefined;
}

napi_value NapiUtils::ObtainUInt8Array(napi_env env, const uint8_t* data, size_t length)
{
    napi_value buffer = nullptr;
    void* bufferData = nullptr;
    napi_status status = napi_create_arraybuffer(env, length, reinterpret_cast<void**>(&bufferData), &buffer);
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

napi_value NapiUtils::ObtainArray(napi_env env, const std::vector<napi_value>& elements)
{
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

std::string NapiUtils::ExtractFromNapiUInt8Array(napi_env env, napi_value value)
{
    return "";
}
