#!/usr/bin/env python3
# coding=utf-8
#
# Copyright (c) Huawei Technologies Co., Ltd. 2023-2024. All rights reserved.
# Description: cmake build enter.
# Author: HSAN
# Create: 2023/05/05
# History:
#

import os
try:
    import sh
except ImportError:
    print("notfuound sh, use easy sh")
    from hsan_package.easy_sh import Easy_Sh
    sh = Easy_Sh()
import sys
sys.dont_write_bytecode = True
import logging
import argparse
import time
import datetime
import prettytable as pt

from typing import List, Dict, Any
from multiprocessing import Pool, cpu_count, Queue
from logging import handlers
from check_size import check_code_size, check_image, check_path


class Color:
    GREEN = '\033[92m'
    YELLOW = '\033[93m'
    RED = '\033[91m'
    BlUE = '\033[94m'
    END = '\033[0m'

    @classmethod
    def red(cls, string):
        return cls.RED + string + cls.END

    @classmethod
    def green(cls, string):
        return cls.GREEN + string + cls.END

    @classmethod
    def blue(cls, string):
        return cls.BlUE + string + cls.END

    @classmethod
    def yellow(cls, string):
        return cls.YELLOW + string + cls.END

config = {
    "CCACHE_MAX_SIZE": 10,
    "CUSTOM_BUILD_DIR": "tmp",
    "PRINT_INFO_COLECT_LV": "WARNING"
}
# 进程安全队列
queue = Queue()
res_queue = Queue()
# 最大支持100次编译任务队列
success_queue = Queue(maxsize=100)

def get_product_info() -> Dict[str, List[str]]:
    """
    @return 返回 根目录/chip 下的所有芯片及产品字典 {"chip-xxx": [xxx, xxx]}
    """
    info = {}
    for chip in os.listdir("chip"):
        if not os.path.isdir(os.path.join(os.getcwd(), "chip", chip)):
            continue
        info[chip] = list(map(
            lambda x: x.split("product_")[1],
            filter(
                lambda x: "product_" in x,
                os.listdir(os.path.join("chip", chip)))))

    return info

class Logger:
    level_relations = {
        'debug':logging.DEBUG,
        'info':logging.INFO,
        'warning':logging.WARNING,
        'error':logging.ERROR,
        'crit':logging.CRITICAL
    }

    def __init__(self, filename, level='info', when="D", backCount=1,
            sh_fmt='%(asctime)s - %(levelname)s: %(message)s',
            th_fmt='%(message)s'):

        if os.path.exists(filename):
            sh.rm(filename)
        self.logger = logging.getLogger(filename)
        format_str = logging.Formatter(sh_fmt)
        self.logger.setLevel(self.level_relations.get(level))
        log_sh = logging.StreamHandler()
        log_sh.setFormatter(format_str)
        log_trfh = handlers.TimedRotatingFileHandler(
            filename=filename,
            when=when,
            backupCount=backCount,
            encoding='utf-8')

        format_str2 = logging.Formatter(th_fmt)
        log_trfh.setFormatter(format_str2)
        self.logger.addHandler(log_sh)
        self.logger.addHandler(log_trfh)


