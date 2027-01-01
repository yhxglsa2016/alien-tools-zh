#include "Common.h"
#include <windowsx.h>
#include <WinInet.h>
//#include <Psapi.h>

using namespace std;

#pragma comment(lib,"Wininet.lib")
#pragma comment(lib,"Version.lib")

extern HWND mDlg;
extern HMODULE hInst;
extern bool needUpdateFeedback, isNewVersion;
extern int idc_version, idc_homepage;

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(lParam);
	switch (message)
	{
	case WM_INITDIALOG: {
		SetDlgItemText(hDlg, idc_version, ("版本: " + GetAppVersion()).c_str());
	} break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK: case IDCANCEL:
		{
			EndDialog(hDlg, LOWORD(wParam));
		} break;
		}
		break;
	case WM_NOTIFY:
		if (LOWORD(wParam) == idc_homepage) {
			switch (((LPNMHDR)lParam)->code)
			{
			case NM_CLICK:
			case NM_RETURN:
			{
				ShellExecute(NULL, "open", "https://github.com/yhxglsa2016/alien-tools-zh", NULL, NULL, SW_SHOWNORMAL);
			} break;
			} break;
		}
		break;
	default: return (INT_PTR)FALSE;
	}
	return (INT_PTR)TRUE;
}

DWORD WINAPI Blinker(LPVOID lparam) {
	int howmany = (((int)lparam) + 1) << 1;
	for (int i = 0; i < howmany; i++) {
		keybd_event(VK_CAPITAL, 0x3A, 0, 0);
		keybd_event(VK_CAPITAL, 0x3A, KEYEVENTF_KEYUP, 0);
		Sleep(300);
	}
	return 0;
}

void BlinkNumLock(int howmany) {
	CreateThread(NULL, 0, Blinker, (LPVOID)(ULONGLONG)howmany, 0, NULL);
}

bool WarningBox(HWND hDlg, const char* msg) {
	return GetKeyState(VK_SHIFT) & 0xf0 || MessageBox(hDlg, msg, "警告", MB_YESNO | MB_ICONWARNING) == IDYES;
}

bool EvaluteToAdmin(HWND dlg) {
	// Evaluation attempt...
	if (!IsUserAnAdmin()) {
		char szPath[MAX_PATH];
		GetModuleFileName(NULL, szPath, ARRAYSIZE(szPath));
		// Launch itself as admin
		SHELLEXECUTEINFO sei{ sizeof(sei), 0, NULL, "runas", szPath, NULL, NULL, SW_NORMAL };
		if (ShellExecuteEx(&sei)) {
			// Quit this instance
			if (dlg)
				SendMessage(dlg, WM_CLOSE, 0, 0);
			else
				_exit(1);
		}
		return false;
	}
	return true;
}

bool TryStopService(SC_HANDLE handle, bool kind, const char* name) {
	bool rCode = false;
	SC_HANDLE schService = OpenService(handle, name, SERVICE_START | SERVICE_STOP);
	if (schService) {
		SERVICE_STATUS  serviceStatus;
		rCode = kind ? ControlService(schService, SERVICE_CONTROL_STOP, &serviceStatus) :
			StartService(schService, 0, NULL);
		CloseServiceHandle(schService);
	}
	return rCode;
}

bool DoStopAWCC(bool flag, bool kind) {
	bool rCode = false;
	if (flag && EvaluteToAdmin()) {
		SC_HANDLE schSCManager = OpenSCManager(NULL, NULL, GENERIC_READ);
		if (schSCManager) {
			if (!(rCode = TryStopService(schSCManager, kind, "AWCCService"))) {
				if (TryStopService(schSCManager, kind, "DellClientManagementService")) {
					rCode = TryStopService(schSCManager, kind, "DellTechHub");
				}
			}
			CloseServiceHandle(schSCManager);
		}
	}
	return rCode;
}

