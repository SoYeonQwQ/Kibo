#pragma once
#include <windows.h>
#include <filesystem>
#include <string>
#include <utility>

namespace kibo {
// A helper owns its descendants, including Python or shell launchers.
class AutomationProcess {
    HANDLE process_{}, job_{};
public:
    AutomationProcess() = default;
    AutomationProcess(const AutomationProcess&) = delete;
    AutomationProcess& operator=(const AutomationProcess&) = delete;
    ~AutomationProcess() { Cancel(); }
    void Cancel() noexcept {
        if(job_) { TerminateJobObject(job_,1); CloseHandle(std::exchange(job_,nullptr)); }
        if(process_) CloseHandle(std::exchange(process_,nullptr));
    }
    bool Exited() const noexcept { return process_ && WaitForSingleObject(process_,0)==WAIT_OBJECT_0; }
    bool Start(std::wstring command,const std::filesystem::path& directory,
        const std::filesystem::path& log,DWORD& error) {
        Cancel();
        job_=CreateJobObjectW(nullptr,nullptr);
        if(!job_) {error=GetLastError();return false;}
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if(!SetInformationJobObject(job_,JobObjectExtendedLimitInformation,&limits,sizeof(limits))) {
            error=GetLastError();Cancel();return false;
        }
        SECURITY_ATTRIBUTES attributes{sizeof(attributes),nullptr,TRUE};
        const auto output=log.empty()?INVALID_HANDLE_VALUE:CreateFileW(log.c_str(),GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,&attributes,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        STARTUPINFOW startup{};startup.cb=sizeof(startup);
        HANDLE input=INVALID_HANDLE_VALUE;
        if(output!=INVALID_HANDLE_VALUE) {
            input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&attributes,OPEN_EXISTING,0,nullptr);
            startup.dwFlags=STARTF_USESTDHANDLES;startup.hStdInput=input;
            startup.hStdOutput=output;startup.hStdError=output;
        }
        PROCESS_INFORMATION child{};
        const bool created=CreateProcessW(nullptr,command.data(),nullptr,nullptr,
            output!=INVALID_HANDLE_VALUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,nullptr,
            directory.empty()?nullptr:directory.c_str(),&startup,&child)!=FALSE;
        error=created?0:GetLastError();
        if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
        if(output!=INVALID_HANDLE_VALUE)CloseHandle(output);
        if(!created) {Cancel();return false;}
        process_=child.hProcess;
        if(!AssignProcessToJobObject(job_,process_) || ResumeThread(child.hThread)==DWORD(-1)) {
            error=GetLastError();TerminateProcess(process_,1);CloseHandle(child.hThread);Cancel();return false;
        }
        CloseHandle(child.hThread);return true;
    }
};
}