class BuildProject:
    """ build
    """
    target_param = {
        "wrt:": "wrt WRT_TARGET=",
        ":": " ",
    }

    def __init__(
            self,
            chip_name: str = 'qishan',
            product_name: str = 'evb',
            build_type: str = "debug",
            thread_num: int = 1,
            targets :str = "prebuild_linux,build_linux,build_linux_sdk",
            version :str = "turnkey",
            without_kernel :bool = False):
        if len(targets) != 0:
            self.task_chain = targets.split(",")
            if "#" in self.task_chain[-1] :
                self.task_chain.pop()
            elif "build_mkp" not in self.task_chain:
                self.add_mkp_target(self.task_chain)
        else:
            self.task_chain = list()
        self.chip_name = chip_name
        self.product_name = product_name
        self.build_type = build_type
        self.thread_num = thread_num if thread_num > 0 else 1
        self.version = version
        self.without_kernel = without_kernel
        self.name = "{}_{}_{}".format(
            self.chip_name, self.product_name, self.build_type)

        self.build_dir = os.path.join(
            os.getcwd(), config.get("CUSTOM_BUILD_DIR"), self.name)
        self.root_dir = os.getcwd()
        self.output_dir = os.path.join(
            os.getcwd(), "output", self.name, "images")

        self.__gen_build_dir()

    @staticmethod
    def add_mkp_target(task_chain : List[str]):
        for i in range(len(task_chain) - 1, -1, -1):
            if "build" in task_chain[i] and task_chain[i][:5] == "build":
                task_chain.insert(i + 1, "build_mkp")
                print(Color.green("add Target: build_mkp"))
                return

    def __config_log(self):
        self.log = Logger(
            "{}/../{}.log".format(self.build_dir, self.name),
            sh_fmt='%(asctime)s {} : %(message)s'.format(self.name),
            th_fmt='%(message)s')

        self.stdout(
            "\n\nbuild {} process start at: {}\n\n".format(
                self.name,
                time.strftime("%Y-%m-%d %H:%M:%S", time.localtime())))


    def stdout(self, line):
        self.log.logger.info(line[:-1])

    def stderr(self, line):
        self.log.logger.info(line[:-1])
        queue.put(["{}".format(self.name), line])

    def done(self, cmd, success, exit_code):
        queue.put(["{}".format(self.name), success, exit_code, self.now_target])

    def __gen_build_dir(self):
        if not os.path.exists(self.build_dir):
            sh.mkdir(p=self.build_dir)
        if not os.path.exists(self.output_dir):
            sh.mkdir(p=self.output_dir)

    def __gen_makefile(self):
        # 可增加不必要编译检测
        os.chdir(self.root_dir)
        print("\n{} cmake info\n".format(self.name))
        try:
            sh.cmake(
                '-DCONFIG_CHIP_NAME={}'.format(self.chip_name),
                '-DCONFIG_PRODUCT_NAME={}'.format(self.product_name),
                '-DCMAKE_BUILD_TYPE={}'.format(self.build_type),
                '-DCONFIG_RELEASE_VERSION={}'.format(self.version),
                '-DCONFIG_SDK_WITHOUT_KERNEL={}'.format(
                    1 if self.without_kernel else 0,),
                B=self.build_dir,
                _out=self.stdout,
                _err=self.stdout)
            print("\n\nCMake generate done!\n\n")
        except Exception as e:
            queue.put(["{}".format(self.name), False, -1, ""])
            res_queue.put(-1)
            raise RuntimeError("\n\n{} CMake generate failed!\n\n".format(self.name))

    def make_target(self, target: str):
        def parse_target(target: str) -> List[str]:
            for each in self.target_param:
                if each in target:
                    return target.replace(each, self.target_param[each]).split()
            return [target]

        self.now_target = " ".join(parse_target(target))
        # 支持特定前缀参数
        sh.make(
            parse_target(target),
            j=self.thread_num,
            _out=self.stdout,
            _err=self.stderr,
            _done=self.done)

        self.stdout("{} make {} success!\n".format(self.name, target))
        return

    def build_all(self):
        os.chdir(self.build_dir)
        self.make_target("prebuild_linux")
        self.make_target("build_linux")
        self.make_target("build_linux_sdk")

    def run(self):
        self.__config_log()
        for target in self.task_chain:
            self.__gen_makefile()
            os.chdir(self.build_dir)
            self.make_target(target)
        return