void ResetDPIScale(LPWSTR cmdLine) {
	HKEY dpiKey;
	if (RegCreateKeyEx(HKEY_CURRENT_USER, TEXT("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Layers"),
		0, NULL, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &dpiKey, NULL) == ERROR_SUCCESS) {
		char pathBuffer[2048];
		GetModuleFileNameA(NULL, pathBuffer, 2047);
		const char setValue[] = "~ GDIDPISCALING DPIUNAWARE";
		RegSetValueEx(dpiKey, pathBuffer, 0, REG_SZ, (byte*)setValue, (DWORD)strlen(setValue));
		RegCloseKey(dpiKey);
	}
	if (wcslen(cmdLine)) {
		Sleep(_wtoi(cmdLine) * 1000);
	}
}

wstring Utf8ToWide(const char* src) {
	if (!src || !src[0]) return L"";
	int len = (int)strlen(src);
	int wlen = MultiByteToWideChar(CP_UTF8, 0, src, len, NULL, 0);
	if (wlen <= 0) return L"";
	wstring wbuf((size_t)wlen, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, src, len, &wbuf[0], wlen);
	return wbuf;
}

string WideToUtf8(const wchar_t* src) {
	if (!src || !src[0]) return "";
	int len = (int)wcslen(src);
	int ulen = WideCharToMultiByte(CP_UTF8, 0, src, len, NULL, 0, NULL, NULL);
	if (ulen <= 0) return "";
	string u8((size_t)ulen, '\0');
	WideCharToMultiByte(CP_UTF8, 0, src, len, &u8[0], ulen, NULL, NULL);
	return u8;
}

int LVInsertColumnUtf8(HWND hwnd, int col, const LVCOLUMNA* colA) {
	SendMessageW(hwnd, CCM_SETUNICODEFORMAT, TRUE, 0);
	LVCOLUMNW colW{};
	colW.mask = colA->mask;
	colW.fmt = colA->fmt;
	colW.cx = colA->cx;
	colW.iSubItem = colA->iSubItem;
	colW.iImage = colA->iImage;
	colW.iOrder = colA->iOrder;
	wstring wtext;
	if ((colA->mask & LVCF_TEXT) && colA->pszText) {
		wtext = Utf8ToWide(colA->pszText);
		colW.pszText = (LPWSTR)wtext.c_str();
		colW.cchTextMax = (int)wtext.size() + 1;
	}
	return (int)SendMessageW(hwnd, LVM_INSERTCOLUMNW, (WPARAM)col, (LPARAM)&colW);
}

int LVInsertItemUtf8(HWND hwnd, const LVITEMA* itemA) {
	LVITEMW itemW{};
	itemW.mask = itemA->mask;
	itemW.iItem = itemA->iItem;
	itemW.iSubItem = itemA->iSubItem;
	itemW.state = itemA->state;
	itemW.stateMask = itemA->stateMask;
	itemW.iImage = itemA->iImage;
	itemW.lParam = itemA->lParam;
	itemW.iIndent = itemA->iIndent;
	wstring wtext;
	if ((itemA->mask & LVIF_TEXT) && itemA->pszText && itemA->pszText != LPSTR_TEXTCALLBACKA) {
		wtext = Utf8ToWide(itemA->pszText);
		itemW.pszText = (LPWSTR)wtext.c_str();
		itemW.cchTextMax = (int)wtext.size() + 1;
	}
	return (int)SendMessageW(hwnd, LVM_INSERTITEMW, 0, (LPARAM)&itemW);
}

void LVSetItemTextUtf8(HWND hwnd, int row, int col, const char* text) {
	wstring wtext = Utf8ToWide(text);
	LVITEMW itemW{};
	itemW.iSubItem = col;
	itemW.pszText = (LPWSTR)wtext.c_str();
	SendMessageW(hwnd, LVM_SETITEMTEXTW, (WPARAM)row, (LPARAM)&itemW);
}

