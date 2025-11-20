# 适配指导

## 相关依赖

本工具只与Protobuf 30.2兼容。其他版本理论上也可以运行，但未进行测试。

该工具主要是将Protobuf生成的C++代码适配为NAPI代码。因此，需要依赖Protoc生成的C++代码以及Protobuf的C++运行时库。

相关依赖项有：
1. [Protobuf 30.2](https://github.com/protocolbuffers/protobuf/releases/tag/v30.2)
2. uv>=0.8.0
3. python>=3.11
4. git
5. cmake
6. ninja
7. DevEco Studio

## 安装与构建

以下安装和构建过程基于macOS 15.x系统。

### 安装依赖项

```shell
brew install git uv python@3.11 cmake ninja
```

### 克隆本项目并将项目添加到PATH中

```shell
git clone https://gitcode.com/loongfei/protoc-gen-napi.git
cd protoc-gen-napi
export PATH=$PATH:$(pwd)
```

### 构建Protobuf 30.2

在执行以下命令之前，请确保已安装Git。并检查`scripts/build_protobuf.sh`文件中定义的变量将其设置为你期望的值：
- OHOS_NDK_HOME：理论上来说，该变量应该设置为你的DevEco NDK路径。
- INSTALL_PREFIX：该变量应该设置为Protobuf安装路径，这里我们期望将proto文件生成C++代码，并将其包装以ArkTS接口的形式暴露出来，最终的产物为一个**har包**。所以建议在har包所在工程的根目录下创建`third_party/libprotobuf-lite`这样的目录用于存储protobuf的产物。

```shell
git clone -b v30.2 --depth 1 https://github.com/protocolbuffers/protobuf.git protobuf-30.2
cd protobuf-30.2
git switch -c v30.2
sh ../scripts/build_protobuf.sh
export PATH=$(pwd)/build_protoc:$PATH
cd ..
```

### 编译proto文件

以本项目中的protos目录为例，将生成的产物放到`sample/PbCpp/library/src/main/cpp/pb_lite`目录下：

```shell
protoc --cpp_out=./sample/PbCpp/library/src/main/cpp/pb_lite -I ./protos ./protos/*.proto
protoc --napi_out=./sample/PbCpp/library/src/main/cpp/pb_lite --napi_opt=dts_out=./sample/PbCpp/library/src/main/cpp/types/libpbcpp -I ./protos ./protos/*.proto
```

## 代码适配

该处假定适配目标为从`@bufbuild/protobuf-es`到本项目的适配。

`@bufbuild/protobuf-es`会为每一个proto文件中的类型定义生成相应的TS类型定义文件，实际使用中主要有proto类型（假设为`message Person`）的ArkTS类型定义（`type Person`）和Schema定义（`PersonSchema`）。

此外还有两个`@bufbuild/protobuf-es`运行时提供的序列化/反序列化函数`toBinary`和`fromBinary`，以及一个用于构造类型的对象的函数`create`。

本项目生成的TS类型定义文件则不同，会直接为proto类型生成一个ArkTS类型定义，该类型除了包含相应的字段外，还包含一个构造函数、一个静态成员函数（`fromBinary`）和一个实例成员函数（`toBinary`）。

下面分别就构造实例、序列化、反序列化三个场景进行介绍。

假设proto文件为：

```protobuf
message Person {
    string name = 1;
    int32 age = 2;
}
```

### 构造实例

`@bufbuild/protobuf-es`版本：

```typescript
let person = create(PersonSchema)
person.name = 'Alice'
person.age = 18
// or
let person1 = create(PersonSchema, {
    name: 'Alice',
    age: 18
})
```

`protoc-gen-napi`版本：

```typescript
let person = new Person()
person.name = 'Alice'
person.age = 18
// or
let person1 = new Person({
    name: 'Alice',
    age: 18
})
```

### 序列化

`@bufbuild/protobuf-es`版本：

```typescript
let bytes = toBinary(PersonSchema, person)
```

`protoc-gen-napi`版本：

```typescript
let bytes = person.toBinary()
```

### 反序列化

`@bufbuild/protobuf-es`版本：

```typescript
let person = fromBinary(PersonSchema, bytes)
```

`protoc-gen-napi`版本：

```typescript
let person = Person.fromBinary(bytes)
```

### 注意事项

使用`protoc-gen-napi`生成的代码进行字段访问时：

1. 如果字段为子消息，那么对子消息的字段修改不会影响到父消息，可以通过将修改后的子消息重新赋值给字段来使其生效；
2. 如果字段有repeated修饰，对于拿到的数据（数组）进行修改无法影响到原数据，可以通过将修改后的数组重新赋值给字段来使其生效；
3. 如果字段为map类型，对于拿到的数据（map）进行修改无法影响到原数据，可以通过将修改后的map重新赋值给字段来使其生效。