class GetParams:

    def __init__(self, products: Dict[str, List[str]]):
        self.products = products
        self.chip_arr = list()
        self.product_arr = list()
        self.chips_args = dict()
        self.help_info = self.get_chip_info()
        commandParser = argparse.ArgumentParser(
            description=Color.yellow("Construction Parameters:\n\n") + self.help_info,
            epilog=Color.red("""NOTE:
    If -m matches -c failed, -c would be attached to first -m.
    If -t matches -c failed, -c would be attached to first -t.
    If -v matches -c failed, -c would be attached to first -v.
            """),
            formatter_class=argparse.RawTextHelpFormatter)
        build_group = commandParser.add_argument_group('Build Group:')
        build_group.add_argument('-c', '--chip', nargs='+',  action='append',
            choices=self.chip_arr)
        build_group.add_argument('-p', '--product', nargs='+', action='append',
            choices=self.product_arr).completer = self.compelete_product

        commandParser.add_argument("-m", "--module", nargs='+', action='append').completer = self.compelete_target
        commandParser.add_argument('-j', '--job', default=cpu_count()//2, nargs='?', const=cpu_count(),
            type=int, choices=range(1, cpu_count() + 1))
        commandParser.add_argument('-t', '--type', nargs='+', action='append',
            choices=['debug', 'release', 'turbo', 'user'])
        commandParser.add_argument('-a', '--all', action='store_true')
        commandParser.add_argument('-v', '--version', nargs='+', action='append')
        commandParser.add_argument('-without-kernel', '--without-kernel', action='store_true')
        self.commandParser = commandParser
        try:
            import argcomplete
            argcomplete.autocomplete(commandParser)
        except ImportError as e:
            pass
        self.build_args = self.get_parmas()

    def compelete_target(self, prefix, parsed_args, **kwargs):
        return ("prebuild_all", "prebuild_uboot_config", "prebuild_linux_config", "prebuild_hi_esbc",
            "prebuild_open_source", "prebuild_crosstool",
            "build_all", "build_uboot", "build_linux_sdk", "build_linux_drv", "build_linux_srv",
            "build_dts", "build_hi_esbc", "build_open_source", "build_solution", "build_gateway",
            "build_mkp", "clean_all", "clean_linux_sdk", "clean_uboot", "clean_hi_esbc")

    def unpack(self, nest: List[Any]):
        for each in nest:
            if type(each) == list:
                for sub in self.unpack(each):
                    yield sub
            else:
                yield each

    def compelete_product(self, prefix, parsed_args, **kwargs):
        if parsed_args.chip == None:
            return self.product_arr

        if parsed_args.product == None:
            return self.chips_args[list(self.unpack(parsed_args.chip))[0]]

        if len(list(self.unpack(parsed_args.chip))) == len(list(self.unpack(parsed_args.product))):
            return self.product_arr

        return self.chips_args[list(self.unpack(parsed_args.chip))[len(list(self.unpack(parsed_args.product)))]]

    def get_parmas(self):

        commandArg = vars(self.commandParser.parse_args())

        thread_num = commandArg["job"]

        if commandArg["module"] is None:
            targets = ["delete_all,prebuild_all,build_all"]
        else:
            targets = [*self.unpack(commandArg["module"])]

        if commandArg["type"] is None:
            types = ["debug"]
        else:
            types = [*self.unpack(commandArg["type"])]

        if commandArg["version"] is None:
            release_versions = ["turnkey"]
        else:
            release_versions = [*self.unpack(commandArg["version"])]

        build_args = []
        if not commandArg["all"]:
            if commandArg["chip"] is None or commandArg["product"] is None:
                print(Color.red("Missing parameters, Build failed!"))
                print(Color.blue(self.help_info))
                sys.exit(-1)

            chips = [*self.unpack(commandArg["chip"])]
            products = [*self.unpack(commandArg["product"])]
            chip_num = len(chips)

            if chip_num != len(products):
                print(chips, products, Color.red("Parameter mismatch, Build failed!"))
                print(Color.blue(self.help_info))
                sys.exit(-1)

            if chip_num != len(targets):
                print(Color.yellow("Warning:\nThe -m parameter mismatch, Use the first set of parameters!"))
                targets = [targets[0] for i in range(chip_num)]

            if chip_num != len(types):
                print(Color.yellow("Warning:\n The -t parameter mismatch, Use the first set of parameters!"))
                types = [types[0] for i in range(chip_num)]

            if chip_num != len(release_versions):
                print(Color.yellow("Warning:\n The -v parameter mismatch, Use the first set of parameters!"))
                release_versions = [release_versions[0] for i in range(chip_num)]

            threads = [thread_num for i in range(chip_num)]
            # if sum(threads) != thread_num:
            #     threads[0] += thread_num % chip_num

            for i in range(chip_num):
                if not self.check_build_args(chips[i], products[i]):
                    print(chips[i], Color.red("Invalid parameter:"), products[i], Color.red("Build failed!"))
                    print(self.help_info)
                    sys.exit(-1)
                build_args.append({"chip_name":chips[i],
                    "product_name":products[i],
                    "build_type":types[i],
                    "thread_num":threads[i],
                    "targets":targets[i],
                    "version":release_versions[i],
                    "without_kernel":commandArg["without_kernel"]})
        else:
            for chip, sublist in self.products.items():
                for p in sublist:
                    build_args.append(
                        {"chip_name":chip,
                        "product_name":p,
                        "build_type":types[0],
                        "thread_num":thread_num,
                        "targets":targets[0],
                        "version":release_versions[0],
                        "without_kernel":commandArg["without_kernel"]})

        return build_args

    def check_build_args(self, chip_name: str, product_name: str) -> bool:
        if chip_name in self.products:
            if product_name in self.products[chip_name]:
                return True

        print(self.help_info)
        return False

    def get_chip_info(self):
        table = pt.PrettyTable(["CHIP (-c)", "PRODUCTS (-p)"])
        table.align = 'l'
        for chip_name, product_names in self.products.items():
            self.chip_arr.append(chip_name)
            self.product_arr.extend(product_names)
            self.chips_args[chip_name] = list()
            self.chips_args[chip_name].extend(product_names)
            for product_name in product_names:
                table.add_row([Color.yellow(chip_name), Color.yellow(product_name)])
        return str(table)

    def __call__(self) -> List[Dict[str, str]]:
        return self.build_args


def error_callback(name):
    res_queue.put(-1)
    print("----------", name)
    # 等待捕获异常
    time.sleep(2)
    pool.terminate()

def callback(name):
    queue.put([name, "True", 0])
    success_queue.put([name])

