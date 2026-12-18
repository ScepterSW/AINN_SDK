#pragma once
namespace Json {
class JsonBeautyFormat
{
public:
    JsonBeautyFormat(std::string json);
    ~JsonBeautyFormat();
    std::string beautify_print(void);
private:
    void *p_object;
};
}