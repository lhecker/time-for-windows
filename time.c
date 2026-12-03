#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#include <stdio.h>

#define IF_FALSE_EXIT(expr) \
    do {                    \
        if (!(expr)) {      \
            exit_code = 1;  \
            goto exit;      \
        }                   \
    } while (0)

static char* append_str(char* p, const char* s)
{
    while (*s) {
        *p++ = *s++;
    }
    return p;
}

static char* append_line(char* p, const char* label, ULONGLONG ticks)
{
    ULONGLONG whole, frac;
    const char* suffix;
    int suffix_len;

    if (ticks < 10000ULL) {
        // < 1ms => show as us
        whole = ticks / 10;
        frac = 0;
        suffix = "µs";
        suffix_len = 2;
    } else if (ticks < 10000000ULL) {
        // < 1s => show as ms
        ULONGLONG us = ticks / 10;
        whole = us / 1000;
        frac = us % 1000;
        suffix = "ms";
        suffix_len = 2;
    } else {
        // >= 1s => show as s
        ULONGLONG ms = ticks / 10000;
        whole = ms / 1000;
        frac = ms % 1000;
        suffix = "s";
        suffix_len = 1;
    }

    int val_width = 9 - suffix_len;
    if (val_width < 0) {
        val_width = 0;
    }

    p += sprintf(p, "%s%*llu.%03llu%s\r\n", label, val_width, whole, frac, suffix);
    return p;
}

void mainCRTStartup()
{
    DWORD exit_code = 0;
    LPWSTR cmd = GetCommandLineW();

    // Skip the first argument (our own executable name).
    if (*cmd == L'"') {
        cmd++;
        while (*cmd && *cmd != L'"') {
            cmd++;
        }
        if (*cmd == L'"') {
            cmd++;
        }
    } else {
        while (*cmd && *cmd != L' ' && *cmd != L'\t') {
            cmd++;
        }
    }

    // Skip whitespace between first arg and the rest.
    while (*cmd == L' ' || *cmd == L'\t') {
        cmd++;
    }

    HANDLE job = CreateJobObjectW(NULL, NULL);
    IF_FALSE_EXIT(job);

    // Prevent the child (and its descendants) from breaking out of the job.
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli = {0};
    jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    IF_FALSE_EXIT(SetInformationJobObject(job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli)));

    _Alignas(16) char attr_buf[64];
    LPPROC_THREAD_ATTRIBUTE_LIST attr_list = (LPPROC_THREAD_ATTRIBUTE_LIST)attr_buf;
    SIZE_T attr_size = sizeof(attr_buf);
    IF_FALSE_EXIT(InitializeProcThreadAttributeList(attr_list, 1, 0, &attr_size));
    IF_FALSE_EXIT(UpdateProcThreadAttribute(attr_list, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, &job, sizeof(job), NULL, NULL));

    STARTUPINFOEXW si = {.StartupInfo.cb = sizeof(si), .lpAttributeList = attr_list};
    PROCESS_INFORMATION pi = {0};

    IF_FALSE_EXIT(CreateProcessW(NULL, cmd, NULL, NULL, TRUE, EXTENDED_STARTUPINFO_PRESENT, NULL, NULL, &si.StartupInfo, &pi));
    DeleteProcThreadAttributeList(attr_list);

    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &exit_code);

    FILETIME creation, exit_ft, kernel, user;
    IF_FALSE_EXIT(GetProcessTimes(pi.hProcess, &creation, &exit_ft, &kernel, &user));

    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION ai;
    IF_FALSE_EXIT(QueryInformationJobObject(job, JobObjectBasicAccountingInformation, &ai, sizeof(ai), NULL));

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(job);

    ULONGLONG kernel_ticks = ai.TotalKernelTime.QuadPart;
    ULONGLONG user_ticks = ai.TotalUserTime.QuadPart;
    ULONGLONG wall_ticks = ((ULONGLONG)exit_ft.dwHighDateTime << 32 | exit_ft.dwLowDateTime) -
                           ((ULONGLONG)creation.dwHighDateTime << 32 | creation.dwLowDateTime);

    // ------------------------
    // Executed in    123.456ms
    //    usr time    123.456ms
    //    sys time    123.456ms
    char buf[256];
    char* p = buf;
    p = append_str(p, "\r\n------------------------\r\n");
    p = append_line(p, "Executed in", wall_ticks);
    p = append_line(p, "   usr time", user_ticks);
    p = append_line(p, "   sys time", kernel_ticks);
    DWORD buf_len = (DWORD)(p - buf);

    UINT prev_cp = GetConsoleOutputCP();
    if (prev_cp != CP_UTF8) {
        SetConsoleOutputCP(CP_UTF8);
    }

    DWORD written;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), buf, buf_len, &written, NULL);

    if (prev_cp != CP_UTF8) {
        SetConsoleOutputCP(prev_cp);
    }

exit:
    TerminateProcess(GetCurrentProcess(), exit_code);
}
