/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: upg_onetrack_pkger
 * Author: hsan
 * Create: 2024-03
 * History: 2024-03
 */

#include "hi_tools_util.h"

#define SECHEAD 0x30001
#define ATF     0x30002
#define TEE     0x30003
#define UIMAGE  0x30004
#define DTB     0x30005
#define DTBO    0x30006
#define BASIC   0x30007
#define OVERLAY 0x30008
#define CFG     0x30009
#define FWK     0x30010

#define CHIP_VERSION_PARA 1
#define FILE_NAME_PARA    2

typedef struct hi_pkg_file_list_st {
    hi_uint32                  ui_file_type;
    hi_uint32                  ui_file_len;
    const hi_char8             *pc_file_name;
    const hi_char8             *chip_version;
    struct hi_pkg_file_list_st *pst_next;
} HI_PKG_SUBFILE_LIST;

static HI_PKG_SUBFILE_LIST *g_pst_file_list = NULL;

static hi_void hi_tools_pkger_all_file_destroy(hi_void)
{
    HI_PKG_SUBFILE_LIST *pst_sub;
    HI_PKG_SUBFILE_LIST *pst_next = NULL;

    pst_sub = g_pst_file_list;
    g_pst_file_list = NULL;

    while (pst_sub != NULL) {
        pst_next = pst_sub->pst_next;
        if (pst_sub->pc_file_name != NULL) {
            free((hi_void *)pst_sub->pc_file_name);
        }
        if (pst_sub->chip_version != NULL) {
            free((hi_void *)pst_sub->chip_version);
        }
        free((hi_void *)pst_sub);

        pst_sub = pst_next;
    }
}

/* add subfile to file list */
static hi_int32 hi_tools_pkger_subfile_add(hi_uint32 pc_file_type, const hi_char8 *chip_version, const hi_char8 *pc_file_name)
{
    hi_int32 i_file_len;
    FILE *pf_src = NULL;
    HI_PKG_SUBFILE_LIST **ppst_iter;
    HI_PKG_SUBFILE_LIST *pst_new = NULL;

    if ((chip_version == NULL) || (pc_file_name == NULL)) {
        return -1;
    }
    printf("add file : %x %s %s\n", pc_file_type, chip_version, pc_file_name);

    pf_src = fopen(pc_file_name, "rb");
    if (pf_src == NULL) {
        return -1;
    }
    fseek(pf_src, 0, SEEK_END);
    i_file_len = ftell(pf_src);
    fclose(pf_src);
    if (i_file_len <= 0) {
        return -1;
    }

    pst_new = (HI_PKG_SUBFILE_LIST *)malloc(sizeof(HI_PKG_SUBFILE_LIST));
    if (pst_new == NULL) {
        return -1;
    }
    memset((hi_void *)pst_new, 0, sizeof(HI_PKG_SUBFILE_LIST));

    pst_new->pc_file_name = strdup(pc_file_name);
    if (pst_new->pc_file_name == NULL) {
        free((hi_void *)pst_new);
        return -1;
    }
    pst_new->ui_file_type = pc_file_type;
    pst_new->chip_version = strdup(chip_version);
    pst_new->ui_file_len  = (hi_uint32)i_file_len;

    ppst_iter = &g_pst_file_list;

    /* check if image exists already */
    while ((*ppst_iter) != NULL) {
        if (strcmp(pst_new->chip_version, (*ppst_iter)->chip_version) == 0 &&
            pst_new->ui_file_type == (*ppst_iter)->ui_file_type) {
            pst_new->pst_next = (*ppst_iter)->pst_next;
            /* release old one */
            free((hi_void *)((*ppst_iter)->pc_file_name));
            free((hi_void *)((*ppst_iter)->chip_version));
            free((hi_void *)(*ppst_iter));
            /* cover by new one */
            (*ppst_iter) = pst_new;
            return 0;
        }
        ppst_iter = &((*ppst_iter)->pst_next);
    }
    /* not exist add new one */
    (*ppst_iter) = pst_new;

    return 0;
}

/* generate onetrack subfile header */
static hi_void hi_tools_pkger_header_generate(hi_uchar8 *puc_buf)
{
    hi_int32 ui_value = 0;
    hi_int32 ui_package_length = 0;
    HI_PKG_SUBFILE_LIST *pst_add_file = NULL;
    HI_UPG_SUB_LAYER_ST *pst_sub_layer = NULL;
    HI_UPG_SUBFILE_HADER_ST *pst_sub_header = NULL;

    memset((hi_void *)puc_buf, 0, sizeof(HI_UPG_SUBFILE_HADER_ST));
    pst_sub_header = (HI_UPG_SUBFILE_HADER_ST *)puc_buf;

    pst_add_file = g_pst_file_list;

    while (pst_add_file != NULL) {
        ui_value++;
        pst_add_file = pst_add_file->pst_next;
    }

    HOST_INT_TO_NETWORK(ui_value, pst_sub_header->auc_sub_pkg_num);

    pst_sub_layer = (HI_UPG_SUB_LAYER_ST *)pst_sub_header->ast_sub_layout;
    pst_add_file = g_pst_file_list;
    ui_value = sizeof(HI_UPG_SUBFILE_HADER_ST);

    while (pst_add_file != NULL) {
        // FileType
        HOST_INT_TO_NETWORK(pst_add_file->ui_file_type, pst_sub_layer->auc_sub_file_type);

        /* Chip Version */
        memcpy((hi_void *)(pst_sub_layer->auc_sub_chip_version), pst_add_file->chip_version, strlen(pst_add_file->chip_version));

        /* File Name */
        memcpy((hi_void *)(pst_sub_layer->auc_sub_file_name), pst_add_file->pc_file_name, strlen(pst_add_file->pc_file_name));

        /* FileOffset */
        HOST_INT_TO_NETWORK(ui_value, pst_sub_layer->auc_sub_file_offset);

        /* Increase file offset */
        ui_value += pst_add_file->ui_file_len;
        ui_package_length += pst_add_file->ui_file_len;

        /* FileLen */
        HOST_INT_TO_NETWORK(pst_add_file->ui_file_len, pst_sub_layer->auc_sub_file_len);

        /* Loop to the next layer */
        pst_add_file = pst_add_file->pst_next;
        pst_sub_layer += 1;
    }

    /* package total length */
    ui_package_length += sizeof(HI_UPG_SUBFILE_HADER_ST);
    HOST_INT_TO_NETWORK(ui_package_length, pst_sub_header->auc_sub_pkg_len);
}

