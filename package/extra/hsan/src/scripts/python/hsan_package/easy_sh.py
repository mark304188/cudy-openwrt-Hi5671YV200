#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: Simple replacement for `sh` modules.
# Author: HSAN
# Create: 2024/05/28
# History:
#

from subprocess import PIPE, Popen, STDOUT

class Easy_Sh:
    def __init__(self, *args, **kwargs):
        pass

    def unpack(self, nest):
        for each in nest:
            if type(each) == list:
                for sub in self.unpack(each):
                    yield sub
            else:
                yield each

    def __run(self, *args, **kwargs):

        def try_decode(b_text: bytes()) -> str:
            try:
                return b_text.decode("utf-8")
            except:
                return str(b_text)

        command = [self.__name, *args]
        _ = lambda *arg, **kwarg: True
        out_func = _
        done_func = _
        err_func = _
        for key, value in kwargs.items():
            if key == "_out":
                out_func = value
            elif key == "_done":
                done_func = value
            elif key == "_err":
                err_func = value
            else:
                command.extend([f"-{key}", value])

        command = list(map(lambda x: f"{x}", self.unpack(command)))
        with Popen(command, stdin=None, stdout=PIPE, stderr=STDOUT) as p:
            while True:
                text = p.stdout.readline()
                if text == b'' and not p.poll() is None:
                    break
                if text != b'':
                    out_func(try_decode(text))

            out_text, err_text = p.communicate()
            if out_text:
                out_func(try_decode(out_text))
            if err_text:
                err_func(try_decode(err_text))
            return_code = p.poll()

        done_func(" ".join(command), False if return_code else True, return_code)
        if return_code != 0:
            raise RuntimeError(f"{return_code} run {' '.join(command)} fail\n")

    def __getattr__(self, item):
        self.__name = item
        return self.__run

    def __call__(self, *args, **kwargs):
        if not args:
            raise RuntimeError("command notfound")
        self.__name = args[0]
        return self.__run(*args[1:], **kwargs)

if __name__ == "__main__":
    sh = Easy_Sh()
    sh.ls("-al", _out=print, _err=print)
