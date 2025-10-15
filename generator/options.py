from __future__ import annotations
import sys
from typing import Any


class Options:
    def __init__(self):
        self.dts_out = "dts_out" # 默认
        self.index_ts = None
        self.disable_const_enum = False
        self.enable_clone = False
        self.help = False

    @staticmethod
    def dump_help():
        print("""
usage:
    protoc --napi_out=<OUT_DIR> [--napi_opt=dts_out=./dts_out] ...
options:
    help: dump this message
    dts_out: .d.ts output path, default is dts_out
    disable_const_enum: disable const enum generation
    enable_clone: enable clone function generation
    index_ts: index.ts path, do not generate by default
        """, file=sys.stderr)


def parse_options(parameter: str | None) -> Options:
    opts = Options()
    if not parameter:
        return opts

    # 简单解析 key=value 列表
    for item in parameter.split(","):
        if item in ["help", "?"]:
            Options.dump_help()
            opts.help = True
            return opts
        if "=" not in item:
            if item == "disable_const_enum":
                opts.disable_const_enum = True
            elif item == "enable_clone":
                opts.enable_clone = True
            continue
        key, val = item.split("=", 1)
        if key == "dts_out":
            opts.dts_out = val
        elif key == "index_ts":
            opts.index_ts = val
        else:
            print(f"ignored unknown option: {key}", file=sys.stderr)
    return opts
