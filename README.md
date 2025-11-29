# protoc-gen-napi

这是一个用于将 Protocol Buffer (protobuf) 生成的 C++ 代码适配为 NAPI 代码的工具。它可以帮助开发者更方便地在支持 NAPI 的环境中（如 OpenHarmony）使用 protobuf 进行数据序列化和反序列化操作。

## 功能特性

- 将 protobuf 生成的 C++ 代码转换为 NAPI 接口代码
- 提供 TypeScript 类型定义文件 (.d.ts) 生成
- 支持基本的 protobuf 数据类型映射
- 适配 OpenHarmony 平台的 NAPI 规范

## 项目结构说明

本项目包含了以下几个重要部分：
- `generator/`: 核心代码生成器
- `cpp/`: 生成的 C++ 代码所依赖的工具函数，用于简化生成的代码
- `protos/`: 示例 protobuf 定义文件
- `protobuf-30.2/`: Google protobuf 30.2 版本源码（作为 submodule）
- `sample/`: 示例工程，是一个鸿蒙应用工程，内部使用了该工具生成的代码来进行 protobuf 的序列化反序列化
- `scripts/`: 包含将 protobuf 运行时库交叉编译为能在鸿蒙系统上运行版本的脚本

## 环境依赖

- uv (推荐使用)
- python 3.11 + protobuf (>= 6.31.1)
- protoc (必需，推荐使用 30.2 版本)
- git
- cmake
- ninja
- DevEco Studio

## 安装指南

### 1. 克隆项目及子模块

```bash
git clone https://gitcode.com/loongfei/protoc-gen-napi.git
cd protoc-gen-napi
git submodule update --init --recursive
export PATH=$PATH:$(pwd)
```

注意：本项目使用了 Google protobuf 30.2 作为 submodule。请务必使用 `git submodule update --init --recursive` 命令来初始化并更新所有子模块。

### 2. 安装依赖项

```shell
brew install git uv python@3.11 cmake ninja
```

### 3. 安装 Python 依赖

如果您使用 uv（推荐）：
```bash
uv sync
```

如果您使用 pip：
```bash
pip install "protobuf>=6.31.1"
```
并手动修改 [protoc-gen-napi](./protoc-gen-napi) 文件，将 `uv run $CUR_DIR/main.py "$@"` 修改为 `python $CUR_DIR/main.py "$@"`。

## 构建 Protobuf 30.2

在执行以下命令之前，请确保已安装 Git。并检查 [scripts/build_protobuf.sh](./scripts/build_protobuf.sh) 文件中定义的变量将其设置为你期望的值：
- OHOS_NDK_HOME：理论上来说，该变量应该设置为你的 DevEco NDK 路径。
- INSTALL_PREFIX：该变量应该设置为 Protobuf 安装路径，这里我们期望将 proto 文件生成 C++ 代码，并将其包装以 ArkTS 接口的形式暴露出来，最终的产物为一个 **har 包**。所以建议在 har 包所在工程的根目录下创建 `third_party/libprotobuf-lite` 这样的目录用于存储 protobuf 的产物。

```shell
cd protobuf-30.2
git switch -c v30.2
sh ../scripts/build_protobuf.sh
export PATH=$(pwd)/build_protoc:$PATH
cd ..
```

## 使用方法

### 1. 生成 C++ 代码

首先需要使用 Google 官方提供的 protoc 工具生成 C++ 代码：

```bash
protoc --cpp_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto
```

参数说明：
- `--cpp_out=`: 指定 C++ 代码输出目录
- `-I`: 指定 proto 文件搜索路径
- `./protos/*.proto`: 要处理的 proto 文件

### 2. 生成 NAPI 代码

然后使用本工具生成对应的 NAPI 代码：

```bash
protoc --napi_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto
```

如果需要同时生成 TypeScript 类型定义文件，可以使用如下命令：

```bash
protoc --napi_out=./sample/PbCpp/library/src/main/cpp/pb_lite --napi_opt=dts_out=./sample/PbCpp/library/src/main/cpp/types/libpbcpp -I ./protos ./protos/*.proto
```

## 自定义选项

当前支持的自定义选项包括：

