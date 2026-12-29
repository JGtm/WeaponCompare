// A pad the test can press: loaded under the name xinput1_4.dll before the plugin.
#include <windows.h>
extern "C" __declspec(dllexport) volatile LONG g_buttons = 0;
extern "C" __declspec(dllexport) volatile LONG g_slot = 0;  // the pad with these buttons; those before it are there too, untouched
extern "C" __declspec(dllexport) DWORD WINAPI XInputGetState(DWORD slot, BYTE* s) { if (slot > (DWORD)g_slot) return 1167; memset(s, 0, 16); if (slot == (DWORD)g_slot) *(WORD*)(s + 4) = (WORD)g_buttons; return 0; }
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