bool LVGetEndEditTextUtf8(LPARAM lParam, string& outText, int& outItem, LPARAM& outLParam) {
	NMHDR* hdr = (NMHDR*)lParam;
	if (hdr->code == LVN_ENDLABELEDITW) {
		NMLVDISPINFOW* sItem = (NMLVDISPINFOW*)lParam;
		if (!sItem->item.pszText) return false;
		outText = WideToUtf8(sItem->item.pszText);
		outItem = sItem->item.iItem;
		outLParam = sItem->item.lParam;
		return true;
	}
	if (hdr->code == LVN_ENDLABELEDITA) {
		NMLVDISPINFOA* sItem = (NMLVDISPINFOA*)lParam;
		if (!sItem->item.pszText) return false;
		outText = sItem->item.pszText;
		outItem = sItem->item.iItem;
		outLParam = sItem->item.lParam;
		return true;
	}
	return false;
}

static void CopyUtf8Safe(char* dst, size_t cap, const string& src) {
	if (!cap) return;
	size_t n = src.size() < cap - 1 ? src.size() : cap - 1;
	if (n < src.size()) {
		while (n > 0 && ((unsigned char)src[n] & 0xC0) == 0x80)
			n--;
	}
	memcpy(dst, src.data(), n);
	dst[n] = '\0';
}

static void Utf8ToWideTruncate(wchar_t* dst, size_t cap, const string& src) {
	if (!cap) return;
	dst[0] = L'\0';
	if (src.empty()) return;
	int wlen = MultiByteToWideChar(CP_UTF8, 0, src.c_str(), (int)src.size(), NULL, 0);
	if (wlen <= 0) return;
	wstring wbuf((size_t)wlen, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, src.c_str(), (int)src.size(), &wbuf[0], wlen);
	size_t copyLen = (size_t)wlen < cap - 1 ? (size_t)wlen : cap - 1;
	if (copyLen > 0 && copyLen < (size_t)wlen && IS_HIGH_SURROGATE(wbuf[copyLen - 1]))
		copyLen--;
	wmemcpy(dst, wbuf.data(), copyLen);
	dst[copyLen] = L'\0';
}

bool UpdateTrayTip(NOTIFYICONDATA* niData, const string& tip, bool allowAdd) {
	CopyUtf8Safe(niData->szTip, sizeof(niData->szTip), tip);
	NOTIFYICONDATAW wData{};
	wData.cbSize = sizeof(NOTIFYICONDATAW);
	wData.hWnd = niData->hWnd;
	wData.uID = niData->uID;
	wData.uFlags = niData->uFlags | NIF_TIP;
	wData.uCallbackMessage = niData->uCallbackMessage;
	wData.hIcon = niData->hIcon;
	Utf8ToWideTruncate(wData.szTip, ARRAYSIZE(wData.szTip), tip);
	if (Shell_NotifyIconW(NIM_MODIFY, &wData))
		return true;
	if (allowAdd)
		return Shell_NotifyIconW(NIM_ADD, &wData) != FALSE;
	return false;
}

void ShowNotification(NOTIFYICONDATA* niData, string title, string message) {
	CopyUtf8Safe(niData->szInfoTitle, sizeof(niData->szInfoTitle), title);
	CopyUtf8Safe(niData->szInfo, sizeof(niData->szInfo), message);
	NOTIFYICONDATAW wData{};
	wData.cbSize = sizeof(NOTIFYICONDATAW);
	wData.hWnd = niData->hWnd;
	wData.uID = niData->uID;
	wData.uFlags = (niData->uFlags & ~NIF_TIP) | NIF_INFO;
	wData.uCallbackMessage = niData->uCallbackMessage;
	wData.hIcon = niData->hIcon;
	wData.dwInfoFlags = niData->dwInfoFlags;
	Utf8ToWideTruncate(wData.szInfoTitle, ARRAYSIZE(wData.szInfoTitle), title);
	Utf8ToWideTruncate(wData.szInfo, ARRAYSIZE(wData.szInfo), message);
	if (!Shell_NotifyIconW(NIM_MODIFY, &wData)) {
		wData.uFlags |= NIF_TIP;
		Utf8ToWideTruncate(wData.szTip, ARRAYSIZE(wData.szTip), niData->szTip);
		Shell_NotifyIconW(NIM_ADD, &wData);
	}
}

