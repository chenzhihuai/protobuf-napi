from __future__ import annotations
import argparse
from typing import Any

class Options:
    def __init__(self):
        self.output_suffix = ".napi.cc"  # 默认

def parse_options(parameter: str | None) -> Options:
    opts = Options()
    if not parameter:
        return opts

    # 简单解析 key=value 列表
    for item in parameter.split(","):
        if "=" not in item:
            continue
        key, val = item.split("=", 1)
        if key == "suffix":
            opts.output_suffix = val
        # TODO(user): 添加更多自定义参数
    return opts
