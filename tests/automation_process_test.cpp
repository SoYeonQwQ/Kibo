#include "kibo/automation_process.hpp"
#include <fstream>
#include <iostream>

int wmain(int argc,wchar_t** argv) {
    if(argc>1 && std::wstring_view(argv[1])==L"--wait") {Sleep(INFINITE);return 0;}
    wchar_t path[32768]{};GetModuleFileNameW(nullptr,path,DWORD(std::size(path)));
    const auto quote=[](const auto& p){return L"\""+std::wstring(p)+L"\"";};
    if(argc>2 && std::wstring_view(argv[1])==L"--spawn") {
        auto command=quote(path)+L" --wait";
        STARTUPINFOW startup{};startup.cb=sizeof(startup);PROCESS_INFORMATION child{};
        if(!CreateProcessW(nullptr,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&child))return 2;
        {std::ofstream out{std::filesystem::path(argv[2])};out<<GetCurrentProcessId()<<' '<<child.dwProcessId;}
        CloseHandle(child.hThread);CloseHandle(child.hProcess);Sleep(INFINITE);return 0;
    }
    const auto marker=std::filesystem::temp_directory_path()/(L"kibo automation 日服 "+std::to_wstring(GetCurrentProcessId())+L".txt");
    kibo::AutomationProcess task;DWORD error{};
    if(!task.Start(quote(path)+L" --spawn "+quote(marker.wstring()),{}, {},error))return 3;
    DWORD parent{},child{};
    for(int i=0;i<100 && !child;++i) {std::ifstream in(marker);in>>parent>>child;if(!child)Sleep(25);}
    if(!parent||!child)return 4;
    const auto root_handle=OpenProcess(SYNCHRONIZE,FALSE,parent);
    const auto child_handle=OpenProcess(SYNCHRONIZE,FALSE,child);
    task.Cancel();
    const bool stopped=root_handle&&child_handle&&WaitForSingleObject(root_handle,5000)==WAIT_OBJECT_0&&WaitForSingleObject(child_handle,5000)==WAIT_OBJECT_0;
    if(root_handle)CloseHandle(root_handle);if(child_handle)CloseHandle(child_handle);
    std::error_code ignored;std::filesystem::remove(marker,ignored);
    if(!stopped)return 5;
    if(task.Start(L"Z:\\missing-kibo-helper.exe",{}, {},error)||!error)return 6;
    std::cout<<"automation process tree cancelled\n";
    return 0;
}