static int ParseVersionParts(const string& ver, int out[4]) {
	out[0] = out[1] = out[2] = out[3] = 0;
	int idx = 0;
	size_t i = 0;
	while (i < ver.size() && idx < 4) {
		if (ver[i] >= '0' && ver[i] <= '9') {
			int val = 0;
			while (i < ver.size() && ver[i] >= '0' && ver[i] <= '9') {
				val = val * 10 + (ver[i] - '0');
				i++;
			}
			out[idx++] = val;
		} else {
			i++;
		}
	}
	return idx;
}

DWORD WINAPI CUpdateCheck(LPVOID lparam) {
	NOTIFYICONDATA* niData = (NOTIFYICONDATA*)lparam;
	HINTERNET session, req = NULL;
	char* buf = new char[255];
	DWORD byteRead;
	if (!needUpdateFeedback)
		// check connection for some seconds
		for (int delay = 0; delay < 15 && !InternetGetConnectedState(&byteRead, 0); delay++)
			Sleep(1000);
	if (InternetGetConnectedState(&byteRead, 0) && (session = InternetOpen("alien-tools-zh", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0))) {
		if (req = InternetOpenUrl(session, "https://api.github.com/repos/yhxglsa2016/alien-tools-zh/tags?per_page=1",
			NULL, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, NULL)) {
			if (InternetReadFile(req, buf, 254, &byteRead)) {
				buf[byteRead] = 0;
				string res = buf;
				size_t pos = res.find("\"name\":");
				if (pos != string::npos) {
					size_t qStart = res.find('"', pos + 7);
					size_t qEnd = qStart != string::npos ? res.find('"', qStart + 1) : string::npos;
					if (qStart != string::npos && qEnd != string::npos) {
						string rawTag = res.substr(qStart + 1, qEnd - qStart - 1);
						int remoteVer[4], localVer[4];
						bool hasRemote = ParseVersionParts(rawTag, remoteVer) > 0;
						ParseVersionParts(GetAppVersion(false), localVer);
						bool newer = false;
						if (hasRemote) {
							for (int k = 0; k < 4; k++) {
								if (remoteVer[k] != localVer[k]) {
									newer = remoteVer[k] > localVer[k];
									break;
								}
							}
						}
						if (newer) {
							// new version detected!
							ShowNotification(niData, "发现新版本！", "最新版本为 " + rawTag);
							isNewVersion = true;
						} else if (needUpdateFeedback) {
							ShowNotification(niData, "已是最新版本", "当前已是最新版本。");
						}
					}
				}
			}
			InternetCloseHandle(req);
		}
		InternetCloseHandle(session);
	}
	if (needUpdateFeedback && !req)
			ShowNotification(niData, "检查更新失败", "无法连接到 GitHub 检查更新。");
	delete[] buf;
	needUpdateFeedback = false;
	return 0;
}

bool WindowsStartSet(bool kind) {
	char szProcessName[MAX_PATH]{ 0 };
	GetModuleFileName(NULL, szProcessName, MAX_PATH);
	//processdata procName = GetProcessData(GetCurrentProcessId());// ParseFileName(szProcessName);
	string procName = string(szProcessName);
	string appPath = procName.substr(0, procName.find_last_of('\\') + 1);
	string taskName = procName.substr(appPath.length(), procName.find_last_of('.') - appPath.length());
	if (kind) {
		return ShellExecute(NULL, "runas", "powershell.exe", ("Register-ScheduledTask -TaskName \"" + taskName +
			"\" -trigger $(New-ScheduledTaskTrigger -Atlogon) -settings $(New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit 0) -action $(New-ScheduledTaskAction -Execute '"
			+ procName + "' -WorkingDirectory '" + appPath +
			"') -force -RunLevel Highest").c_str(), NULL, SW_HIDE) > (HINSTANCE)32;
	}
	else {
		return ShellExecute(NULL, "runas", "schtasks.exe", ("/delete /F /TN \"" + taskName + "\"").c_str(), NULL, SW_HIDE) > (HINSTANCE)32;
	}
}

