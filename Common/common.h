#pragma once
#include <string>
#include <vector>
#include <ShlObj_core.h>
#include <CommCtrl.h>

using namespace std;

//#ifndef PROCESS_DATA
//#define PROCESS_DATA
//struct processdata {
//	string appName, appPath;
//};
//#endif

bool EvaluteToAdmin(HWND dlg = NULL);
bool DoStopAWCC(bool flag, bool kind);
void ResetDPIScale(LPWSTR cmdLine);
DWORD WINAPI CUpdateCheck(LPVOID);
bool WindowsStartSet(bool);
string GetAppVersion(bool isFile = true);
void CreateToolTip(HWND, HWND&);
void CreateToolTip(HWND, HWND&, int);
HWND SetToolTip(HWND, string);
void SetSlider(HWND, int);
void UpdateCombo(HWND ctrl, const string* items, int sel = 0, vector<int> val = {});
void UpdateCombo(HWND ctrl, const char* items[], int sel = 0, const int val[] = NULL);
void ShowNotification(NOTIFYICONDATA* niData, string title, string message);
bool UpdateTrayTip(NOTIFYICONDATA* niData, const string& tip, bool allowAdd = false);
wstring Utf8ToWide(const char* src);
string WideToUtf8(const wchar_t* src);
int LVInsertColumnUtf8(HWND hwnd, int col, const LVCOLUMNA* colA);
int LVInsertItemUtf8(HWND hwnd, const LVITEMA* itemA);
void LVSetItemTextUtf8(HWND hwnd, int row, int col, const char* text);
bool LVGetEndEditTextUtf8(LPARAM lParam, string& outText, int& outItem, LPARAM& outLParam);
void SetBitMask(WORD& val, WORD mask, bool state);
bool AddTrayIcon(NOTIFYICONDATA* iconData, bool needCheck);
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
void BlinkNumLock(int howmany);
bool WarningBox(HWND hDlg, const char* msg);
//processdata GetProcessData(DWORD proc);