- `help`: 显示帮助信息
- `dts_out`: .d.ts 输出路径，默认为 dts_out
- `disable_const_enum`: 禁用常量枚举生成
- `enable_clone`: 启用克隆函数生成
- `enable_json`: 启用 toJsonString 函数生成
- `enable_namespace`: 启用 .d.ts 中的命名空间生成
- `enable_arena_switch`: 启用 .d.ts 中的 arena 切换函数生成
- `index_ts`: index.ts 路径，默认不生成，如果设置了 enable_namespace 则忽略此选项

使用示例：
```bash
protoc --napi_out=./out --napi_opt=enable_clone,enable_json,dts_out=./types -I ./protos ./protos/*.proto
```

## 编译 protobuf 运行时库

使用该项目生成的代码需要 protobuf 运行时库，并且需要将其交叉编译为能在鸿蒙系统上运行的版本。编译脚本位于 [scripts/build_protobuf.sh](./scripts/build_protobuf.sh)，可以根据需要修改其中的配置参数：

- `OHOS_NDK_HOME`: DevEco NDK 路径
- `INSTALL_PREFIX`: Protobuf 安装路径

## 开发指南

### 1. 安装 VS Code 扩展

为了更好的开发体验，请安装以下 VS Code 扩展：
- Python
- Pylance
- Black Formatter (用于格式化 Python 代码)

### 2. 代码结构

主要组件包括：
- [main.py](./main.py): 程序入口点
- [generator/generator.py](./generator/generator.py): NAPI 代码生成器核心逻辑
- [generator/generator_dts.py](./generator/generator_dts.py): TypeScript 类型定义生成器
- [generator/templates.py](./generator/templates.py): 代码模板定义

## Proto 类型映射说明

### 标量类型和映射类型

> 更多详细信息请参考 [Scalar Value Types](https://protobuf.dev/programming-guides/proto3/#scalar)

### Repeated 类型

- 当 T 是整数、浮点数或枚举类型时，repeated 类型 T 映射为 `::google::protobuf::RepeatedField<T>`
- 当 T 是消息、字符串或字节类型时，repeated 类型 T 映射为 `::google::protobuf::RepeatedPtrField<T>`
- oneof 不能是 repeated

### Map 类型

map 类型映射为 `::google::protobuf::MapFieldLite<KeyType, ValueType>`：
- Map 字段不能是 repeated
- Key 类型可以是任何整数或字符串类型（除浮点类型和 bytes 外的任何标量类型），注意枚举和 proto 消息不能作为 key_type
- Value 类型可以是任何类型，除了另一个 map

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

## 注意事项

1. 本工具仅验证与 Protobuf 30.2 兼容，其他版本可能无法正常工作
2. 在使用 `protoc-gen-napi` 生成的代码进行字段访问时：
   - 如果字段为子消息，对子消息的字段修改不会影响到父消息，可通过将修改后的子消息重新赋值给字段来使其生效
   - 如果字段有 repeated 修饰符，对获取的数据（数组）进行修改无法影响到原数据，可通过将修改后的数组重新赋值给字段来使其生效
   - 如果字段为 map 类型，对获取的数据（map）进行修改无法影响到原数据，可通过将修改后的 map 重新赋值给字段来使其生效
3. 如果使用了 `enable_json` 选项，那么 proto 文件不能指定 `option optimize_for = LITE_RUNTIME`，且不能链接 `libprotobuf-lite.so`，需要链接 `libprotobuf.so`
4. `index_ts` 指定的文件是一个 module 的入口文件，后缀名可能为 `.ets` 或者 `.ts`，若为后者，那么在使用本项目提供的类型时，可能必须添加类型标注

## 限制条件

1. 仅验证支持 Protobuf 30.2 版本
2. 主要针对 OpenHarmony 平台设计
3. 需要配合 Google 官方 protoc 和 protobuf 运行时库使用

## 已知问题

目前暂无已知的重大问题。如果您在使用过程中发现问题，请通过下方联系方式报告。

## Submodule 说明

本项目使用 Git submodule 来管理 Google protobuf 30.2 源码：

```bash
git submodule add https://github.com/protocolbuffers/protobuf.git protobuf-30.2
```

在克隆本项目后，请务必运行以下命令以正确初始化 submodule：

```bash
git submodule update --init --recursive
```

## 联系方式

如有问题或建议，请通过以下方式联系：
- 提交 Issue
- 发送邮件至项目维护者