class Analys_Colect:

    def __init__(self, info_level, build_arg: List[Dict[str, Any]], queue: Queue):
        self.lv = info_level
        self.table = pt.PrettyTable(["BUILD PROJECT", "USE TARGETS", "STATE"])
        self.build_arg = build_arg
        self.logger = dict()
        self.__config_table()
        self.queue = queue

    def __config_table(self):
        for iteam in self.build_arg:
            name = "{}_{}_{}".format(
                iteam["chip_name"],
                iteam["product_name"],
                iteam["build_type"])
            if len(iteam["targets"]) != 0:
                self.table.add_row([name, iteam["targets"], "taskChain"])
                self.__set_logger(name)
            else:
                self.table.add_row([name, "--doNothing--", "noTaskChin"])

    def analys_queue(self):
        tf = {True: Color.green("Success"), False: Color.red("Failed")}
        pool_num = len(self.build_arg)
        ready_num = 0
        while pool_num > ready_num:
            list_ = queue.get()
            if len(list_) == 2:
                name, print_ = list_
                self.logger[name](print_[:-1])
            elif len(list_) == 3:
                ready_num += 1
            else:
                name, state, code, target = list_
                if target != '':
                    self.table.add_row([name, Color.blue(target), tf.get(state)])
                if not state:
                    return

    def run(self):
        self.analys_queue()
        print(self.table)

    def __set_logger(self, name):
        build_dir = self.build_dir = os.path.join(os.getcwd(), config.get("CUSTOM_BUILD_DIR"))
        log_name = "{}/{}.log.filter".format(build_dir, name)
        if os.path.exists(log_name):
            sh.rm(log_name)
        logger = logging.getLogger(log_name)
        logger.setLevel(logging.INFO)
        format_str = logging.Formatter('%(message)s')
        log_trfh = handlers.TimedRotatingFileHandler(
            filename=log_name,
            when="D",
            backupCount=1,
            encoding='utf-8')
        log_trfh.setFormatter(format_str)
        logger.addHandler(log_trfh)
        self.logger[name] = logger.info

def set_ccache_size(size):
    with os.popen("which ccache") as f:
        if not f.read():
            print("ccache notfound")
            return
    with os.popen("ccache -p | grep 'max_size' | awk '{print $4}' | tr -cd '[0-9.]'") as f:
        ccache_now_size = f.read()
    if not ccache_now_size or float(ccache_now_size) != size:
        sh.ccache("-M {}G".format(size))
        print("set ccache size {}G".format(size))

if __name__ == "__main__":
    set_ccache_size(config["CCACHE_MAX_SIZE"])
    tx = time.time()
    build_args = GetParams(get_product_info())
    pool_max = cpu_count() if len(build_args()) > cpu_count() else len(build_args())
    pool_max = 1 if pool_max <= 0 else pool_max
    with Pool(pool_max) as pool:
        for item in build_args():
            bin_txt = 'tmp/{}_{}_{}/{}_{}_bin.txt'.format(item['chip_name'], item['product_name'], item['build_type'],
                                                          item['chip_name'], item['product_name'])
            if os.path.exists(bin_txt):
                os.remove(bin_txt)
            r = pool.apply_async(func=BuildProject(**item).run, callback=callback, error_callback=error_callback)
            # r.get()
        tes = Analys_Colect(10, build_args(), queue)
        pool.close()
        tes.run()
        pool.join()
    # build_info(build_args(), queue)
    check_success = True
    for item in build_args():
        base_txt = 'chip/{}/product_{}/size_baseline.json'.format(item['chip_name'], item['product_name'])
        bin_txt = 'tmp/{}_{}_{}/{}_{}_bin.txt'.format(item['chip_name'], item['product_name'], item['build_type'],
                                                      item['chip_name'], item['product_name'])
        images = 'output/{}_{}_{}/images'.format(item['chip_name'], item['product_name'], item['build_type'])
        rootfs_path = 'output/{}_{}_{}/rootfs'.format(item['chip_name'], item['product_name'], item['build_type'])
        check_code_size(base_txt, bin_txt)
        check_success &= check_path(base_txt, rootfs_path)
        check_success &= check_image(base_txt, images)

    time_to_use = time.time() - tx
    print("Duration of the current build: {}".format(datetime.timedelta(seconds=time_to_use)))
    print(Color.blue("Total time: {:.2f}S".format(time_to_use)))
    if not res_queue.empty() or success_queue.qsize() != len(build_args()) or not check_success:
        print(Color.red("Build failed!"))
        sys.exit(-1)

# 使用方法
#  -m参数在不够分配时默认都使用第一组list, -t参数也是，都用第一组参数， -j可省略
# ./build.py -ccip1 -pproduct1 -mtargets_list1 -cchip2 -pproduct2 -mtargets_list2 -j16
# ./build.py -c chip1 chip2 .. -p prod1 prod2 -m targets_list -j16
# ./build.py -c luofu emei qishan xiling -p ax3000 dmoc2 evb xgpon -m prebuild_linux,build_linux_sdk -j16
