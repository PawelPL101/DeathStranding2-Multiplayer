#include <windows.h>
#include <winhttp.h>
#include <stdio.h>

int main(void) {
    BOOL ok = WinHttpCheckPlatform();
    HINTERNET s = WinHttpOpen(L"ds2coop-test", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    wchar_t path[MAX_PATH] = L"?";
    GetModuleFileNameW(GetModuleHandleW(L"winhttp.dll"), path, MAX_PATH);
    printf("WinHttpCheckPlatform=%d WinHttpOpen=%s winhttp module=%ls\n", ok, s ? "ok" : "FAILED", path);
    if (s) WinHttpCloseHandle(s);
    Sleep(1500);
    return (ok && s) ? 0 : 1;
}
