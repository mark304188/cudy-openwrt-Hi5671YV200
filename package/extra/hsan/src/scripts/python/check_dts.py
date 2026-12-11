#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2024-2024. All rights reserved.
# Description: check dts config
# Author: HSAN
# Create: 2024/10/10
# History:
#

import re
import sys
import os
from typing import List, Dict
sys.path.append(f"{os.path.dirname(__file__)}/pypi_package")
import fdt

class Config:
    def __init__(self, prop_string: Dict[str, List[str]]={}, node_path: List[str]=[], prop_name: List[str]=[], mul_match=[]):
        self.prop_string = prop_string
        self.node_path = node_path
        self.prop_name = prop_name
        self.mul_match = mul_match

class check_dtb_ruler:
    def __init__(self, blocklist: Config, whitelist: Config, dtb_path):
        self.blocklist = blocklist
        self.whitelist = whitelist
        self.is_violations = False
        self.w_prop_name_reg = re.compile("|".join(self.whitelist.prop_name))
        self.w_node_path_reg = re.compile("|".join(self.whitelist.node_path))
        with open(dtb_path, "rb") as f:
            dtb_data  = f.read()
        self.dt2 = fdt.parse_dtb(dtb_data)
        self.black_list_phandle = {}
        self.find_prop_string_phandle()
        self.find_node_phandle()

    def find_prop_string_phandle(self):
        for key, value in self.blocklist.prop_string.items():
            fdt_node = self.dt2.search(key, itype=fdt.ItemType.PROP_STRINGS, path="/")
            for each in fdt_node:
                if set(each.data).intersection(set(self.blocklist.prop_string[key])):
                    phandle = self.dt2.search("phandle", itype=fdt.ItemType.PROP_WORDS, path=each.path)
                    alias_name = "(null)"
                    try:
                        for i in self.dt2.search("", itype=fdt.ItemType.PROP_STRINGS, path="/__symbols__"):
                            if i.value == each.path:
                                alias_name = i.name
                                break
                    except:
                        alias_name = "symbols-notfound"
                    if phandle:
                        self.black_list_phandle[phandle[0].value] = alias_name

    def find_node_phandle(self):
        for node in self.dt2.search("", itype=fdt.ItemType.NODE, path="/"):
            for ext_node_path in self.blocklist.node_path:
                if re.findall(ext_node_path, node.path):
                    phandle = self.dt2.search("phandle", itype=fdt.ItemType.PROP_WORDS, path=node.path)
                    alias_name = "(null)"
                    try:
                        for i in self.dt2.search("", itype=fdt.ItemType.PROP_STRINGS, path="/__symbols__"):
                            if i.value == node.path:
                                alias_name = i.name
                                break
                    except:
                        alias_name = "symbols-notfound"
                    if phandle:
                        self.black_list_phandle[phandle[0].value] = alias_name

    def find_citation_node(self):

        def to_alias(key):
            name = self.black_list_phandle.get(key)
            if name:
                return f"&{name}"
            return f"{key}"

        def is_skip_node_path(node):

            def get_node_parent_compatible(node):
                try:
                    return self.dt2.search("compatible", itype=fdt.ItemType.PROP_STRINGS, path=node.path)[0].data
                except:
                    return "__notfound__"

            def is_skip_mul(tag, node):

                if tag.get("path") and node.parent.path != tag.get("path"):
                    return False

                if not set([tag.get("compatible")]).intersection(set(get_node_parent_compatible(node))):
                    return False

                reg = re.compile("|".join(tag["prop_name"]))
                if tag["prop_name"] and re.match(reg, node.name):
                    return True

                return False

            if self.whitelist.prop_name and re.match(self.w_prop_name_reg, node.name):
                return True

            if self.whitelist.node_path and re.match(self.w_node_path_reg, node.path):
                return True

            for p_node_props in node.parent.props:
                for key, v in self.whitelist.prop_string.items():
                    if p_node_props.name == key and set(p_node_props.data).intersection(set(v)):
                        return True

            for each in self.whitelist.mul_match:
                if is_skip_mul(each, node):
                    return True

            return False

        for node in self.dt2.search("", itype=fdt.ItemType.PROP_WORDS, path="/"):

            if is_skip_node_path(node):
                continue

            black_list_phandle_p = set(map(lambda x: x, self.black_list_phandle))
            if set(node.data).intersection(set(black_list_phandle_p)):
                data = set(node.data).intersection(set(black_list_phandle_p))
                print("---" * 20, "[Error]", "---" * 20)
                print(node.path)
                print()
                dts_t = node.parent.to_dts()
                alias_dts = " ".join(list(map(to_alias, node.data)))
                info = re.sub("(.*)(" + node.name + ".*)(<.*)", \
                    fr"\1\2<{alias_dts}>;" + r"\n\1\033[91m" + "^" * (len(node.name) + len(alias_dts) + 6) + \
                        " Contains nodes that are prohibited from referencing\033[0m", dts_t)
                print(info)

                self.is_violations = True

        if self.is_violations:
            sys.exit(-1)

if __name__ == "__main__":
    blacklist = Config(prop_string = {"compatible": ["snps,dw-apb-gpio-port"]}, \
        node_path = ["^/pinctrl.*/.*$"])
    # 将跳过检查整个节点
    whitelist = Config(prop_string = {"compatible": ["hsan,gpio-pwm", "hsan,crg", "arm,pl310-cache", "arm,pl310-cache"]},
        # 跳过检查dts中的匹配字段
        node_path = ["^/thermal-zones/cls0/cooling-maps/map0$"],
        prop_name = [".*x_ring$", "^bit$", "^bits$", "^reg.*", \
            ".*phandle$", ".*mask$", "^interrupts$", "^resets$", ".*offset$", \
            "^nnimode$", "^#.*$", "^hwver$", "cache", "^iatu_.*", "^cache.*", "^timeout-sec$"],
        mul_match = [{"compatible": "snps,dw-apb-ssi", "prop_name": ["^num-cs$"]},
            {"compatible": "hsan,mac", "prop_name": ["^port$", "^cnt-clr$"]},
            {"compatible": "fixed-factor-clock", "prop_name": ["^clock-div$",]},
            {"compatible": "hsan,iomux", "prop_name": ["^iomux-jtag-sel-offset$", "^iomux-jtag-sel-value$"]},
            {"compatible": "hsan,rstinfo", "prop_name": ["^rstinfo-type$",]},
            {"compatible": "snps,dw-wdt", "prop_name": ["^timeout-sec$",]},
            {"compatible": "hsan,pie", "prop_name": ["^acp-pre-cfg-attr$",]},
            {"compatible": "hsan,dp", "prop_name": ["^wifi_vport$",]},
            {"compatible": "hsan,mii_misc", "prop_name": ["^default-value$",]},
            ])

    a = check_dtb_ruler(blacklist, whitelist, sys.argv[1])
    a.find_citation_node()
