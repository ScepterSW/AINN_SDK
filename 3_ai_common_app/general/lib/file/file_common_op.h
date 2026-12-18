#pragma once
#include <string>
#include <list>
#include <vector>

enum CopyFileErr
{
    COPY_FILE_OK = 0,
    COPY_FILE_SRC_ERR1 = -1,
    COPY_FILE_SRC_ERR2 = -2,
    COPY_FILE_SRC_ERR3 = -3,
    COPY_FILE_SRC_ERR4 = -4,
    COPY_FILE_DST_ERR1 = -5,
};

class SmartFd
{
public:
    SmartFd(int fd)
    {
        fd_ = fd;
    };
    SmartFd(FILE *fp_d)
    {
        p_d_ = fp_d;
    };
    ~SmartFd()
    {
        if(fd_ > 0)
        {
            close(fd_);
            fd_ = -1;
        }
        if(p_d_ != nullptr)
        {
            fclose(p_d_);
            p_d_ = nullptr;
        }
    };
    SmartFd &operator =(SmartFd &) = delete;
public:
    int fd_ = -1;
    FILE *p_d_ = nullptr;
};

/**
 * 
 * @details simple file copy function from src to dest
 *          note that: only suited for small file which size in kbyes
 * 
 * @param src    source file path
 * @param dest   destination file path
 * 
 * @return int CopyFileErr 0-sucess <0-failed 
 */
int my_copy_file(const char* src, const char* dest);

/**
 * @brief confirm if file exists in dirname directory or subdirectory
 * 
 * @param dirname directory will be check
 * @param obj_file_name target file name
 * @param recursion flag if traversing recursive to child directory
 * @return int <0 fail >=0 success
 */
int confirm_file_name(const char *dirname, const char *obj_file_name, int recursion=false);
int confirm_file_name(const char *filename);

/**
 * @brief confirm if directory exists in dirname
 * 
 * @param dirname directory will be check
 * @return int <0 fail >=0 success
 */
int confirm_dir_name(const char *dirname);

void get_directory_list(std::string dirname, std::list<std::string> &dir_list);
int32_t write_file(const std::string &file_path, std::vector<uint8_t> &data, bool print_dbg=false);
int32_t read_file(const std::string &file_path, std::vector<uint8_t> &data, bool print_dbg=false);

std::string get_exe_path(void);
