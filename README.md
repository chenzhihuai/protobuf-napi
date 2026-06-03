# protoc-gen-napi

这是一个将 Protocol Buffer (protobuf) 生成的 C++ 代码适配为 NAPI 代码的工具，对上层提供 ArkTS 的接口定义，帮助开发者在 ArkTS 中方便地使用高性能的 C++ 版本 protobuf 库进行数据序列化和反序列化。

> **从 `@bufbuild/protobuf-es` 或 `protobuf-js` 迁移？** 请参阅 [GUIDE.md](./GUIDE.md) 了解 API 层面的迁移指导。

## 目录

- [protoc-gen-napi](#protoc-gen-napi)
  - [目录](#目录)
  - [功能特性](#功能特性)
  - [项目结构说明](#项目结构说明)
  - [生成产物说明](#生成产物说明)
  - [环境依赖](#环境依赖)
  - [安装指南](#安装指南)
    - [1. 克隆项目及子模块](#1-克隆项目及子模块)
    - [2. 安装系统依赖](#2-安装系统依赖)
    - [3. 安装 Python 依赖](#3-安装-python-依赖)
  - [构建 Protobuf 30.2](#构建-protobuf-302)
  - [使用方法](#使用方法)
    - [1. 生成 C++ 代码](#1-生成-c-代码)
    - [2. 生成 NAPI 代码](#2-生成-napi-代码)
    - [3. 将生成的 C++ 代码集成到工程](#3-将生成的-c-代码集成到工程)
    - [4. 在 ArkTS 中引用生成的代码](#4-在-arkts-中引用生成的代码)
  - [自定义选项](#自定义选项)
  - [开发指南](#开发指南)
    - [推荐 VS Code 扩展](#推荐-vs-code-扩展)
    - [代码结构](#代码结构)
  - [Proto 类型映射说明](#proto-类型映射说明)
    - [标量类型映射表](#标量类型映射表)
    - [Repeated 类型](#repeated-类型)
    - [Map 类型](#map-类型)
    - [Oneof 类型](#oneof-类型)
    - [Message 类型](#message-类型)
  - [Enum 枚举示例](#enum-枚举示例)
  - [Arena 内存管理](#arena-内存管理)
  - [JSON 序列化](#json-序列化)
  - [注意事项](#注意事项)
  - [限制条件](#限制条件)
  - [已知问题](#已知问题)
  - [Submodule 说明](#submodule-说明)
  - [联系方式](#联系方式)

## 功能特性

- 将 protobuf 生成的 C++ 代码转换为 NAPI 接口代码
- 将 NAPI 接口代码以 TypeScript 类型定义文件 (`.d.ts`) 的形式向 ArkTS 层提供
- 支持完整的 protobuf 数据类型映射：
  - 标量类型（如 int32、float、string 等）
  - 数组类型（repeated 字段）
  - map 类型（映射为 `{ [key: string]: ValueType }`）
  - oneof 类型（映射为 `{case, value}` 可辨识联合类型）
  - 嵌套消息与嵌套枚举
- 支持 Arena 内存管理（可选启用，适合高频创建/销毁消息的场景）
- 支持 JSON 序列化（`toJsonString`，需启用 `enable_json` 选项）
- 支持 `clone()` 方法生成（需启用 `enable_clone` 选项）
- 支持 namespace 模式生成 `.d.ts`（需启用 `enable_namespace` 选项）
- 支持生成模块入口文件 `index.ts`
- 支持 HarmonyOS 平台

## 项目结构说明

本项目包含以下几个重要部分：

| 目录/文件 | 说明 |
|-----------|------|
| `generator/` | 代码生成器的核心实现模块 |
| `cpp/` | NAPI 层调用的公共工具函数，用于简化工具生成的代码，最终会成为代码产物的一部分（不建议修改） |
| `protos/` | 示例 protobuf 定义文件 |
| `protobuf-30.2/` | Google protobuf 30.2 版本源码（作为 submodule） |
| `sample/` | 示例工程，一个鸿蒙应用工程，内部使用了该工具生成的代码来进行 protobuf 的序列化与反序列化 |
| `scripts/` | 包含将 protobuf 运行时库交叉编译为鸿蒙系统可运行版本的脚本 |

## 生成产物说明

对于每个 `.proto` 文件（如 `foo/bar.proto`），本工具会生成以下文件：

| 产物 | 说明 |
|------|------|
| `foo/bar.napi.h` | C++ NAPI 桩代码头文件，包含每个消息的 `*_Stub` 类声明（含 getter/setter/方法） |
| `foo/bar.napi.cc` | C++ NAPI 桩代码实现文件 |
| `foo/bar_pb.d.ts` | TypeScript 类型定义文件，包含消息类、枚举、接口定义 |
| `napi_utils.h` | NAPI 运行时工具库头文件（从 `cpp/` 原样复制到输出目录） |
| `napi_utils.cpp` | NAPI 运行时工具库实现文件（从 `cpp/` 原样复制到输出目录） |
| `napi_init.h` | 聚合头文件，包含 `InitAllInOne()` 函数，一次性注册所有生成的桩类 |
| `all_in_one.d.ts` | 聚合类型定义文件，重导出所有 `.d.ts` 中的符号，可选包含 `setArenaEnabled`、`toJsonString` 等全局函数声明 |

> **注意**：`napi_utils.h` 和 `napi_utils.cpp` 是生成的 NAPI 代码的运行时依赖，它们会被原样复制到每个输出目录中。不建议手动修改 `cpp/` 中的源文件，除非你清楚这会影响到所有消费方。

所有生成的 NAPI 桩类组合在一起，由 `napi_init.h` 中的 `InitAllInOne()` 统一注册到 NAPI 模块中。上层的 ArkTS 代码只需导入 `.d.ts` 中声明的类即可使用，无需关心底层的 C++ 实现细节。

## 环境依赖

- uv（推荐使用）
- Python 3.11 + protobuf >= 6.31.1
- protoc（必需，推荐使用 30.2 版本。可通过 `brew install protobuf` 安装，或从 [Protobuf Releases](https://github.com/protocolbuffers/protobuf/releases) 下载预编译二进制）
- git
- cmake
- ninja
- DevEco Studio

## 安装指南

### 1. 克隆项目及子模块

```bash
git clone https://gitcode.com/OpenHarmonyToolkitsPlaza/protoc-gen-napi.git
cd protoc-gen-napi
git submodule update --init --recursive
export PATH=$PATH:$(pwd)
```

> **注意**：本项目使用 Google protobuf 30.2 作为 submodule，请务必使用 `git submodule update --init --recursive` 初始化并更新所有子模块。

### 2. 安装系统依赖

```bash
brew install git uv python@3.11 cmake ninja
```

### 3. 安装 Python 依赖

**使用 uv（推荐）：**

```bash
uv sync
```

**使用 pip：**

```bash
pip install "protobuf>=6.31.1"
```

若使用 pip，需手动修改 [protoc-gen-napi](./protoc-gen-napi) 文件，将 `uv run $CUR_DIR/main.py "$@"` 改为 `python $CUR_DIR/main.py "$@"`。

## 构建 Protobuf 30.2

执行以下命令前请确保已安装 Git。检查 [scripts/build_protobuf.sh](./scripts/build_protobuf.sh) 中的变量并设置为期望的值：

- `OHOS_NDK_HOME`：应设置为你的 DevEco NDK 路径
- `INSTALL_PREFIX`：应设置为 Protobuf 安装路径。最终产物为 **har 包**，建议在 har 包所在工程根目录下创建 `third_party/libprotobuf-lite` 目录用于存放 protobuf 产物

```bash
cd protobuf-30.2
git switch -c v30.2
sh ../scripts/build_protobuf.sh
export PATH=$(pwd)/build_protoc:$PATH
cd ..
```

## 使用方法

本工具的使用涉及两条 `protoc` 命令，它们的定位不同：

- **第一条**（`--cpp_out`）使用 protoc **内置**的 C++ 代码生成器，直接生成 `.pb.h` 和 `.pb.cc` 文件。
- **第二条**（`--napi_out`）通过 protoc 的**插件机制**调用外部代码生成器。protoc 从 `--napi_out` 中提取语言名 `napi`，然后在 `PATH` 中查找对应的插件 `protoc-gen-napi`，将解析完成的 proto 描述符通过标准输入传给它，由插件生成 NAPI 封装代码和 `.d.ts` 类型定义。

> 因此，请确保 `protoc-gen-napi` 所在目录已在 `PATH` 中（安装时已通过 `export PATH=$PATH:$(pwd)` 配置），否则 protoc 会因找不到插件而报错。

### 1. 生成 C++ 代码

```bash
protoc --cpp_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto
```

参数说明：
- `--cpp_out=`：指定 C++ 代码输出目录
- `-I`：指定 proto 文件搜索路径
- `./protos/*.proto`：要处理的 proto 文件

### 2. 生成 NAPI 代码

```bash
protoc --napi_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto
```

如需同时生成 TypeScript 类型定义文件：

```bash
protoc --napi_out=./sample/PbCpp/library/src/main/cpp/pb_lite --napi_opt=dts_out=./sample/PbCpp/library/src/main/cpp/types/libpbcpp -I ./protos ./protos/*.proto
```

### 3. 将生成的 C++ 代码集成到工程

代码生成完毕后，需要将产物集成到 HarmonyOS 原生工程的构建系统中。完整的示例可参考 [sample/PbCpp](sample/PbCpp/) 工程。

#### 3.1 配置 CMakeLists.txt

在 native 模块的 `CMakeLists.txt` 中引入生成的源文件和头文件，并链接必要的库：

```cmake
# 收集生成的 .pb.cc（protoc 内置产物）
file(GLOB_RECURSE PROTO_LITE_SRCS
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/pb_lite/*.pb.cc")
# 收集生成的 .napi.cc（本工具产物）
file(GLOB_RECURSE PROTO_STUB_SRCS
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/pb_lite/*.napi.cc")
# 收集 napi_utils.cpp 等工具文件
file(GLOB PROTO_UTILS_SRCS
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/pb_lite/*.cpp")
list(APPEND PROTO_LITE_SRCS ${PROTO_STUB_SRCS} ${PROTO_UTILS_SRCS})

# 头文件搜索路径：protobuf 运行时、生成产物
include_directories(${CMAKE_CURRENT_SOURCE_DIR}
                    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../third_party/libprotobuf-lite/include
                    ${CMAKE_CURRENT_SOURCE_DIR}/pb_lite)

# 链接库目录
file(REAL_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../../libs/${OHOS_ARCH} MODULE_LIBS_DIR)
link_directories(MODULE_LIBS_DIR)

# 构建 .so
add_library(pbcpp SHARED ${PROTO_LITE_SRCS} napi_init.cpp)
target_link_libraries(pbcpp PUBLIC libace_napi.z.so libhilog_ndk.z.so)
target_link_libraries(pbcpp PRIVATE
    ${MODULE_LIBS_DIR}/libprotobuf.so.30.2.0
    ${MODULE_LIBS_DIR}/libutf8_validity.so.30.2.0
    ${MODULE_LIBS_DIR}/libabseil_dll.so.2501.0.0)
```

> **注意**：如果使用的是 `libprotobuf-lite` 而非 `libprotobuf`，库文件名和依赖会有所不同。具体可参照 `scripts/build_protobuf.sh` 的构建产物。

#### 3.2 注册 NAPI 模块

创建一个 `napi_init.cpp`（若已存在则修改），在其中调用 `InitAllInOne()`：

```cpp
#include "pb_lite/napi_init.h"
#include "napi/native_api.h"

EXTERN_C_START
static napi_value Init(napi_env env, napi_value exports) {
    InitAllInOne(env, exports);
    return exports;
}
EXTERN_C_END

static napi_module demoModule = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "pbcpp",    // 模块名，与 CMake add_library 的目标名一致
    .nm_priv = ((void *)0),
    .reserved = {0},
};

extern "C" __attribute__((constructor)) void RegisterLibraryModule(void) {
    napi_module_register(&demoModule);
}
```

> `nm_modname` 的值（此处为 `"pbcpp"`）决定了 ArkTS 侧 import 时使用的 `.so` 名称，即 `import { ... } from 'pbcpp'`。

#### 3.3 配置类型声明（oh-package.json5）

在生成的 `.d.ts` 目录下创建 `oh-package.json5`，声明类型入口：

```json5
{
  "name": "libpbcpp.so",
  "types": "./Index.d.ts",
  "version": "1.0.0",
  "description": "protobuf NAPI bindings"
}
```

同时在 native 模块的 `oh-package.json5` 中声明对该 native 库的依赖：

```json5
{
  "name": "library",
  "version": "1.0.0",
  "description": "...",
  "main": "Index.ets",
  "dependencies": {
    "libpbcpp.so": "file:./src/main/cpp/types/libpbcpp"
  }
}
```

### 4. 在 ArkTS 中引用生成的代码（可选）

生成代码后，根据你的使用场景选择对应的引用方式：

**场景 A：产物直接在当前 module 中使用**

无需额外配置，直接通过 `.so` 名称引入即可：

```typescript
import { Example } from 'libpbcpp.so';
```

**场景 B：产物作为独立的 module 提供**

需要在该 module 的 `Index.ets` 中增加对应的导出语句：

```typescript
export * from 'libpbcpp.so';
```

> **注意**：如果 module 的主入口文件是 `.ts` 而非 `.ets`，`export *` 语法无法正常导出类型，需要将每个类型逐一导出。此时可使用 `--index_ts` 选项自动生成导出语句：
>
> ```bash
> protoc --napi_out=./out --napi_opt=dts_out=./sample/PbCpp/library/src/main/cpp/types/libpbcpp,index_ts=./sample/PbCpp/library/Index.ts -I ./protos ./protos/*.proto
> ```
>
> 生成的 `Index.ts` 内容示例如下，只需将 `from` 后的占位符 `MODIFY_ME_TO_YOUR_REAL_SO_NAME` 替换为实际的 `.so` 名称即可：
>
> ```typescript
> export {
>   setArenaEnabled,
>   toJsonString,
>   // example.proto
>   Kind,
>   Example_Nested, $Example_Nested,
>   Example, $Example,
>   Person, $Person,
>   Address, $Address,
> } from 'MODIFY_ME_TO_YOUR_REAL_SO_NAME';
> ```

## 自定义选项

当前支持的自定义选项：

| 选项 | 说明 |
|------|------|
| `help` | 显示帮助信息 |
| `dts_out` | `.d.ts` 输出路径，默认为 `dts_out` |
| `disable_const_enum` | 禁用常量枚举生成 |
| `enable_clone` | 启用克隆函数生成 |
| `enable_json` | 启用 `toJsonString` 函数生成 |
| `enable_namespace` | 启用兼容 protobuf-js 格式的 `.d.ts` 生成（默认不启用则兼容 protobuf-es 格式） |
| `enable_arena_switch` | 启用 `.d.ts` 中的 arena 切换函数生成 |
| `index_ts` | `index.ts` 路径，默认不生成。若设置了 `enable_namespace` 则忽略此选项 |

> **关于兼容模式**：默认生成的代码兼容 protobuf-es（`@bufbuild/protobuf-es`）API 风格——消息以 class 形式导出，通过 import 引用，`int64`/`uint64` 严格映射为 `bigint`。启用 `enable_namespace` 后，则按兼容 protobuf-js（如 `@ohos/protobufjs`）的格式生成——类型包裹在 namespace 中，`int64`/`uint64` 放宽为 `number | bigint`。根据你的项目依赖的运行时库选择合适的模式。

使用示例：

```bash
protoc --napi_out=./out --napi_opt=enable_clone,enable_json,dts_out=./types -I ./protos ./protos/*.proto
```

## 开发指南

### 推荐 VS Code 扩展

- Python
- Pylance
- Black Formatter（用于格式化 Python 代码）

### 代码结构

主要组件：

| 文件 | 说明 |
|------|------|
| [main.py](./main.py) | 程序入口点 |
| [generator/generator.py](./generator/generator.py) | NAPI 代码生成器核心逻辑 |
| [generator/generator_dts.py](./generator/generator_dts.py) | TypeScript 类型定义生成器 |
| [generator/templates.py](./generator/templates.py) | 代码模板定义 |

## Proto 类型映射说明

### 标量类型映射表

| Proto 类型 | C++ 类型 | TypeScript 类型 | 备注 |
|-----------|----------|----------------|------|
| `int32`、`sint32`、`sfixed32` | `int32_t` | `number` | |
| `int64`、`sint64`、`sfixed64` | `int64_t` | `bigint`（namespace 模式为 `number \| bigint`） | |
| `uint32`、`fixed32` | `uint32_t` | `number` | |
| `uint64`、`fixed64` | `uint64_t` | `bigint`（namespace 模式为 `number \| bigint`） | |
| `float`、`double` | `float` / `double` | `number` | |
| `bool` | `bool` | `boolean` | |
| `string` | `std::string` | `string` | |
| `bytes` | `std::string` | `Uint8Array` | |

### Repeated 类型

| Proto 声明 | C++ 类型 | TypeScript 类型 |
|-----------|----------|----------------|
| `repeated T`（T 为整数、浮点、枚举） | `::google::protobuf::RepeatedField<T>` | `T[]` |
| `repeated T`（T 为消息、string、bytes） | `::google::protobuf::RepeatedPtrField<T>` | `T[]` |

> `oneof` 字段不能声明为 `repeated`。

### Map 类型

`map<KeyType, ValueType>` 在 C++ 中映射为 `::google::protobuf::MapFieldLite<KeyType, ValueType>`，在 TypeScript 中映射为 `{ [key: string]: ValueType }`：

| Proto 声明 | TypeScript 类型 |
|-----------|----------------|
| `map<string, string>` | `{ [key: string]: string }` |
| `map<int32, Address>` | `{ [key: string]: Address }` |

- Map 字段不能是 `repeated`
- Key 类型可以是任何整数或字符串类型（除浮点类型和 bytes 外的任何标量类型），枚举和 proto 消息不能作为 key_type
- Value 类型可以是任何类型，除了另一个 map

### Oneof 类型

`oneof` 字段在 TypeScript 中映射为可辨识联合类型（discriminated union），格式为 `{case, value}`：

| Proto 声明 | TypeScript 类型 |
|-----------|----------------|
| `oneof select { string sX = 1; int32 iX = 2; }` | `{case: "sX", value: string} \| {case: "iX", value: number} \| {case: undefined, value: undefined}` |

使用示例：

```typescript
// 读取 oneof 字段
let selection = example.select;
if (selection.case === "sX") {
  console.log(selection.value); // 类型收窄为 string
}

// 设置 oneof 字段
example.select = { case: "sX", value: "hello" };
```

### Message 类型

- 每个 proto `message` 生成一个同名的 TypeScript **类**（而非纯接口），类中包含所有字段声明
- 同时生成一个同名 `$` 前缀的辅助接口（如 `$Example`），用于构造函数的初始化参数
- 子消息字段为可选（`?`），未设置时返回 `undefined`
- 对子消息字段的 getter 返回的是副本，修改后需重新赋值才能生效

## Enum 枚举示例

```protobuf
enum Kind {
    KIND_UNSPECIFIED = 0;
    KIND_FIRST = 1;
    KIND_SECOND = 2;
}
```

将被映射为：

```typescript
export const enum Kind {
    KIND_UNSPECIFIED = 0,
    KIND_FIRST = 1,
    KIND_SECOND = 2,
}
```

## Arena 内存管理

本工具支持 Arena 内存管理（默认开启）。Arena 是一种内存池机制，适合需要频繁创建和销毁 protobuf 消息的场景，可以显著减少内存分配和释放的开销。

通过 `enable_arena_switch` 选项，可以在 `.d.ts` 中生成 `setArenaEnabled` 函数声明，允许在运行时动态切换 Arena 模式：

```typescript
import { setArenaEnabled } from 'library';

// 在创建任何 protobuf 消息前调用，且只能调用一次
setArenaEnabled(false); // 关闭 Arena 模式
```

> **注意**：`setArenaEnabled` 只能在首次使用前调用一次，后续调用会被忽略。

## JSON 序列化

启用 `enable_json` 选项后，会生成全局函数 `toJsonString`，可将任意 protobuf 消息序列化为 JSON 字符串：

```typescript
import { toJsonString } from 'library';

let example = new Example({ name: "Alice", age: 18 });
let json = toJsonString(example);
console.log(json); // {"name":"Alice","age":18}
```

> **注意**：使用 `enable_json` 时，proto 文件不能指定 `option optimize_for = LITE_RUNTIME`，且必须链接 `libprotobuf.so`（非 `libprotobuf-lite.so`）。

## 注意事项

1. 本工具仅验证与 Protobuf 30.2 兼容，其他版本可能无法正常工作
2. 使用 `protoc-gen-napi` 生成的代码进行字段访问时：
   - 若字段为子消息，对子消息字段的修改不会影响到父消息，可通过将修改后的子消息重新赋值给字段来使其生效
   - 若字段有 `repeated` 修饰符，对获取到的数据（数组）进行修改无法影响到原数据，可通过将修改后的数组重新赋值给字段来使其生效
   - 若字段为 map 类型，对获取到的数据（map）进行修改无法影响到原数据，可通过将修改后的 map 重新赋值给字段来使其生效
3. 若使用了 `enable_json` 选项，proto 文件不能指定 `option optimize_for = LITE_RUNTIME`，且不能链接 `libprotobuf-lite.so`，需要链接 `libprotobuf.so`
4. `index_ts` 指定的文件是 module 的入口文件，后缀名可以是 `.ets` 或 `.ts`。若为后者，使用本项目提供的类型时可能必须添加类型标注
5. 启用 `enable_clone` 时，`clone()` 方法会深拷贝当前消息，返回一个完全独立的新实例。在 Arena 模式下，clone 出的新实例使用独立的 Arena
6. 启用 `enable_namespace` 时，会按兼容 protobuf-js 的格式生成代码：类型包裹在 namespace 中，跨文件引用使用 namespace 路径而非 import，`int64`/`uint64` 放宽为 `number | bigint`。此模式适用于 `@ohos/protobufjs` 等 protobuf-js 生态的运行时
7. `napi_utils.h`/`napi_utils.cpp` 会被原样复制到输出目录，它们是生成的 NAPI 桩代码的运行时依赖，不可删除

## 限制条件

1. 仅验证支持 Protobuf 30.2 版本
2. 主要针对 HarmonyOS 平台设计
3. 需要配合 Google 官方 protoc 和 protobuf 运行时库使用

## 已知问题

目前暂无已知的重大问题。如果您在使用过程中发现问题，请通过下方联系方式报告。

## Submodule 说明

本项目使用 Git submodule 管理 Google protobuf 30.2 源码：

```bash
git submodule add https://github.com/protocolbuffers/protobuf.git protobuf-30.2
```

克隆本项目后，请务必运行以下命令以正确初始化 submodule：

```bash
git submodule update --init --recursive
```

## 联系方式

如有问题或建议，请通过以下方式联系：
- 提交 Issue
- 发送邮件至项目维护者
