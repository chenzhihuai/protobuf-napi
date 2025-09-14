from __future__ import annotations
import sys
from typing import Any


class Options:
    def __init__(self):
        self.dts_out = "dts_out" # 默认
        self.disable_const_enum = False
        self.help = False

    @staticmethod
    def dump_help():
        print("""
usage:
    protoc --napi_out=<OUT_DIR> [--napi_opt=suffix=.napi.cc] ...
options:
    help: dump this message
    dts_out: .d.ts output path, default is dts_out
    disable_const_enum: disable const enum generation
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
            if item in ["disable_const_enum"]:
                opts.disable_const_enum = True
            continue
        key, val = item.split("=", 1)
        if key == "dts_out":
            opts.dts_out = val
        else:
            print(f"ignored unknown option: {key}", file=sys.stderr)
    return opts
