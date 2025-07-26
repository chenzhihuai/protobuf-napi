#!/bin/bash
if [ -n "${OHOS_SDK_HOME}" ]; then
    echo "OHOS_SDK_HOME is set to ${OHOS_SDK_HOME}"
else
    OHOS_SDK_HOME=/Applications/DevEco-Studio.app/Contents/sdk/default/openharmony
fi

PROTOBUF_REPO_DIR=
PROTOBUF_FILES=
OHOS_MODULE_CPP_DIR=

cd $PROTOBUF_REPO_DIR

rm -rf build_protoc && mkdir build_protoc && cd build_protoc
cmake .. -GNinja \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG -Wno-unused-command-line-argument" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_STANDARD=17 \
    -Dprotobuf_INSTALL=OFF \
    -Dprotobuf_BUILD_TESTS=OFF \
    -Dprotobuf_BUILD_LIBUPB=OFF
ninja protoc
mkdir $OHOS_MODULE_CPP_DIR/pb_lite
./protoc --cpp_out=$OHOS_MODULE_CPP_DIR/pb_lite -I $PROTOBUF_FILES $PROTOBUF_FILES/*.proto
cd ..

rm -rf build_ohos && mkdir build_ohos && cd build_ohos
export PATH=$OHOS_SDK_HOME/native/build-tools/cmake/bin:$PATH
cmake .. -GNinja \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG -Wno-unused-command-line-argument" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_STANDARD=17 \
    -Dprotobuf_INSTALL=OFF \
    -Dprotobuf_BUILD_TESTS=OFF \
    -Dprotobuf_BUILD_LIBUPB=OFF \
    -DOHOS_STL=c++_shared \
    -DOHOS_ARCH=arm64-v8a \
    -DOHOS_PLATFORM=OHOS \
    -DCMAKE_TOOLCHAIN_FILE=$OHOS_SDK_HOME/native/build/cmake/ohos.toolchain.cmake \
    # -Dprotobuf_BUILD_SHARED_LIBS=ON
ninja libprotobuf-lite
cp -r ../src/google $OHOS_MODULE_CPP_DIR/include
cp -r ./_deps/absl-src/absl $OHOS_MODULE_CPP_DIR/include
find $OHOS_MODULE_CPP_DIR/include -type f -not -name "*.h" -and -not -name "*.inc" -delete
if [ ! -d "$OHOS_MODULE_CPP_DIR/libs/arm64-v8a" ]; then
    mkdir -p $OHOS_MODULE_CPP_DIR/libs/arm64-v8a
fi
find . -name \*.a -exec cp {} $OHOS_MODULE_CPP_DIR/libs/arm64-v8a \;
cd ..
