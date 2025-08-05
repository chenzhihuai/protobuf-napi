from __future__ import annotations

import pathlib, os
from typing import Mapping
from google.protobuf.compiler import plugin_pb2 as plugin
from google.protobuf.descriptor_pool import DescriptorPool
from .options import parse_options
from .templates import TemplateRenderer
from .descriptor_ext import ProtoFile
from .generator import _generate_single_file, _output_filename


def generate_code(request: plugin.CodeGeneratorRequest) -> plugin.CodeGeneratorResponse:
    opts = parse_options(request.parameter)
    response = plugin.CodeGeneratorResponse(supported_features=plugin.CodeGeneratorResponse.FEATURE_SUPPORTS_EDITIONS)
    if opts.help:
        return response

    # 预解析所有文件
    pool = DescriptorPool()
    file_map: Mapping[str, ProtoFile] = {fd.name: ProtoFile(fd, opts) for fd in request.proto_file}
    for fd in request.proto_file:
        pool.Add(fd)
    renderer = TemplateRenderer(pool)
    all_in_one_init = []
    for file_to_gen in request.file_to_generate:
        proto_file = file_map[file_to_gen]
        header_content, cc_content, dts_content = _generate_single_file(proto_file, file_map, renderer)
        header_name, cc_name, dts_name = _output_filename(file_to_gen)
        response.file.add(name=header_name, content=header_content)
        response.file.add(name=cc_name, content=cc_content)
        all_in_one_init.append((header_name, proto_file))

        dts_path = pathlib.Path(opts.dts_out) / dts_name
        os.makedirs(dts_path.parent, exist_ok=True)
        dts_path.write_text(dts_content)

    response.file.add(name="napi_init.h", content=renderer.all_in_one_init(all_in_one_init))

    response.file.add(
        name="napi_utils.h", content=(pathlib.Path(__file__).parent.parent / "cpp/napi_utils.h").read_text()
    )
    response.file.add(
        name="napi_utils.cpp", content=(pathlib.Path(__file__).parent.parent / "cpp/napi_utils.cpp").read_text()
    )

    return response
