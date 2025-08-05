#include "example.napi.h"

napi_value InitAllInOne(napi_env env, napi_value exports) {
    Init_example(env, exports);
    return exports;
}
