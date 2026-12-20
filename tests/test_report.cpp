#include "LocalReport.h"
#include <filesystem>
#include <fstream>
#include <cstdio>
#define CHECK(x) if (!(x)) { std::printf("failed line %d\n",__LINE__); return 1; }
int main(){
    namespace fs=std::filesystem;
    const auto folder=fs::temp_directory_path()/("wb-report-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    CHECK(fs::create_directory(folder))
    auto dir=folder.wstring()+L"\\";
    CHECK(!wb::localReport(dir,dir+L"empty.zip"))
    CHECK(!fs::exists(folder/"empty.zip"))
    std::ofstream(folder/"WheelBridge.log",std::ios::binary)<<"start\n";
    std::ofstream(folder/"unrelated.txt")<<"ignore";
    CHECK(wb::localReport(dir,dir+L"one.zip")==1)
    std::ofstream(folder/"ViceHook.log",std::ios::binary)<<"discard"<<std::string(2097152,'X');
    std::ofstream(folder/"WheelBridge.ini",std::ios::binary)<<"[Cabin]\nVolume=20\n";
    CHECK(wb::localReport(dir,dir+L"all.zip")==3)
    CHECK(!wb::localReport(dir,dir+L"one.zip"))
    std::ofstream(folder/"WheelBridge.ini",std::ios::binary)<<std::string(2097153,'X');
    CHECK(wb::localReport(dir,dir+L"two.zip")==2)
    if (std::getenv("WB_KEEP_TEST_ZIP")) std::puts(folder.string().c_str());
    else for(const auto* p:{"WheelBridge.log","ViceHook.log","WheelBridge.ini","unrelated.txt","one.zip","two.zip","all.zip",""})
        fs::remove(folder/p);
}
