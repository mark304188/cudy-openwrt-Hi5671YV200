#!/bin/bash
# Copyright (c) CompanyNameMagicTag 2023-2023. All rights reserved.
set -e

function show_help()
{
    echo ""
    echo "Usage:"
    echo "  ./rename_toolchain.sh toolchain_path prefix_name"
    echo "  toolchain_path is the path of toolchain executable file"
    echo "  prefix_name is the alias to be renamed"
    echo ""
}

function show_current_configuration()
{
    echo ""
    echo "All parameters in script as follow"
    echo "  toolchain_path              :${toolchain_path}"
    echo "  prefix_name                 :${prefix_name}"
    echo ""
}

function proc_rename_args()
{
    if [[ ($# -gt 2) || ($# -le 1) ]] ; then
        show_help
        exit 0
    fi

    toolchain_path=$1
    prefix_name=${2}-

    if [[ ! -d "${toolchain_path}" ]]  ; then
        echo "The toolchain directory does not exist."
        exit 0
    fi

    show_current_configuration
}


function ln_command_to_rename()
{
    local old_filename=$1
    local old_prefix_list=(${old_filename//-/ })
    local old_prefix=${old_prefix_list[0]}-${old_prefix_list[1]}-${old_prefix_list[2]}-
    local new_filename="$(echo ${old_filename} | sed "s/${old_prefix}/${prefix_name}/")"

    if [[ -f "${new_filename}" ]] ; then
       rm ${new_filename}
    fi

    ln -s ${old_filename} ${new_filename}
}

function rename_toolchain()
{
    echo "Rename toolchain command start..."

    cd ${toolchain_path}

    local files=$(ls $toolchain_path)
    for filename in ${files}
    do
        ln_command_to_rename ${filename}
    done

    cd -

    echo "Rename toolchain command end..."
}

proc_rename_args $@

rename_toolchain
