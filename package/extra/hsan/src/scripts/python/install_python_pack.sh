#!/bin/bash
# install python package.
# Copyright Huawei Technologies Co., Ltd. 2023-2024. All rights reserved.

set -e

r=$(pip3 install --no-dependencies --no-index --find-links=./package.whl -r requirements.txt)
res=$(echo $r | grep Successfully)
echo $r
echo $res
if [ -n "$res" ]
then
# Successfully
str=$(pip show sh | grep Location)
path=${str: 10}
echo $path
echo "export PATH=$path:\$PATH" >> ~/.bashrc
source  ~/.bashrc

echo "PYTHONPATH=$path" >> ~/.bash_profile
echo "export PYTHONPATH"
source  ~/.bash_profile
fi
