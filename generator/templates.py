from __future__ import annotations
from typing import Sequence
from google.protobuf.descriptor_pb2 import (
    DescriptorProto,
    EnumDescriptorProto,
    FieldDescriptorProto,
    FileDescriptorProto,
    ServiceDescriptorProto,
    OneofDescriptorProto,
)
from .utils import get_cpp_type, split_fields, from_napi_value, to_napi_value

import sys


class TemplateRenderer:
    # ---------- 枚举 ----------
    def enum_stub(self, enum: EnumDescriptorProto) -> Sequence[str]:
        return [f"class {enum.name}(int):", "    # TODO(user): 生成枚举值和类型别名", "    ..."]

    # ---------- 消息 ----------
    def message_stub_header(self, msg: DescriptorProto, parent_name: str = "", namespace: str = "") -> Sequence[str]:
        print(msg, file=sys.stderr)
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name
        fields = [
            f"""\
    static napi_value Get{field.name.capitalize()}(napi_env env, napi_callback_info info);
    static napi_value Set{field.name.capitalize()}(napi_env env, napi_callback_info info);
"""
            for field in msg.field
        ]
        oneofs = [f"// oneof {oneof.name}" for oneof in msg.oneof_decl]
        return [
            f"""\
class {message_name}_Stub {{
public:
    {message_name}_Stub() = delete;
    ~{message_name}_Stub() = default;

    static napi_value Init(napi_env env, napi_value exports);
    static void Finalizer(napi_env env, void *data, void *hint) {{
        delete reinterpret_cast<{namespace}::{message_name} *>(data);
    }}

    static napi_ref ctorRef;

private:
    static napi_value New(napi_env env, napi_callback_info info);
    static napi_value ToBinary(napi_env env, napi_callback_info info);
    static napi_value FromBinary(napi_env env, napi_callback_info info);
""",
            *fields,
            *oneofs,
            f"}}; // class {message_name}_Stub",
        ]

    def message_stub(self, msg: DescriptorProto, parent_name: str = "", pkg_name: str = "") -> Sequence[str]:
        print(msg, file=sys.stderr)
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name
        return [f"napi_ref {message_name}_Stub::ctorRef = nullptr;"]

    def message_init_stub(self, msg: DescriptorProto, parent_name: str = "") -> Sequence[str]:
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name
        fields = [
            f'        {{"{field.name}", nullptr, nullptr, Get{field.name.capitalize()}, Set{field.name.capitalize()}, nullptr, napi_default, nullptr}},'
            for field in msg.field
        ]
        return [
            f"""\
napi_value {message_name}_Stub::Init(napi_env env, napi_value exports) {{
    napi_property_descriptor properties[] = {{
""",
            *fields,
            f"""
        {{"toBinary", nullptr, ToBinary, nullptr, nullptr, nullptr, napi_default, nullptr}},
        {{"fromBinary", nullptr, FromBinary, nullptr, nullptr, nullptr, napi_static, nullptr}},
    }};
    napi_value ctor = nullptr;
    napi_define_class(env, "{message_name}", NAPI_AUTO_LENGTH, New, nullptr, sizeof(properties) / sizeof(properties[0]),
                    properties, &ctor);
    napi_create_reference(env, ctor, 1, &ctorRef);
    napi_set_named_property(env, exports, "{message_name}", ctor);
    return exports;
}}
""",
        ]

    def message_ctor_stub(self, msg: DescriptorProto, parent_name: str = "", pkg_name: str = "") -> Sequence[str]:
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name
        required_fields, optional_fields = split_fields(msg)
        required_fields = [
            f"""\
    {from_napi_value(field, f"args[{i}]", pkg_name)};\
"""
            for i, field in enumerate(required_fields)
        ]
        total = len(msg.field)
        optional_fields = [
            f"""\
    case {total - i}: // fallthrough
        {from_napi_value(field, f"args[{total - i - 1}]", pkg_name)};\
"""
            for i, field in enumerate(reversed(optional_fields), len(required_fields))
        ]
        return [
            f"""\
napi_value {message_name}_Stub::New(napi_env env, napi_callback_info info) {{
    auto [thisArg, args] = NapiUtils::GetThisAndArgs(env, info, {total});
    if (args.size() == 0) {{
        return thisArg;
    }}

    auto *impl = new {pkg_name.replace(".", "::")}::{message_name}();
""",
            *required_fields,
            """\
    switch (args.size()) {\
""",
            *optional_fields,
            """\
    default:
        break;
    }\
""",
            """\
    napi_wrap(env, thisArg, impl, Finalizer, nullptr, nullptr);
    return thisArg;
}
""",
        ]

    def message_to_binary_stub(self, msg: DescriptorProto, parent_name: str = "", pkg_name: str = "") -> Sequence[str]:
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name
        namespace = pkg_name.replace(".", "::")
        return [
            f"""\
napi_value {message_name}_Stub::ToBinary(napi_env env, napi_callback_info info) {{
    return NapiUtils::ToBinary<{namespace}::{message_name}>(env, info);
}}
""",
        ]

    def message_from_binary_stub(
        self, msg: DescriptorProto, parent_name: str = "", pkg_name: str = ""
    ) -> Sequence[str]:
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name
        namespace = pkg_name.replace(".", "::")
        return [
            f"""\
napi_value {message_name}_Stub::FromBinary(napi_env env, napi_callback_info info) {{
    {namespace}::{message_name} *impl = new {namespace}::{message_name}();
    return NapiUtils::FromBinary(env, info, impl, ctorRef, Finalizer);
}}
""",
        ]

    # ---------- 字段 ----------
    def field_stub(self, field: FieldDescriptorProto, msg_name: str, pkg_name: str) -> Sequence[str]:
        return [
            f"""\
napi_value {msg_name}_Stub::Get{field.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto thisArg = NapiUtils::GetThis(env, info);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    return {to_napi_value(field, pkg_name)};
}}
""",
            f"""\
napi_value {msg_name}_Stub::Set{field.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto [thisArg, args] = NapiUtils::GetThisAndArgs(env, info, 1);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    {from_napi_value(field, "args[0]", pkg_name)};
    return NapiUtils::CreateUndefined(env);
}}
""",
        ]

    # ---------- oneof ----------
    def oneof_stub(self, oneof: OneofDescriptorProto, parent) -> Sequence[str]:
        return [f"# TODO(user): 生成 {oneof.name} 的 oneof 存根"]

    # ---------- 服务 ----------
    def service_stub(self, svc) -> Sequence[str]:
        return [f"class {svc.name}Stub:", "    # TODO(user): 生成 RPC 方法存根"]

    # ---------- 扩展 ----------
    def extension_stub(self, ext) -> Sequence[str]:
        return [f"// TODO(user): 生成扩展字段 {ext.name} 的存根"]

    # ---------- 文件选项 ----------
    def file_options_stub(self, options) -> Sequence[str]:
        return ["// TODO(user): 根据文件级选项生成代码"]
