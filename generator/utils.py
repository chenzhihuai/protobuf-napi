from google.protobuf.descriptor_pb2 import (
    DescriptorProto,
    EnumDescriptorProto,
    FieldDescriptorProto,
    FileDescriptorProto,
    ServiceDescriptorProto,
    OneofDescriptorProto,
)

proto_scalar_types_mapping_cpp = {
    FieldDescriptorProto.Type.TYPE_INT32: "int32_t",
    FieldDescriptorProto.Type.TYPE_INT64: "int64_t",
    FieldDescriptorProto.Type.TYPE_UINT32: "uint32_t",
    FieldDescriptorProto.Type.TYPE_UINT64: "uint64_t",
    FieldDescriptorProto.Type.TYPE_FIXED32: "uint32_t",
    FieldDescriptorProto.Type.TYPE_FIXED64: "uint64_t",
    FieldDescriptorProto.Type.TYPE_SFIXED32: "int32_t",
    FieldDescriptorProto.Type.TYPE_SFIXED64: "int64_t",
    FieldDescriptorProto.Type.TYPE_DOUBLE: "double",
    FieldDescriptorProto.Type.TYPE_FLOAT: "double",
    FieldDescriptorProto.Type.TYPE_BOOL: "bool",
    FieldDescriptorProto.Type.TYPE_STRING: "std::string",
    FieldDescriptorProto.Type.TYPE_BYTES: "std::string",
}

proto_scalar_types_mapping_ts = {
    FieldDescriptorProto.Type.TYPE_INT32: "number",
    FieldDescriptorProto.Type.TYPE_INT64: "bigint",
    FieldDescriptorProto.Type.TYPE_UINT32: "number",
    FieldDescriptorProto.Type.TYPE_UINT64: "bigint",
    FieldDescriptorProto.Type.TYPE_FIXED32: "number",
    FieldDescriptorProto.Type.TYPE_FIXED64: "bigint",
    FieldDescriptorProto.Type.TYPE_SFIXED32: "number",
    FieldDescriptorProto.Type.TYPE_SFIXED64: "bigint",
    FieldDescriptorProto.Type.TYPE_DOUBLE: "number",
    FieldDescriptorProto.Type.TYPE_FLOAT: "number",
    FieldDescriptorProto.Type.TYPE_BOOL: "boolean",
    FieldDescriptorProto.Type.TYPE_STRING: "string",
    FieldDescriptorProto.Type.TYPE_BYTES: "Uint8Array",
}


def is_scalar(field: FieldDescriptorProto, allow_bytes: bool = False) -> bool:
    return (
        field.type in proto_scalar_types_mapping_cpp
        and field.label != FieldDescriptorProto.Label.LABEL_REPEATED
        and (allow_bytes or not is_bytes(field))
    )


def is_bytes(field: FieldDescriptorProto) -> bool:
    return field.type == FieldDescriptorProto.Type.TYPE_BYTES


def is_message(field: FieldDescriptorProto) -> bool:
    return field.type == FieldDescriptorProto.Type.TYPE_MESSAGE


def is_enum(field: FieldDescriptorProto) -> bool:
    return field.type == FieldDescriptorProto.Type.TYPE_ENUM


def is_required(field: FieldDescriptorProto) -> bool:
    return field.label == FieldDescriptorProto.Label.LABEL_REQUIRED


def get_cpp_type(field: FieldDescriptorProto, pkg_name: str) -> str:
    if is_scalar(field, allow_bytes=True):
        return proto_scalar_types_mapping_cpp[field.type]
    if is_message(field):
        return f"{pkg_name.replace('.', '::')}::{field.type_name[len(pkg_name)+2:].replace('.', '_')}"
    if is_enum(field):
        return "int32_t"
    return f"/* unsupported type {field.type_name} */"


def get_ts_type(field: FieldDescriptorProto, pkg_name: str) -> str:
    if is_scalar(field, allow_bytes=True):
        return proto_scalar_types_mapping_ts[field.type]
    if is_message(field) or is_enum(field):
        return field.type_name[len(pkg_name) + 2 :].replace(".", "_")
    return f"/* unsupported type {field.type_name} */"


def get_ts_oneof_type(fields: list[FieldDescriptorProto], pkg_name: str) -> str:
    candidates = [f'{{case: "{field.name}", value: {get_ts_type(field, pkg_name)}}}' for field in fields]
    candidates.append("{case: undefined, value: undefined}")
    return " | ".join(candidates)


def split_fields(
    msg: DescriptorProto, include_oneof: bool = False
) -> tuple[list[FieldDescriptorProto], list[FieldDescriptorProto]]:
    required_fields = []
    optional_fields = []
    for field in msg.field:
        if field.label == FieldDescriptorProto.Label.LABEL_REQUIRED:
            required_fields.append(field)
        elif include_oneof or not field.HasField("oneof_index"):
            optional_fields.append(field)
    return required_fields, optional_fields


def collect_oneof_fields(msg: DescriptorProto) -> list[tuple[OneofDescriptorProto, list[FieldDescriptorProto]]]:
    oneof_fields = []
    for field in msg.field:
        if field.HasField("oneof_index"):
            if field.oneof_index >= len(oneof_fields):
                oneof_fields.append((msg.oneof_decl[field.oneof_index], [field]))
            else:
                oneof_fields[field.oneof_index][1].append(field)
    return oneof_fields


def to_napi_value(field: FieldDescriptorProto, pkg_name: str):
    cpp_type = get_cpp_type(field, pkg_name)
    field_name = field.name.lower()
    if is_scalar(field) or is_enum(field):
        return f"NapiUtils::CreateScalarValue<{cpp_type}>(env, impl->{field_name}())"
    elif is_bytes(field):
        return f"NapiUtils::CreateUInt8Array(env, impl->{field_name}().data(), impl->{field_name}().size())"
    elif is_message(field):
        return f"NapiUtils::Wrap<{cpp_type}, {cpp_type}_Stub>(env, impl->{field_name}())"
    else:
        return "NapiUtils::CreateUndefined(env)"


def from_napi_value(field: FieldDescriptorProto, napi_value: str, pkg_name: str):
    cpp_type = get_cpp_type(field, pkg_name)
    field_name = field.name.lower()
    if is_scalar(field):
        return f"impl->set_{field_name}(NapiUtils::GetScalarValue<{cpp_type}>(env, {napi_value}))"
    elif is_enum(field):
        enum_type = f"{pkg_name.replace('.', '::')}::{field.type_name[len(pkg_name)+2:].replace('.', '_')}"
        return f"impl->set_{field_name}(static_cast<{enum_type}>(NapiUtils::GetScalarValue<{cpp_type}>(env, {napi_value})))"
    elif is_bytes(field):
        return f"impl->set_{field_name}(NapiUtils::GetUInt8ArrayValue(env, {napi_value}))"
    elif is_message(field):
        return f"impl->mutable_{field_name}()->CopyFrom(*NapiUtils::Unwrap<{cpp_type}>(env, {napi_value}))"
    else:
        return f"/* unsupported field {field_name} with type {field.type_name} */"
