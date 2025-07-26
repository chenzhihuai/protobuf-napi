#include "napi/native_api.h"

#ifndef NAPI_UTILS_H
#define NAPI_UTILS_H

#include <vector>

namespace NapiUtils {
napi_value ObtainThis(napi_env env, napi_callback_info info);
napi_value ObtainUndefined(napi_env env);
template <typename T>
napi_value ObtainPrimitiveValue(napi_env env, T value);
napi_value ObtainUInt8Array(napi_env env, const uint8_t* data, size_t length);
napi_value ObtainArray(napi_env env, const std::vector<napi_value>& elements);
template <typename T>
T ExtractFromNapiPrimitiveValue(napi_env env, napi_value value);
} // namespace NapiUtils

#endif // NAPI_UTILS_H
