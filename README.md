# protoc-gen-napi

## scalar types and mapping types

> [Scalar Value Types](https://protobuf.dev/programming-guides/proto3/#scalar)

## repeated

repeated type T will be mapped as `::google::protobuf::RepeatedField<T>` if T is an integral, floatpoint or enum type.

repeated type T will be mapped as `::google::protobuf::RepeatedPtrField<T>` if T is a message, string or bytes type.

- oneof cannot be repeated.

## map

map type will be mapped as `::google::protobuf::MapFieldLite<KeyType, ValueType>`.

- Map fields cannot be repeated.
- The key type can be any integral or string type (so, any scalar type except for floating point types and bytes). Note that neither enum nor proto messages are valid for key_type.
- The value type can be any type except another map.
