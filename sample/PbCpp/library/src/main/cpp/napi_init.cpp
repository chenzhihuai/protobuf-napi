#include "pb_lite/napi_init.h"

#include "pb_lite/example.napi.h"
#include "pb_lite/napi_utils.h"

#include "napi/native_api.h"

EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports) {
    napi_property_descriptor desc[] = {
        { "setArenaEnabled", nullptr, NapiUtils::SetArenaEnabled, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "toJsonString", nullptr, NapiUtils::ToJsonString, nullptr, nullptr, nullptr, napi_default, nullptr },
    };
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    InitAllInOne(env, exports);
    return exports;
}
EXTERN_C_END

static napi_module demoModule = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "pbcpp",
    .nm_priv = ((void *)0),
    .reserved = {0},
};

extern "C" __attribute__((constructor)) void RegisterLibraryModule(void) { napi_module_register(&demoModule); }
