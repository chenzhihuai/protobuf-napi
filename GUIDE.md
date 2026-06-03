# 适配指导：从 `@bufbuild/protobuf-es` 或 `protobuf-js` 迁移到 `protoc-gen-napi`

本文档为 protobuf 前端库用户提供从环境准备到代码迁移的完整流程，各步骤为精简版本。如需深入了解某项内容，请参阅 [README.md](./README.md)。

## 两种兼容模式

`protoc-gen-napi` 支持两种代码生成模式，请根据你当前使用的运行时库选择：

| 模式 | 适用场景 | 启用方式 |
|------|---------|---------|
| **protobuf-es 模式**（默认） | 从 `@bufbuild/protobuf-es` 迁移 | 无需额外选项 |
| **protobuf-js 模式** | 从 `protobuf-js`（如 `@ohos/protobufjs`）迁移 | `--napi_opt=enable_namespace` |

两种模式的主要差异：
- **类型系统**：protobuf-es 模式通过 import 引用类型，`int64`/`uint64` 严格为 `bigint`；protobuf-js 模式通过 namespace 引用类型，`int64`/`uint64` 放宽为 `number \| bigint`
- **本文档的 API 对比以默认的 protobuf-es 模式为例**，protobuf-js 模式下的 API 差异请参阅 [README.md](./README.md#自定义选项)

## 环境准备

**系统依赖：**

```bash
brew install git uv python@3.11 cmake ninja
```

**Python 依赖：**

```bash
uv sync
```

## 安装与构建

```bash
git clone https://gitcode.com/loongfei/protoc-gen-napi.git
cd protoc-gen-napi
git submodule update --init --recursive
export PATH=$PATH:$(pwd)
```

检查 [scripts/build_protobuf.sh](./scripts/build_protobuf.sh) 中的 `OHOS_NDK_HOME` 和 `INSTALL_PREFIX` 变量，然后构建 Protobuf 30.2：

```bash
cd protobuf-30.2
git switch -c v30.2
sh ../scripts/build_protobuf.sh
export PATH=$(pwd)/build_protoc:$PATH
cd ..
```

## 生成代码

```bash
# 1. 生成 C++ 代码（protoc 内置）
protoc --cpp_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto

# 2. 生成 NAPI 代码（通过插件 protoc-gen-napi）
protoc --napi_out=./sample/PbCpp/library/src/main/cpp/pb_lite --napi_opt=dts_out=./sample/PbCpp/library/src/main/cpp/types/libpbcpp -I ./protos ./protos/*.proto
```

> 第二条命令通过 protoc 插件机制自动调用 `protoc-gen-napi`（从 `--napi_out` 中提取 `napi`，在 `PATH` 中查找对应插件），需确保 `protoc-gen-napi` 所在目录已在 `PATH` 中。

## API 对比

`@bufbuild/protobuf-es` 会为每个 proto 类型生成 TS 类型定义（如 `type Person`）和 Schema 定义（如 `PersonSchema`），并提供运行时函数 `toBinary`、`fromBinary`、`create`。

`protoc-gen-napi` 则为每个 proto 类型直接生成一个 ArkTS 类，该类包含字段、构造函数、一个静态方法 `fromBinary` 和一个实例方法 `toBinary`。

以下示例假定 proto 定义为：

```protobuf
message Person {
    string name = 1;
    int32 age = 2;
}
```

### 构造实例

**`@bufbuild/protobuf-es`：**

```typescript
let person = create(PersonSchema);
person.name = 'Alice';
person.age = 18;

// 或者带初始值
let person1 = create(PersonSchema, {
    name: 'Alice',
    age: 18,
});
```

**`protoc-gen-napi`：**

```typescript
let person = new Person();
person.name = 'Alice';
person.age = 18;

// 或者带初始值
let person1 = new Person({
    name: 'Alice',
    age: 18,
});
```

### 序列化

**`@bufbuild/protobuf-es`：**

```typescript
let bytes = toBinary(PersonSchema, person);
```

**`protoc-gen-napi`：**

```typescript
let bytes = person.toBinary();
```

### 反序列化

**`@bufbuild/protobuf-es`：**

```typescript
let person = fromBinary(PersonSchema, bytes);
```

**`protoc-gen-napi`：**

```typescript
let person = Person.fromBinary(bytes);
```

### Oneof 字段

以下示例假定 proto 定义为：

```protobuf
message Person {
    oneof contact {
        string email = 1;
        string phone = 2;
    }
}
```

**`@bufbuild/protobuf-es`：**

```typescript
let person = create(PersonSchema);
person.contact = { case: "email", value: "a@b.com" };
if (person.contact.case === "email") {
    console.log(person.contact.value);
}
```

**`protoc-gen-napi`：**

```typescript
let person = new Person();
person.contact = { case: "email", value: "a@b.com" };
if (person.contact.case === "email") {
    console.log(person.contact.value);
}
```

> oneof 字段的 API 与 protobuf-es 保持一致，均使用 `{case, value}` 可辨识联合类型。

### Map 字段

以下示例假定 proto 定义为：

```protobuf
message Person {
    map<string, string> attributes = 1;
}
```

**`@bufbuild/protobuf-es`：**

```typescript
let person = create(PersonSchema);
person.attributes["key"] = "value";
```

**`protoc-gen-napi`：**

```typescript
let person = new Person();
person.attributes["key"] = "value";
```

> **注意**：与 protobuf-es 不同，对 map 的修改不会自动反映到原消息中——map 的 getter 返回的是副本。如需使修改生效，请将修改后的 map 对象整体重新赋值给该字段。

### 辅助接口（`$MessageName`）

protobuf-es 使用 `create(Schema, init)` 创建带有初始值的消息。`protoc-gen-napi` 为每个消息生成了一个 `$` 前缀的辅助接口作为构造函数参数类型：

```typescript
// 带初始值的构造
let person = new Person({
    name: 'Alice',
    age: 18,
});
```

```typescript
// 生成的 $Person 接口（部分）
export interface $Person extends Partial<Person> {}
```

> 所有字段在 `$MessageName` 中都是可选的，因此可以只传入需要初始化的字段。

### Clone（深拷贝）

protobuf-es 使用 `clone(Schema, msg)`。`protoc-gen-napi` 需启用 `enable_clone` 选项，然后直接调用实例方法：

```typescript
let copy = person.clone();
```

### JSON 序列化

protobuf-es 使用 `toJson(Schema, msg)` 和 `fromJson(Schema, json)`。`protoc-gen-napi` 需启用 `enable_json` 选项，会生成全局函数 `toJsonString`：

```typescript
let json = toJsonString(person);
```

> **注意**：当前仅支持序列化（`toJsonString`），不支持从 JSON 反序列化。使用此功能需链接 `libprotobuf.so`（非 `libprotobuf-lite.so`）。

## 注意事项

1. 若使用了 `enable_json` 选项，proto 文件不能指定 `option optimize_for = LITE_RUNTIME`，需链接 `libprotobuf.so` 而非 `libprotobuf-lite.so`
2. 字段修改行为：子消息、repeated、map 字段的修改不会影响原数据，需重新赋值才能使修改生效。详见 [README.md 注意事项](./README.md#注意事项)

## 更多信息

关于自定义选项、类型映射、枚举示例等完整参考，请参阅 [README.md](./README.md)。
