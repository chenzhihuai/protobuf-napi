from google.protobuf.descriptor_pb2 import (
    DescriptorProto,
    EnumDescriptorProto,
    FieldDescriptorProto,
    FileDescriptorProto,
    ServiceDescriptorProto,
    OneofDescriptorProto,
)

proto_scalar_types_mapping = {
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


def is_scalar(field: FieldDescriptorProto, allow_bytes: bool = False) -> bool:
    return (
        field.type in proto_scalar_types_mapping
        and field.label != FieldDescriptorProto.Label.LABEL_REPEATED
        and (allow_bytes or not is_bytes(field))
    )


def is_bytes(field: FieldDescriptorProto) -> bool:
    return field.type == FieldDescriptorProto.Type.TYPE_BYTES


def get_cpp_type(field: FieldDescriptorProto) -> str:
    if is_scalar(field, allow_bytes=True):
        return proto_scalar_types_mapping[field.type]
    return "// TODO: 实现非标量类型的 C++ 类型映射"


def split_fields(msg: DescriptorProto) -> tuple[list[FieldDescriptorProto], list[FieldDescriptorProto]]:
    required_fields = []
    optional_fields = []
    for field in msg.field:
        if field.label == FieldDescriptorProto.Label.LABEL_REQUIRED:
            required_fields.append(field)
        else:
            optional_fields.append(field)
    return required_fields, optional_fields


def to_napi_value(field: FieldDescriptorProto):
    cpp_type = get_cpp_type(field)
    if is_scalar(field):
        return f"NapiUtils::CreateScalarValue<{cpp_type}>(env, impl->{field.name}())"
    elif is_bytes(field):
        return f"NapiUtils::CreateUInt8Array(env, impl->{field.name}().data(), impl->{field.name}().size())"
    else:
        return "NapiUtils::CreateUndefined(env)"


def from_napi_value(field: FieldDescriptorProto, napi_value: str):
    cpp_type = get_cpp_type(field)
    if is_scalar(field):
        return f"NapiUtils::GetScalarValue<{cpp_type}>(env, {napi_value})"
    elif is_bytes(field):
        return f"NapiUtils::GetUInt8ArrayValue(env, {napi_value})"
    else:
        return f"auto {field.name}"
