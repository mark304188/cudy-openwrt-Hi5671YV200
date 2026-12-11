#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <sys/stat.h> 
#include <dirent.h>
#include <unistd.h>

#define   HI_SRC_SCRIPT_DEF_PATH   "script/rootfs/home/cli"
#define   HI_DST_SCRIPT_DEF_PATH   "build/rootfs/home/cli"
#define   HI_CMD_LEN   640
#define   HI_PATH_LEN  512

static char g_c_cmd[HI_CMD_LEN] = {0};

void hi_cli_trans_file( char *puc_src_path, char *puc_dst_path )
{
    FILE *pf_src,*pf_dst=NULL;
    unsigned int ui_file_len=0;
    unsigned char *puc_buf=NULL;
    unsigned int ui_loop=0;
    
    pf_src=fopen(puc_src_path,"r");
    if(NULL==pf_src)
    {
        printf("open file %s fail! line:%d\n",puc_src_path,__LINE__);
        return;
    }
    pf_dst=fopen(puc_dst_path,"w+");
    if(NULL==pf_dst)
    {
        printf("open file %s fail! line:%d\n",puc_dst_path,__LINE__);
        fclose(pf_src);
        return;
    }

    /*计算文件的长度*/
    fseek(pf_src, 0, SEEK_END);
    ui_file_len= ftell(pf_src);

    /*重新指向文件开始*/
    rewind(pf_src); 

    puc_buf = (unsigned char*)malloc(sizeof(unsigned char)*ui_file_len);
    if(NULL==puc_buf)
    {
        printf("malloc memory fail!!!%s:%d\n",__func__,__LINE__);
        fclose(pf_dst);
        fclose(pf_src);
        return;
    }

    memset(puc_buf,0,sizeof(unsigned char)*ui_file_len);
    
    /*读取文件*/
    fread(puc_buf, sizeof(unsigned char),ui_file_len,pf_src);

    /*处理数据:计算校验和以及加密*/
    for(ui_loop=0;ui_loop<ui_file_len;ui_loop++)
    {
        puc_buf[ui_loop]^=(unsigned char)0xA5;
    }

    fseek(pf_dst, 0, SEEK_SET);
    
    /*写入数据内容*/
    fwrite(puc_buf,ui_file_len,sizeof(char),pf_dst);

    free(puc_buf);
    fclose(pf_dst);
    fclose(pf_src);
}

void hi_cli_trans( char *puc_src_path, char *puc_dst_path )
{
    unsigned short    us_srclen  = 0;
    unsigned short    us_dstlen  = 0;
    char      *puc_pos    = NULL;    
    char tmp_path[HI_PATH_LEN] = {0};
    DIR           *pst_dir    = NULL;
    struct dirent *pst_dirent = NULL; 
    struct stat    st_stat;

    // 打开源目录
    pst_dir = opendir(puc_src_path);
    if ( NULL == pst_dir )
    {
        printf("error source path[%s]\n",puc_src_path);
        return;
    }
	
	// 判断目的目录是否存在，不存在创建
	if (-1 == access(puc_dst_path, 0))
	{
		// 创建匹配目标目录
		snprintf(g_c_cmd, HI_CMD_LEN, "mkdir -p %s",puc_dst_path);
		system(g_c_cmd);
	}
    
    while((pst_dirent = readdir(pst_dir)))
    {
        // 排除隐藏文件或目录
        if ( 0 == strncmp(pst_dirent->d_name,".",1 ) )
        {
            continue;
        }
        // 记录之前路径长度
        us_srclen = strlen(puc_src_path);
        us_dstlen = strlen(puc_dst_path);
        
		// 调整输入/输出目录
        snprintf(tmp_path, HI_PATH_LEN, "%s/%s", puc_src_path, pst_dirent->d_name);
        strncpy(puc_src_path, tmp_path, HI_PATH_LEN);
        snprintf(tmp_path, HI_PATH_LEN, "%s/%s", puc_dst_path, pst_dirent->d_name);
        strncpy(puc_dst_path, tmp_path, HI_PATH_LEN);
        // 获取文件属性
        if (stat(puc_src_path,&st_stat) < 0)
        {
            return;
        }
        // 如果为目录递归处理; 如果为文件,直接转换文件格式
        if(S_ISDIR(st_stat.st_mode))
        {
            hi_cli_trans( puc_src_path, puc_dst_path );
        }
        else
        {
            // 如果为文件进行转码操作
            hi_cli_trans_file(puc_src_path,puc_dst_path);
        }
        // 恢复之前路径
        puc_pos  = puc_src_path + us_srclen;
        *puc_pos = 0;
        puc_pos  = puc_dst_path + us_dstlen;
        *puc_pos = 0;
    }
    // 关闭目录
    closedir(pst_dir);
    return;
}

int main(int argc, char* argv[])
{
    char  uc_src[HI_PATH_LEN]={0};
    char  uc_dst[HI_PATH_LEN]={0};
    
    if ( ( 1 != argc  ) && ( 3 != argc ) )
    {
        printf("usage: ./hi_tools_cli [src_path dst_path]\n");
        return 0;
    }

    if ( 3 == argc )
    {
        snprintf(uc_src, HI_PATH_LEN, "%s", argv[1]);
        snprintf(uc_dst, HI_PATH_LEN, "%s", argv[2]);
    }
    
    printf("\ninstall command script...source path[%s] dst path[%s]\n",uc_src,uc_dst);
    // 强行删除之前目标目录
    snprintf(g_c_cmd, HI_CMD_LEN, "rm -rf %s",uc_dst);
    system(g_c_cmd);

    // 转换目标脚本
    hi_cli_trans( uc_src, uc_dst );
    return 0;
}