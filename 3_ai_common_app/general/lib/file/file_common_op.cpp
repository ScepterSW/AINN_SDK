#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>

#include "misc/misc_func.h"
#include "file_common_op.h"
#include "log/device_log.h"


/**
 * 
 * @details simple file copy function from src to dest
 *          note that: only suited for small file which size in kbytes
 * 
 * @param src    source file path
 * @param dest   destination file path
 * 
 * @return int 0-sucess <0-failed
 */
int my_copy_file(const char* src, const char* dest)
{
	FILE* src_fp = NULL, *dest_fp = NULL;

    int src_file_sz = get_file_sz(src);
    if(src_file_sz <= 0)
    {
	    return COPY_FILE_SRC_ERR1; 
    }
    src_fp  = fopen(src, "r");
    if(!src_fp)
    {
	    return COPY_FILE_SRC_ERR2;
    }
    {
        int32_t cur_fd_flag = 0;
        if((cur_fd_flag=fcntl(fileno(src_fp), F_GETFD)) >= 0)
        {
            cur_fd_flag |= FD_CLOEXEC;
            fcntl(fileno(src_fp), F_SETFD, cur_fd_flag);
        }
    }

    char *buffer_p = (char *)malloc(src_file_sz);
    if(!buffer_p)
    {
        fclose(src_fp);
	    return COPY_FILE_SRC_ERR3;
    }
    int read_len = fread(buffer_p, 1, src_file_sz, src_fp);
    if(read_len != src_file_sz)
    {
        free(buffer_p);
        fclose(src_fp);
	    return COPY_FILE_SRC_ERR4;
    }
    fclose(src_fp);

	dest_fp = fopen(dest, "w+");//trunc
	if (!dest_fp)
	{
        free(buffer_p);
	    return COPY_FILE_DST_ERR1;
	}
    {
        int32_t cur_fd_flag = 0;
        if((cur_fd_flag=fcntl(fileno(dest_fp), F_GETFD)) >= 0)
        {
            cur_fd_flag |= FD_CLOEXEC;
            fcntl(fileno(dest_fp), F_SETFD, cur_fd_flag);
        }
    }
    fwrite(buffer_p, 1, read_len, dest_fp);
    fflush(dest_fp);
    fsync(fileno(dest_fp));

    //multiple sync file to flash 
    int wait_counter = 3;
    while(wait_counter-- >= 0)
    {
        fsync(fileno(dest_fp));
        usleep(10*1000);
    }
    fclose(dest_fp);
    free(buffer_p);
	return COPY_FILE_OK;
}

/* confirm if file exists in dirname directory or subdirectory */
int confirm_file_name(const char *dirname, const char *obj_file_name, int recursion)
{
    char *filename;
    DIR *dir;
    struct dirent *de;
    int ret = -1;
    char global_dir_name[512];
    char tmp_dir_name[512];

    memset(global_dir_name, 0x00, sizeof(global_dir_name));

    strcpy(global_dir_name, dirname);
    filename = global_dir_name + strlen(global_dir_name);
    *filename++ = '/';

    dir = opendir(dirname);
    if (dir == NULL)
    {
        DeviceInfoLog("Open directory %s failed:%s.\n", dirname, strerror(errno));
        return -1;
    }

    while (1)
    {
        de = readdir(dir);
        if (de == NULL)
        {
            DeviceInfoLog("Read directory failed\n");
            ret = -1;
            break;
        }

        if (de->d_name[0] == '.') /* current directory and parent directory */
        {
            continue;
        }

        DeviceInfoLog("Get directory name:%s\n", de->d_name);
        std::string target_file_name = std::string(obj_file_name);
        std::string cur_file_name = std::string(de->d_name);
        //if ((strncmp(obj_file_name, de->d_name, strlen(obj_file_name)) == 0) && (de->d_type == DT_REG))
        if ((cur_file_name == target_file_name) && (de->d_type == DT_REG))
        {
            strcpy(filename, de->d_name);
            ret = 0;
            DeviceInfoLog("File name is %s\n", global_dir_name);
            break;
        }
        else if (de->d_type == DT_DIR && recursion)
        {
            strcpy(filename, de->d_name);
            memset(tmp_dir_name, 0x00, sizeof(tmp_dir_name));
            strncpy(tmp_dir_name, global_dir_name, sizeof(tmp_dir_name));
            tmp_dir_name[511] = '\0';
            ret = confirm_file_name(tmp_dir_name, obj_file_name, recursion);
            if (ret == 0)
            {
                break;
            }
        }
    }

    closedir(dir);

    return ret;
}