string GetAppVersion(bool isFile) {
	string res;

	//HMODULE hInst = GetModuleHandle(NULL);
	HGLOBAL hResData = LoadResource(hInst, FindResource(hInst, MAKEINTRESOURCE(VS_VERSION_INFO), RT_VERSION));

	if (hResData) {
		LPVOID pRes = LockResource(hResData);
		UINT uLen = 0;
		DWORD MS, LS;
		VS_FIXEDFILEINFO* lpFfi = NULL;

		VerQueryValue(pRes/*Copy*/, TEXT("\\"), (LPVOID*)&lpFfi, &uLen);

		if (isFile) {
			MS = lpFfi->dwFileVersionMS;
			LS = lpFfi->dwFileVersionLS;
		}
		else {
			MS = lpFfi->dwProductVersionMS;
			LS = lpFfi->dwProductVersionLS;
		}

		res = to_string(HIWORD(MS)) + "."
			+ to_string(LOWORD(MS)) + "."
			+ to_string(HIWORD(LS)) + "."
			+ to_string(LOWORD(LS));

		FreeResource(hResData);
	}

	return res;
}

void CreateToolTip(HWND hwndParent, HWND& oldTip)
{
	// Create a tool tip.
	if (oldTip) DestroyWindow(oldTip);

	oldTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
		WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
		0, 0, 0, 0, hwndParent, NULL, hInst, NULL);
	TOOLINFOW ti{ sizeof(TOOLINFOW), TTF_SUBCLASS | TTF_TRANSPARENT, hwndParent };
	GetClientRect(hwndParent, &ti.rect);
	SendMessageW(oldTip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
}

void CreateToolTip(HWND hwndParent, HWND& oldTip, int value)
{
	// Create a tool tip and init it
	CreateToolTip(hwndParent, oldTip);
	SetSlider(oldTip, value);
}

HWND SetToolTip(HWND tt, string value) {
	if (tt) {
		TOOLINFOW ti{ sizeof(TOOLINFOW) };
		SendMessageW(tt, TTM_ENUMTOOLSW, 0, (LPARAM)&ti);
		wstring wval = Utf8ToWide(value.c_str());
		ti.lpszText = (LPWSTR)wval.c_str();
		SendMessageW(tt, TTM_SETTOOLINFOW, 0, (LPARAM)&ti);
		return ti.hwnd;
	}
	return NULL;
}

void SetSlider(HWND tt, int value) {
	HWND parent = SetToolTip(tt, to_string(value));
	if (parent) {
		SendMessage(parent, TBM_SETPOS, true, value);
	}
}

void UpdateCombo(HWND ctrl, const char* items[], int sel, const int val[]) {
	ComboBox_ResetContent(ctrl);
	for (int i = 0; items[i][0]; i++) {
		ComboBox_AddString(ctrl, items[i]);
		if (val) {
			ComboBox_SetItemData(ctrl, i, val[i]);
			if (sel == val[i])
				ComboBox_SetCurSel(ctrl, i);
		}
		else
			if (sel == i)
				ComboBox_SetCurSel(ctrl, sel);
	}
}

void UpdateCombo(HWND ctrl, const string* items, int sel, vector<int> val) {
	ComboBox_ResetContent(ctrl);
	for (int i = 0; items[i].size(); i++) {
		ComboBox_AddString(ctrl, items[i].c_str());
		if (val.size()) {
			ComboBox_SetItemData(ctrl, i, val[i]);
			if (sel == val[i])
				ComboBox_SetCurSel(ctrl, i);
		}
		else
			if (sel == i)
				ComboBox_SetCurSel(ctrl, sel);
	}
}

void SetBitMask(WORD& val, WORD mask, bool state) {
	val = (val & ~mask) | (state * mask);
}

bool AddTrayIcon(NOTIFYICONDATA* iconData, bool needCheck) {
	if (!Shell_NotifyIcon(NIM_MODIFY, iconData) && !Shell_NotifyIcon(NIM_ADD, iconData))
			return false;
	if (needCheck)
		CreateThread(NULL, 0, CUpdateCheck, iconData, 0, NULL);
	return true;
}
