#include "surfxr/localization.hpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace surfxr::i18n {
namespace {
namespace fs=std::filesystem;
fs::path config_root() {
    if(const char* value=std::getenv("XDG_CONFIG_HOME");value&&fs::path(value).is_absolute())return value;
    if(const char* value=std::getenv("HOME"))return fs::path(value)/".config";
    return {};
}
std::string read_bounded(const fs::path& path,std::size_t limit,bool tail=false) {
    std::ifstream input(path,std::ios::binary);
    if(!input)return {};
    input.seekg(0,std::ios::end);const auto length=input.tellg();
    if(length<0||(!tail&&length>static_cast<std::streamoff>(limit)))return {};
    const auto count=std::min(static_cast<std::size_t>(length),limit);
    input.seekg(tail?length-static_cast<std::streamoff>(count):std::streampos(0));
    std::string text(count,'\0');input.read(text.data(),count);return input?text:std::string{};
}
struct Cache {std::mutex mutex;std::chrono::steady_clock::time_point next{};std::string selection="zh-CN";Language language=Language::Chinese;};
Cache cache;
void refresh() {
    const auto now=std::chrono::steady_clock::now();if(now<cache.next)return;
    cache.next=now+std::chrono::seconds(1);
    auto selection=read_bounded(config_root()/"surfxr-client/ui-language",32);
    while(!selection.empty()&&(selection.back()=='\n'||selection.back()=='\r'))selection.pop_back();
    cache.selection=selection=="en"?"en":"zh-CN";
    cache.language=language_from_locale(cache.selection);
}
}
Language system_language(){std::lock_guard<std::mutex> lock(cache.mutex);refresh();return cache.language;}
std::string language_selection(){std::lock_guard<std::mutex> lock(cache.mutex);refresh();return cache.selection;}
void select_language(std::string_view selection) {
    if(selection!="en"&&selection!="zh-CN")throw std::invalid_argument("invalid_ui_language");
    const auto root=config_root();if(root.empty())throw std::runtime_error("ui_config_directory_unavailable");
    std::lock_guard<std::mutex> lock(cache.mutex);
    const auto path=root/"surfxr-client/ui-language";
    fs::create_directories(path.parent_path());
    const auto temporary=path.string()+".tmp";
    {std::ofstream output(temporary,std::ios::trunc);output<<selection<<'\n';output.close();if(!output)throw std::runtime_error("ui_language_save_failed");}
    // This is a UI preference, separate from connection settings and IPC.
    std::error_code error;
#ifdef _WIN32
    if(!MoveFileExW(fs::path(temporary).c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        error=std::error_code(GetLastError(),std::system_category());
#else
    fs::rename(temporary,path,error);
#endif
    if(error){fs::remove(temporary);throw std::runtime_error("ui_language_save_failed");}
    cache.next={};refresh();
}
}
