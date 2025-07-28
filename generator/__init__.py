from __future__ import annotations

from typing import Mapping
from google.protobuf.compiler import plugin_pb2 as plugin
from .options import parse_options
from .templates import TemplateRenderer
from .descriptor_ext import ProtoFile
from .generator import _generate_single_file, _output_filename


def generate_code(request: plugin.CodeGeneratorRequest) -> plugin.CodeGeneratorResponse:
    opts = parse_options(request.parameter)
    renderer = TemplateRenderer()

    response = plugin.CodeGeneratorResponse(supported_features=plugin.CodeGeneratorResponse.FEATURE_SUPPORTS_EDITIONS)

    # 预解析所有文件
    file_map: Mapping[str, ProtoFile] = {fd.name: ProtoFile(fd, opts) for fd in request.proto_file}

    for file_to_gen in request.file_to_generate:
        proto_file = file_map[file_to_gen]
        header_content, cc_content = _generate_single_file(proto_file, file_map, renderer)
        header_name, cc_name = _output_filename(file_to_gen)
        response.file.add(name=header_name, content=header_content)
        response.file.add(name=cc_name, content=cc_content)

    return response
