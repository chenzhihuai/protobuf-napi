from typing import Sequence
from google.protobuf.descriptor_pb2 import (
    DescriptorProto,
    EnumDescriptorProto,
    FieldDescriptorProto,
    FileDescriptorProto,
    ServiceDescriptorProto,
    OneofDescriptorProto,
)
from google.protobuf.descriptor_pool import DescriptorPool
from .utils import get_ts_type, get_ts_oneof_type, split_fields, from_napi_value, to_napi_value, collect_oneof_fields, is_map

import sys


class TemplateRenderer:
    def __init__(self, pool: DescriptorPool) -> None:
        self.pool = pool

    # ---------- 枚举 ----------
    def enum_stub(self, enum: EnumDescriptorProto) -> Sequence[str]:
        return [f"class {enum.name}(int):", "    # TODO(user): 生成枚举值和类型别名", "    ..."]

    ################################## .napi.h ###################################

    # ---------- 消息 ----------
    def message_stub_header(self, msg: DescriptorProto, parent_name: str = "", namespace: str = "") -> Sequence[str]:
        print(msg, file=sys.stderr)
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name

        # Skip map entry types - they don't need stub classes
        if msg.options and msg.options.map_entry:
            return []

        fields = [
            f"""\
    static napi_value Get{field.name.capitalize()}(napi_env env, napi_callback_info info);
    static napi_value Set{field.name.capitalize()}(napi_env env, napi_callback_info info);
"""
            for field in msg.field
            if not field.HasField("oneof_index")
        ]
        oneofs = [
            f"""\
    static napi_value Get{field.name.capitalize()}(napi_env env, napi_callback_info info);
    static napi_value Set{field.name.capitalize()}(napi_env env, napi_callback_info info);
"""
            for field in msg.oneof_decl
        ]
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

    ################################## .napi.cc ###################################

    def message_stub(self, msg: DescriptorProto, parent_name: str = "", pkg_name: str = "") -> Sequence[str]:
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name

        # Skip map entry types
        if msg.options and msg.options.map_entry:
            return []

        return [f"napi_ref {message_name}_Stub::ctorRef = nullptr;"]

    def message_init_stub(self, msg: DescriptorProto, parent_name: str = "") -> Sequence[str]:
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name

        # Skip map entry types
        if msg.options and msg.options.map_entry:
            return []

        fields = [
            f'        {{"{field.name}", nullptr, nullptr, Get{field.name.capitalize()}, Set{field.name.capitalize()}, nullptr, napi_default, nullptr}},'
            for field in msg.field
            if not field.HasField("oneof_index")
        ]
        fields.extend(
            [
                f'        {{"{field.name}", nullptr, nullptr, Get{field.name.capitalize()}, Set{field.name.capitalize()}, nullptr, napi_default, nullptr}},'
                for field in msg.oneof_decl
            ]
        )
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
        """
        生成消息的构造函数
        消息的字段在构造函数中的排序为：required 字段、非 required 字段、oneof 字段，同类别中按照定义先后顺序排序
        """
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name

        # Skip map entry types
        if msg.options and msg.options.map_entry:
            return []

        required_fields, optional_fields = split_fields(msg)
        required_fields = [
            f"""\
    {from_napi_value(field, f"args[{i}]", pkg_name, self.pool, msg)};\
"""
            for i, field in enumerate(required_fields)
            if not field.HasField("oneof_index")
        ]
        total = len([1 for field in msg.field if not field.HasField("oneof_index")])
        optional_fields = [
            f"""\
    case {total - i}: // fallthrough
        {from_napi_value(field, f"args[{total - i - 1}]", pkg_name, self.pool, msg)};\
"""
            for i, field in enumerate(reversed(optional_fields), len(required_fields))
            if not field.HasField("oneof_index")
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

        # Skip map entry types
        if msg.options and msg.options.map_entry:
            return []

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

        # Skip map entry types
        if msg.options and msg.options.map_entry:
            return []

        return [
            f"""\
napi_value {message_name}_Stub::FromBinary(napi_env env, napi_callback_info info) {{
    {namespace}::{message_name} *impl = new {namespace}::{message_name}();
    return NapiUtils::FromBinary(env, info, impl, ctorRef, Finalizer);
}}
""",
        ]

    # ---------- 字段 ----------
    def field_stub(self, field: FieldDescriptorProto, msg_name: str, pkg_name: str, msg: DescriptorProto = None) -> Sequence[str]:
        if field.HasField("oneof_index"):
            return []

    def field_stub(self, field: FieldDescriptorProto, msg_name: str, pkg_name: str, msg: DescriptorProto = None) -> Sequence[str]:
        if field.HasField("oneof_index"):
            return []

    def field_stub(self, field: FieldDescriptorProto, msg_name: str, pkg_name: str, msg: DescriptorProto = None) -> Sequence[str]:
        if field.HasField("oneof_index"):
            return []

    def field_stub(self, field: FieldDescriptorProto, msg_name: str, pkg_name: str, msg: DescriptorProto = None) -> Sequence[str]:
        if field.HasField("oneof_index"):
            return []

        # Skip generating field methods for map entry types
        # Method 1: Check by message name pattern (map entries typically end with "Entry")
        if msg_name.endswith("Entry") and ("_" in msg_name):
            return []

        # Method 2: Check if message has options.map_entry = true
        if msg:
            try:
                if hasattr(msg, 'options') and msg.options and getattr(msg.options, 'map_entry', False):
                    return []
            except Exception:
                pass

        # Check if this is a map field
        if msg and is_map(field, msg):
            return [
                f"""\
napi_value {msg_name}_Stub::Get{field.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto thisArg = NapiUtils::GetThis(env, info);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    return {to_napi_value(field, pkg_name, msg)};
}}
""",
                f"""\
napi_value {msg_name}_Stub::Set{field.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto [thisArg, args] = NapiUtils::GetThisAndArgs(env, info, 1);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    {from_napi_value(field, "args[0]", pkg_name, msg)};
    return NapiUtils::CreateUndefined(env);
}}
""",
            ]
        else:
            # Regular field handling
            return [
                f"""\
napi_value {msg_name}_Stub::Get{field.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto thisArg = NapiUtils::GetThis(env, info);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    return {to_napi_value(field, pkg_name, self.pool, msg)};
}}
""",
                f"""\
napi_value {msg_name}_Stub::Set{field.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto [thisArg, args] = NapiUtils::GetThisAndArgs(env, info, 1);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    {from_napi_value(field, "args[0]", pkg_name, self.pool, msg)};
    return NapiUtils::CreateUndefined(env);
}}
""",
            ]

    # ---------- oneof ----------
    def oneof_stub(
        self, oneof: OneofDescriptorProto, fields: list[FieldDescriptorProto], msg_name: str, pkg_name: str
    ) -> Sequence[str]:
        capitalize_initial_letter = lambda s: s[0].upper() + s[1:]
        oneof_kind_in_cc = lambda name: "".join([capitalize_initial_letter(part) for part in name.split("_")])
        cases_in_getter = [
            f"""\
    case {msg_name}::k{oneof_kind_in_cc(field.name)}: {{
        case_ = NapiUtils::CreateScalarValue<std::string>(env, "{field.name}");
        value = {to_napi_value(field, pkg_name, self.pool)};
        break;
    }}\
"""
            for field in fields
        ]
        cases_in_setter = [
            f"""\
    if (kase == "{field.name}") {{
        {from_napi_value(field, "value", pkg_name, self.pool)};
        return undefined;
    }}\
"""
            for field in fields
        ]
        return [
            f"""\
napi_value {msg_name}_Stub::Get{oneof.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto thisArg = NapiUtils::GetThis(env, info);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));
    napi_value case_ = nullptr;
    napi_value value = nullptr;
    switch (impl->{oneof.name}_case()) {{\
""",
            *cases_in_getter,
            f"""\
    case {msg_name}::{oneof.name.upper()}_NOT_SET:
        case_ = NapiUtils::CreateUndefined(env);
    }}
    napi_value obj = nullptr;
    napi_create_object(env, &obj);
    napi_set_named_property(env, obj, "case", case_);
    napi_set_named_property(env, obj, "value", value);
    return obj;
}}
""",
            f"""\
napi_value {msg_name}_Stub::Set{oneof.name.capitalize()}(napi_env env, napi_callback_info info) {{
    auto [thisArg, args] = NapiUtils::GetThisAndArgs(env, info, 1);
    {msg_name} *impl = nullptr;
    napi_unwrap(env, thisArg, reinterpret_cast<void **>(&impl));

    napi_value case_ = nullptr;
    napi_get_named_property(env, args[0], "case", &case_);
    napi_valuetype caseType;
    napi_typeof(env, case_, &caseType);
    if (caseType == napi_undefined) {{
        return NapiUtils::CreateUndefined(env);
    }}
    napi_value value = nullptr;
    napi_get_named_property(env, args[0], "value", &value);
    auto kase = NapiUtils::GetScalarValue<std::string>(env, case_);
    napi_value undefined = NapiUtils::CreateUndefined(env);
""",
            *cases_in_setter,
            """\
    return undefined;
}
""",
        ]

    # ---------- 服务 ----------
    def service_stub(self, svc: ServiceDescriptorProto) -> Sequence[str]:
        return [
            f"class {svc.name}Stub {{",
            "public:",
            f"    {svc.name}Stub() = delete;",
            f"    ~{svc.name}Stub() = default;",
            "    // TODO(user): 生成 RPC 方法存根",
            "};"
        ]

    # ---------- 扩展 ----------
    def extension_stub(self, ext) -> Sequence[str]:
        return [f"// TODO(user): 生成扩展字段 {ext.name} 的存根"]

    # ---------- 文件选项 ----------
    def file_options_stub(self, options) -> Sequence[str]:
        return ["// TODO(user): 根据文件级选项生成代码"]

    ################################## .d.ts ###################################

    # ---------- 枚举 ----------
    def enum_stub_dts(self, enum: EnumDescriptorProto, parent_name: str = "") -> Sequence[str]:
        enum_name = f"{parent_name}_{enum.name}" if parent_name else enum.name
        enum_values = [f"  {field.name} = {field.number}," for field in enum.value]
        return [f"export const enum {enum_name} {{", *enum_values, "}"]

    # ---------- 消息 ----------
    def message_stub_dts(
        self,
        msg: DescriptorProto,
        parent_name: str = "",
        package_name: str = "",
        map_entry: DescriptorProto | None = None,
    ) -> Sequence[str]:
        message_name = f"{parent_name}_{msg.name}" if parent_name else msg.name

        # Skip map entry types for TypeScript definitions
        if msg.options and msg.options.map_entry:
            return []

        required_fields, optional_fields = split_fields(msg)
        required_members = [
            f"  required {field.name}: {get_ts_type(field, package_name, self.pool, map_entry, msg)};"
            for field in required_fields
        ]
        required_params = [
            f"{field.name}: {get_ts_type(field, package_name, self.pool, map_entry, msg)}" for field in required_fields
        ]
        optional_members = [
            f"  {field.name}: {get_ts_type(field, package_name, self.pool, map_entry, msg)};" for field in optional_fields
        ]
        optional_params = [
            f"{field.name}?: {get_ts_type(field, package_name, self.pool, map_entry, msg)}" for field in optional_fields
        ]
        oneofs = collect_oneof_fields(msg)
        oneof_members = [
            f"  {oneof.name}: {get_ts_oneof_type(fields, package_name, self.pool)};" for oneof, fields in oneofs
        ]
        oneof_params = [
            f"{oneof.name}?: {get_ts_oneof_type(fields, package_name, self.pool)}" for oneof, fields in oneofs
        ]
        return [
            f"export declare class {message_name} {{",
            "\n".join([*required_members, *optional_members, *oneof_members]),
            f"  constructor({', '.join([*required_params, *optional_params, *oneof_params])});",
            f"  toBinary(): Uint8Array;",
            f"  static fromBinary(data: Uint8Array): {message_name};",
            "}",
        ]

# Example of how to handle map fields in message generation
def _generate_message(
    msg: DescriptorProto, renderer: TemplateRenderer, parent_name: str = "", package_name: str = ""
) -> Sequence[str]:
    message_name = f"{parent_name}_{msg.name}" if parent_name != "" else msg.name
    lines = renderer.message_stub(msg, parent_name, package_name)

    # Process all fields including maps
    for field in msg.field:
        lines.extend(renderer.field_stub(field, message_name, package_name, msg))  # Pass msg for map detection

    # ... rest of the method stays the same
    return lines
