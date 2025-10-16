# protoc-gen-napi

## How to use

### dependencies

- uv (optional, recommend)
- python 3.11 + protobuf 6.31.1 (optional)
- protoc (required, recommend 30.2)

若使用 python，需要手动修改 `protoc-gen-napi` 文件，将 `uv run $CUR_DIR/main.py "$@"` 修改为 `python $CUR_DIR/main.py "$@"`。

1. install protoc-gen-napi

```bash
git clone https://gitcode.com/loongfei/protoc-gen-napi.git
cd protoc-gen-napi
uv sync # if use uv
pip install "protobuf>=6.31.1" # if use pip
export PATH=$PATH:$(pwd)
```

2. generate napi code

```bash
protoc --cpp_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto
protoc --napi_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto
```

## How to develop

1. install vscode
2. install vscode extension `Python`, `Pylance`, `Black Formatter` (for format python code)

## proto types in cpp

### scalar types and mapping types

> [Scalar Value Types](https://protobuf.dev/programming-guides/proto3/#scalar)

### repeated

repeated type T will be mapped as `::google::protobuf::RepeatedField<T>` if T is an integral, floatpoint or enum type.

repeated type T will be mapped as `::google::protobuf::RepeatedPtrField<T>` if T is a message, string or bytes type.

- oneof cannot be repeated.

### map

map type will be mapped as `::google::protobuf::MapFieldLite<KeyType, ValueType>`.

- Map fields cannot be repeated.
- The key type can be any integral or string type (so, any scalar type except for floating point types and bytes). Note that neither enum nor proto messages are valid for key_type.
- The value type can be any type except another map.

## proto types in .d.ts

### enum

```protobuf
enum Kind {
    KIND_UNSPECIFIED = 0;
    KIND_FIRST = 1;
    KIND_SECOND = 2;
}
```

```typescript
export const enum Kind {
    KIND_UNSPECIFIED = 0,
    KIND_FIRST = 1,
    KIND_SECOND = 2,
}
```