/* generate onetrack subfile */
static hi_int32 hi_tools_pkger_pkgfile_generate(const hi_char8 *pc_file_name)
{
    hi_int32 i_file_len;
    FILE *pf_dst = NULL;
    hi_uchar8 *puc_sub_file = NULL;
    HI_PKG_SUBFILE_LIST *pst_add_file = NULL;
    hi_uchar8 auc_file_header[sizeof(HI_UPG_SUBFILE_HADER_ST)];

    pf_dst = fopen(pc_file_name, "wb");
    if (pf_dst == NULL) {
        return -1;
    }
    /* write header */
    hi_tools_pkger_header_generate(auc_file_header);
    fwrite((hi_void *)auc_file_header, sizeof(HI_UPG_SUBFILE_HADER_ST), 1, pf_dst);

    /* write subfile */
    pst_add_file = g_pst_file_list;
    while (pst_add_file != NULL) {
        /* get file */
        if (hi_tools_util_get_file_to_buffer(pst_add_file->pc_file_name, &puc_sub_file, (hi_uint32 *)(&i_file_len)) != 0) {
            fclose(pf_dst);
            return -1;
        }

        fwrite((hi_void *)puc_sub_file, i_file_len, 1, pf_dst);
        free((hi_void *)puc_sub_file);
        pst_add_file = pst_add_file->pst_next;
    }
    fclose(pf_dst);

    return 0;
}

static hi_uint32 hi_tools_pkger_get_file_type(hi_char8 *pc_file_type)
{
    hi_uint32 ui_subfile_type;
    if (strcmp(pc_file_type, "secHead") == 0) {
        ui_subfile_type = SECHEAD;
    } else if (strcmp(pc_file_type, "atf") == 0) {
        ui_subfile_type = ATF;
    } else if (strcmp(pc_file_type, "tee") == 0) {
        ui_subfile_type = TEE;
    } else if (strcmp(pc_file_type, "uImg") == 0) {
        ui_subfile_type = UIMAGE;
    } else if (strcmp(pc_file_type, "dtb") == 0) {
        ui_subfile_type = DTB;
    } else if (strcmp(pc_file_type, "dtbo") == 0) {
        ui_subfile_type = DTBO;
    } else if (strcmp(pc_file_type, "basic") == 0) {
        ui_subfile_type = BASIC;
    } else if (strcmp(pc_file_type, "overlay") == 0) {
        ui_subfile_type = OVERLAY;
    } else if (strcmp(pc_file_type, "cfg") == 0) {
        ui_subfile_type = CFG;
    } else if (strcmp(pc_file_type, "fwk") == 0) {
        ui_subfile_type = FWK;
    } else {
        printf("unsupport file type\n");
        ui_subfile_type = 0;
    }
    return ui_subfile_type;
}

hi_int32 main(hi_int32 argc, hi_char8 *argv[])
{
    hi_int32 i_opt;
    hi_char8 *pc_dst_file_name = NULL;
    hi_uint32 ui_subfile_type;

    static struct option long_options[] = {
        {"inputfile",  required_argument, 0, 'i'},
        {"outputfile", required_argument, 0, 'o'},
        {"pkgfile",    required_argument, 0, 't'},
    };

    while (1) {
        hi_int32 i_option_index = 0;
        i_opt = getopt_long(argc, argv, "sk:o:t:i", long_options, &i_option_index);
        if (i_opt == -1) {
            break;
        }

        switch (i_opt) {
            case 't':
                break;

            case 'i':
                ui_subfile_type = hi_tools_pkger_get_file_type(argv[optind]);
                if (ui_subfile_type == 0) {
                    printf("invalid subfile_type\n");
                    return -1;
                }
                if (hi_tools_pkger_subfile_add(ui_subfile_type, argv[optind + CHIP_VERSION_PARA],
                    argv[optind + FILE_NAME_PARA]) != 0) {
                    fprintf(stderr, "Add file %s with version %s failed!\n",
                            argv[optind + FILE_NAME_PARA], argv[optind + CHIP_VERSION_PARA]);
                    hi_tools_pkger_all_file_destroy();
                    return -1;
                }
                break;

            case 'o':
                pc_dst_file_name = optarg;
                break;

            default:
                printf("invalid param\n");
                break;
        }
    }

    if (hi_tools_pkger_pkgfile_generate(pc_dst_file_name) != 0) {
        fprintf(stderr, "Generating file %s failed!\n", pc_dst_file_name);
        hi_tools_pkger_all_file_destroy();
        return -1;
    }

    printf("pc_dst_file_name %s\n", pc_dst_file_name);
    hi_tools_pkger_all_file_destroy();

    return 0;
}
