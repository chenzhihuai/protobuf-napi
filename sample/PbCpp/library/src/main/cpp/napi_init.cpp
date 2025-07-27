#include <cstdint>

#include "pb_lite/example.pb.h"
#include "pb_lite/utils.h"

#include "napi/native_api.h"

namespace {
class Example {
public:
    static napi_ref ctorRef;

    Example() = delete;
    ~Example() = default;

    static napi_value New(napi_env env, napi_callback_info info) {
        size_t argc = 2;
        napi_value args[2];
        napi_value thisArg = nullptr;
        napi_get_cb_info(env, info, &argc, args, &thisArg, nullptr);
        if (argc == 0) {
            return thisArg;
        }

        auto name = NapiUtils::ExtractFromNapiPrimitiveValue<std::string>(env, args[0]);
        auto id = NapiUtils::ExtractFromNapiPrimitiveValue<int32_t>(env, args[1]);
        auto *impl = new example::Example();
        impl->set_name("Hello, " + name);
        impl->set_id(id + 1);
        napi_wrap(env, thisArg, impl, Finalizer, nullptr, nullptr);
        return thisArg;
    }
    static void Finalizer(napi_env env, void *data, void *hint) { delete reinterpret_cast<example::Example *>(data); }
    static napi_value GetName(napi_env env, napi_callback_info info) {
        auto thisArg = NapiUtils::ObtainThis(env, info);
        example::Example *impl;
        napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
        return NapiUtils::ObtainPrimitiveValue<std::string>(env, impl->name());
    }
    static napi_value SetName(napi_env env, napi_callback_info info) {
        size_t argc = 1;
        napi_value args[1];
        napi_value thisArg = nullptr;
        napi_get_cb_info(env, info, &argc, args, &thisArg, nullptr);
        example::Example *impl;
        napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
        auto name = NapiUtils::ExtractFromNapiPrimitiveValue<std::string>(env, args[0]);
        impl->set_name(name);
        return nullptr;
    }
    static napi_value GetId(napi_env env, napi_callback_info info) {
        auto thisArg = NapiUtils::ObtainThis(env, info);
        example::Example *impl;
        napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
        return NapiUtils::ObtainPrimitiveValue(env, impl->id());
    }
    static napi_value SetId(napi_env env, napi_callback_info info) {
        size_t argc = 1;
        napi_value args[1];
        napi_value thisArg = nullptr;
        napi_get_cb_info(env, info, &argc, args, &thisArg, nullptr);
        example::Example *impl;
        napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
        auto id = NapiUtils::ExtractFromNapiPrimitiveValue<int32_t>(env, args[0]);
        impl->set_id(id);
        return nullptr;
    }
    static napi_value FromBinary(napi_env env, napi_callback_info info) {
        size_t argc = 1;
        napi_value args[1];
        napi_get_cb_info(env, info, &argc, args, nullptr, nullptr);

        napi_value ctor = nullptr;
        napi_value thisArg = nullptr;
        napi_get_reference_value(env, ctorRef, &ctor);
        napi_new_instance(env, ctor, 0, nullptr, &thisArg);

        napi_typedarray_type type;
        size_t length = 0;
        void *dataPtr = nullptr;
        napi_get_typedarray_info(env, args[0], &type, &length, &dataPtr, nullptr, nullptr);

        example::Example *impl = new example::Example();
        impl->ParseFromArray(dataPtr, length);
        napi_wrap(env, thisArg, impl, Finalizer, nullptr, nullptr);
        return thisArg;
    }
    static napi_value ToBinary(napi_env env, napi_callback_info info) {
        napi_value thisArg = nullptr;
        napi_get_cb_info(env, info, nullptr, nullptr, &thisArg, nullptr);
        example::Example *impl = nullptr;
        napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
        auto bin = impl->SerializeAsString();
        return NapiUtils::ObtainUInt8Array(env, reinterpret_cast<uint8_t *>(bin.data()), bin.size());
    }

    static napi_value Init(napi_env env, napi_value exports) {
        napi_property_descriptor properties[] = {
            {"name", nullptr, nullptr, GetName, SetName, nullptr, napi_default, nullptr},
            {"id", nullptr, nullptr, GetId, SetId, nullptr, napi_default, nullptr},
            {"toBinary", nullptr, ToBinary, nullptr, nullptr, nullptr, napi_default, nullptr},
            {"fromBinary", nullptr, FromBinary, nullptr, nullptr, nullptr, napi_static, nullptr},
        };
        napi_value ctor = nullptr;
        napi_define_class(env, "Example", NAPI_AUTO_LENGTH, New, nullptr, sizeof(properties) / sizeof(properties[0]),
                          properties, &ctor);
        napi_create_reference(env, ctor, 1, &ctorRef);
        napi_set_named_property(env, exports, "Example", ctor);
        return exports;
    }
};

napi_ref Example::ctorRef = nullptr;
} // namespace

EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports) {
//    napi_property_descriptor desc[] = {
//        { "add", nullptr, Add, nullptr, nullptr, nullptr, napi_default, nullptr }
//    };
//    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    Example::Init(env, exports);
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