int confirm_file_name(const char *filename)
{
    struct stat buf;
    if (stat(filename, &buf) != 0x00)
    {
        return(-1);
    }
    return(buf.st_size);
}

int confirm_dir_name(const char *dirname)
{
    DIR *dir;
    DeviceInfoLog("Checked directory is %s \n", dirname);
    dir = opendir(dirname);
    if (dir == NULL)
    {
        DeviceInfoLog("Open directory %s failed:%s.\n", dirname, strerror(errno));
        return -1;
    }
    closedir(dir);
    return 0;
}

void get_directory_list(std::string dirname, std::list<std::string> &dir_list)
{
    DIR *dir;
    struct dirent *de;

    dir_list.clear();
    DeviceInfoLog("Open parent directory %s \n", dirname.c_str());
    dir = opendir(dirname.c_str());
    if (dir == NULL)
    {
        DeviceInfoLog("Open directory %s failed:%s \n", dirname.c_str(), strerror(errno));
        return;
    }

    int32_t max_directory_cnt = 500;
    while (max_directory_cnt-- >= 0)
    {
        de = readdir(dir);
        if (de == NULL)
        {
            // DeviceInfoLog("Reading next directory failed:%s, break\n", strerror(errno));
            break;
        }

        if (de->d_name[0] == '.') /* current directory or parent directory*/
        {
            continue;
        }

        std::string cur_file_name = std::string(de->d_name);
        if ((de->d_type == DT_DIR) || (de->d_type == DT_LNK))
        {
            DeviceInfoLog("Get child file name: %s\n", de->d_name);
            dir_list.push_back(std::move(cur_file_name));
        }
    }
    closedir(dir);
}

int32_t write_file(const std::string &file_path, std::vector<uint8_t> &data, bool print_dbg)
{
    if(data.size() <= 0)
    {
        if(print_dbg) DeviceWarnLog("Input data length:%lu is error\n", data.size());
        return RET_ERROR;
    }
    FILE* fp = fopen(file_path.c_str(), "wb");
    if (!fp)
    {
        if(print_dbg) DeviceWarnLog("Open file:%s failed\n", file_path.c_str());
        return RET_ERROR;
    }
    if(print_dbg) DeviceWarnLog("Write common file:%s\n", file_path.c_str());
    int32_t total_bytes = data.size();
    int32_t write_bytes = 0;
    while (write_bytes < total_bytes)
    {
        int32_t expect_bytes = total_bytes - write_bytes;
        int32_t count = fwrite(data.data()+write_bytes, 1, expect_bytes, fp);
        if (count <= 0)
            break;
        write_bytes += count;
    }
    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);

    return RET_OK;
}

int32_t read_file(const std::string &file_path, std::vector<uint8_t> &data, bool print_dbg)
{
    FILE* fp = fopen(file_path.c_str(), "rb");
    if (!fp)
    {
        if(print_dbg) DeviceWarnLog("Open file:%s failed\n", file_path.c_str());
        return RET_ERROR;
    }

    if(print_dbg) DeviceWarnLog("Read common file:%s\n", file_path.c_str());
    struct stat st;
    stat(file_path.c_str(), &st);
    data.assign(st.st_size, 0);
    fread(data.data(), 1, st.st_size, fp);
    fclose(fp);
    return RET_OK;
}

std::string get_exe_path(void) 
{
    char exe_path[PATH_MAX] = {0};
    char* dir_path = NULL;

    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (len == -1) 
    {
        DeviceWarnLog("Readlink failed");
        return NULL;
    }
    exe_path[len] = '\0';

    char* last_slash = strrchr(exe_path, '/');
    if (last_slash != NULL) 
    {
        *last_slash = '\0';
        dir_path = strdup(exe_path);
    }
    DeviceWarnLog("The full path of the program is: %s\n", dir_path);
    return std::string(dir_path);
}