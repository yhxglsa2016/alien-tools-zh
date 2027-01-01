#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifdef _DEBUG
#define NOACPILIGHTS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "LFXUtil.h"
#include "AlienRGB_SDK.h"
#include "Consts.h"

namespace
{
	LFXUtil::LFXUtilC lfxUtil;
}

using namespace std;

static AlienRGB_SDK::Mappings afx_map;
bool have_high = false;
byte globalBright = 255;
byte sleepy = 5, longer = 5;
int devType = -1;

unsigned GetZoneCode(ARG name) {
	if (devType)
		return name.num | 0x10000;
	else
	{
		for (int i = 0; i < ARRAYSIZE(zonecodes); i++)
			if (name.str == zonecodes[i].name)
				return zonecodes[i].code;
		return LFX_ALL;
	}
}

void printUsage()
{
	printf("用法: alienrgb-cli [命令=选项,选项,选项] ... [loop]\n命令:\t\t选项:\n");
	for (int i = 0; i < ARRAYSIZE(commands); i++)
		printf("%s\t%s。\n", commands[i].name, commands[i].desc);
	printf("\nprobe 参数 (可组合使用):\n\
\tl - 指定灯光数量\n\
\td - 指定设备 ID 及可选的灯光 ID。\n\
灯区 (Zones):\tleft, right, top, bottom, front, rear, all (高级模式) 或灯组 ID (底层模式)。\n\
动作 (Actions):\tcolor (禁用动画), pulse (脉冲), morph (渐变),\n\
\tbreath (呼吸), spectrum (光谱), rainbow (彩虹，仅底层模式)。\n\
\t最多可输入 9 种颜色。\n\
模式 (Modes):\t1 - 全局特效, 2 - 按键特效。\n");
}

int CheckCommand(string name, int args) {
	// find command id, return -1 if wrong.
	for (int i = 0; i < ARRAYSIZE(commands); i++) {
		if (name == commands[i].name) {
			if (commands[i].minArgs > args) {
				printf("%s: 参数数量不足 (至少需要 %d 个参数)\n", commands[i].name, commands[i].minArgs);
				return -1;
			}
			else
				return commands[i].id;
		}
	}
	return -2;
}

void Update() {
	if (have_high)
		lfxUtil.Update();
	else
		for (int i = 0; i < afx_map.fxdevs.size(); i++)
			afx_map.fxdevs[i].dev->UpdateColors();
}

unsigned int Act2UINT(AlienRGB_SDK::Afx_action* act) {
	return AlienRGB_SDK::Afx_colorcode({ act->b,act->g,act->r, 255 }).cf;
}

LFX_COLOR Act2Lfx(AlienRGB_SDK::Afx_action* act) {
	return { act->r,act->g,act->b, globalBright };
}

vector<AlienRGB_SDK::Afx_action> ParseActions(vector<ARG>* args, int startPos) {
	vector<AlienRGB_SDK::Afx_action> actions;
	for (int argPos = startPos; argPos + 2 < args->size(); argPos += 3) {
		byte acttype = devType ? AlienRGB_SDK::Action::AlienFX_A_Color : LFX_ACTION_COLOR;
		if (argPos + 3 < args->size()) { // action
			for (int i = 0; i < ARRAYSIZE(actioncodes); i++)
				if (args->at(argPos).str == actioncodes[i].name) {
					acttype = devType ? actioncodes[i].afx_code : actioncodes[i].dell_code;
					break;
				}
			argPos++;
		}
		actions.push_back({ acttype, sleepy, longer,
				(byte)(args->at(argPos).num),// * globalBright) / 255), //r
				(byte)(args->at(argPos + 1).num),// * globalBright) / 255), //g
				(byte)(args->at(argPos + 2).num),// * globalBright) / 255) //b
		});
	}
	if (actions.size() < 2 && actions.front().type != (devType ? AlienRGB_SDK::Action::AlienFX_A_Color : LFX_ACTION_COLOR))
		actions.push_back({ actions.front().type, (BYTE)sleepy, longer, 0, 0, 0 });
	return actions;
}

static UINT g_origOutCP = 0, g_origInCP = 0;
static void RestoreConsoleCP() {
	if (g_origOutCP) SetConsoleOutputCP(g_origOutCP);
	if (g_origInCP) SetConsoleCP(g_origInCP);
}

static void ReadLineUtf8(char* buf, size_t bufSize) {
	if (!bufSize) return;
	buf[0] = '\0';
	HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
	DWORD mode = 0;
	if (hIn != INVALID_HANDLE_VALUE && GetConsoleMode(hIn, &mode)) {
		wchar_t wbuf[256]{ 0 };
		DWORD readChars = 0;
		if (ReadConsoleW(hIn, wbuf, (DWORD)(ARRAYSIZE(wbuf) - 1), &readChars, NULL)) {
			while (readChars > 0 && (wbuf[readChars - 1] == L'\r' || wbuf[readChars - 1] == L'\n'))
				readChars--;
			wbuf[readChars] = L'\0';
			if (readChars > 0) {
				int needed = WideCharToMultiByte(CP_UTF8, 0, wbuf, (int)readChars, NULL, 0, NULL, NULL);
				if (needed > 0) {
					string u8((size_t)needed, '\0');
					WideCharToMultiByte(CP_UTF8, 0, wbuf, (int)readChars, &u8[0], needed, NULL, NULL);
					size_t n = u8.size() < bufSize - 1 ? u8.size() : bufSize - 1;
					if (n < u8.size()) {
						while (n > 0 && ((unsigned char)u8[n] & 0xC0) == 0x80) n--;
					}
					memcpy(buf, u8.data(), n);
					buf[n] = '\0';
				}
			}
		}
	} else if (fgets(buf, (int)bufSize, stdin)) {
		size_t len = strlen(buf);
		while (len > 0 && (buf[len - 1] == '\r' || buf[len - 1] == '\n'))
			buf[--len] = '\0';
	}
}

int main(int argc, char* argv[])
{
	g_origOutCP = GetConsoleOutputCP();
	g_origInCP = GetConsoleCP();
	atexit(RestoreConsoleCP);
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	printf("alienrgb-cli v10.2.1 (中文版)\n");
	if (argc < 2)
	{
		printUsage();
		return 0;
	}

	afx_map.LoadMappings();
	afx_map.AlienFXEnumDevices();

	printf("Dell API ");
	if (have_high = (lfxUtil.InitLFX() == -1)) {
		printf("已就绪");
		devType = 0;
	}
	else
		printf("未找到");

	if (afx_map.activeDevices) {
		devType = 1;
		// set brightness
		//for (auto& dev : afx_map.fxdevs)
		//	if (dev.present)
		//		afx_map.SetDeviceBrightness(&dev, 255, true);
	}
	printf("，已检测到 %d 个底层设备。\n", afx_map.activeDevices);

	if (devType >= 0) {
		for (int cc = 1; cc < argc; cc++) {
			string arg = string(argv[cc]);
			size_t vid = arg.find_first_of('=');
			string command = arg.substr(0, vid);
			vector<ARG> args;
			while (vid != string::npos) {
				size_t argPos = arg.find(',', vid + 1);
				args.push_back({ arg.substr(vid + 1, (argPos == string::npos ? arg.length() : argPos) - vid - 1) });
				args.back().num = atoi(args.back().str.c_str());
				vid = argPos;
			}
			switch (CheckCommand(command, (int)args.size())) {
			case COMMANDS::setall: {
				auto acts = ParseActions(&args, 0);
				if (devType) {
					for (auto cd = afx_map.fxdevs.begin(); cd != afx_map.fxdevs.end(); cd++) {
						vector<byte> lights;
						for (auto i = cd->lights.begin(); i != cd->lights.end(); i++) {
							if (!(i->flags & ALIENRGB_FLAG_POWER))
								lights.push_back((byte)i->lightid);
						}
						cd->dev->SetMultiColor(&lights, acts.front());
					}
				}
				else {
					lfxUtil.SetLFXColor(LFX_ALL, Act2UINT(&acts.front()));
				}
				Update();
			} break;
			case COMMANDS::setone: {
				auto acts = ParseActions(&args, 2);
				if (devType) {
					if (args[0].num < afx_map.fxdevs.size()) {
						AlienRGB_SDK::Afx_lightblock act{ (byte)args[1].num, acts };
						afx_map.fxdevs[args[0].num].dev->SetAction(&act);
					}
				}
				else {
					lfxUtil.SetOneLFXColor(args[0].num, args[1].num, &Act2Lfx(&acts.front()));
				}
				Update();
			} break;
			case COMMANDS::setzone: {
				unsigned zoneCode = GetZoneCode(args[0]);
				if (devType) {
					AlienRGB_SDK::Afx_group* grp = afx_map.GetGroupById(zoneCode);
					if (grp) {
						for (auto j = afx_map.fxdevs.begin(); j != afx_map.fxdevs.end(); j++) {
							vector<UCHAR> lights;
							for (auto i = grp->lights.begin(); i != grp->lights.end(); i++) {
								if (i->did == j->pid)
									lights.push_back((byte)i->lid);
							}
							j->dev->SetMultiColor(&lights, ParseActions(&args, 1).front());
						}
					}
				}
				else {
					lfxUtil.SetLFXColor(zoneCode, Act2UINT(&ParseActions(&args, 1).front()));
				}
				Update();
			} break;
			case COMMANDS::setaction: {
				AlienRGB_SDK::Afx_lightblock act{ (byte)args[1].num, ParseActions(&args, 2) };
				if (devType) {
					if (args[0].num < afx_map.fxdevs.size())
						afx_map.fxdevs[args[0].num].dev->SetAction(&act);
				}
				else {
					lfxUtil.SetLFXAction(act.act.front().type, args[0].num, act.index,
						&Act2Lfx(&act.act.front()), &Act2Lfx(&act.act.back()));
				}
				//delete act;
				Update();
			} break;
			case COMMANDS::setzoneact: {
				unsigned zoneCode = GetZoneCode(args[0]);
				AlienRGB_SDK::Afx_lightblock act = { 0, ParseActions(&args, 1) };
				if (devType) {
					AlienRGB_SDK::Afx_group* grp = afx_map.GetGroupById(zoneCode);
					if (grp) {
						AlienRGB_SDK::Afx_device* dev;
						for (auto i = grp->lights.begin(); i != grp->lights.end(); i++) {
							if (dev = afx_map.GetDeviceById(i->did)) {
								act.index = (byte)i->lid;
								dev->dev->SetAction(&act);
							}
						}
					}
				}
				else {
					lfxUtil.SetLFXZoneAction(act.act.front().type, zoneCode, Act2UINT(&act.act.front()), Act2UINT(&act.act.back()));
				}
				//delete act;
				Update();
			} break;
			case COMMANDS::setpower:
				if (devType) {
					AlienRGB_SDK::Afx_lightblock act{ (byte)args[1].num,
									  {{AlienRGB_SDK::AlienFX_A_Power, 3, 0x64,
									  (byte)args[2].num, (byte)args[3].num, (byte)args[4].num},
									  {AlienRGB_SDK::AlienFX_A_Power, 3, 0x64,
									  (byte)args[5].num, (byte)args[6].num, (byte)args[7].num}} };
					afx_map.fxdevs[args[0].num].dev->SetPowerAction(&act);
				}
				break;
			case COMMANDS::settempo:
				sleepy = args[0].num;
				if (args.size() > 1)
					longer = args[1].num;
				if (!devType) {
					lfxUtil.SetTempo(sleepy);
					lfxUtil.Update();;
				}
				sleepy /= 50;
				break;
			case COMMANDS::setdim:
				// set-dim
				if (devType && args.size() > 1 && args[0].num < afx_map.fxdevs.size()) {
					afx_map.fxdevs[args.front().num].brightness = args.back().num;
					afx_map.SetDeviceBrightness(&afx_map.fxdevs[args.front().num], globalBright, false);
				}
				else
					globalBright = args.front().num;
				break;
			case COMMANDS::setglobal:
				// set-global
				if (devType && args[0].num < afx_map.fxdevs.size()) {
					byte cmode = args.size() < 6 ? 3 : args.size() < 9 ? 1 : 2;
					args.resize(9);
					afx_map.fxdevs[args[0].num].dev->SetGlobalEffects(args[1].num, args[2].num, cmode, sleepy,
						{ (byte)args[3].num, (byte)args[4].num, (byte)args[5].num },
						{ (byte)args[6].num, (byte)args[7].num, (byte)args[8].num });
				}
				break;
			case COMMANDS::lowlevel:
				// low-level
				if (afx_map.fxdevs.size()) {
					devType = 1;
					printf("已选择 USB 底层设备模式\n");
				}
				break;
			case COMMANDS::highlevel:
				// high-level
				if (have_high) {
					devType = 0;
					printf("已选择 Dell API 高级模式\n");
				}
				break;
			case COMMANDS::status:
				// status
				if (devType) {
					for (auto i = afx_map.fxdevs.begin(); i < afx_map.fxdevs.end(); i++) {
						printf("设备 #%d - %s, VID#%d, PID#%d, %s, %d 个灯%s\n", (int)(i - afx_map.fxdevs.begin()),
							i->name.c_str(), i->vid, i->pid, i->present ? ("APIv" + to_string(i->dev->version)).c_str() : "未激活", (int)i->lights.size(),
							i->present ? "" : " (未激活)");
						for (int k = 0; k < i->lights.size(); k++)
							printf("  灯光 ID#%d - %s%s%s\n", i->lights[k].lightid, i->lights[k].name.c_str(),
								(i->lights[k].flags & ALIENRGB_FLAG_POWER) ? " (电源键)" : "",
								(i->lights[k].flags & ALIENRGB_FLAG_INDICATOR) ? " (指示灯)" : "");
					}
					// now groups...
					if (afx_map.GetGroups()->size()) {
						printf("共 %d 个灯区:\n", (int)afx_map.GetGroups()->size());
						for (int i = 0; i < afx_map.GetGroups()->size(); i++)
							printf("  灯区 #%d (%d 个灯) - %s\n", (afx_map.GetGroups()->at(i).gid & 0xffff),
								(int)afx_map.GetGroups()->at(i).lights.size(),
								afx_map.GetGroups()->at(i).name.c_str());
					}
				}
				else
					lfxUtil.GetStatus();
				break;
			case COMMANDS::probe: {
				// probe
				int numlights = -1, devID = -1, lightID = -1;
				if (args.size()) {
					int pos = 1;
					if (args[0].str.find('l') != string::npos && args.size() > 1) {
						numlights = args[1].num;
						pos++;
					}
					if (args[0].str.find('d') != string::npos && args.size() > pos) {
						devID = args[pos].num;
						if (args.size() > pos + 1)
							lightID = args[pos + 1].num;
					}
				}
				for (auto i = afx_map.fxdevs.begin(); i != afx_map.fxdevs.end(); i++) {
					printf("===== 设备 VID_%04x, PID_%04x =====\n+++++ 识别为: %s, %s +++++\n",
						i->vid, i->pid, i->dev->description.c_str(), i->present ? ("APIv" + to_string(i->dev->version)).c_str() : "未激活");
				}
				printf("是否设置设备和灯光名称？(y/n): ");
				char name[256];
				ReadLineUtf8(name, sizeof(name));
				if (name[0] == 'y' || name[0] == 'Y') {
					//					printf("\nFor each light please enter LightFX SDK light ID or light name if ID is not available\n\
					//Tested light become green, and turned off after testing.\n\
					//Just press Enter if no visible light at this ID to skip it.\n");
					if (afx_map.fxdevs.size() > 0) {
						printf("找到 %d 个设备\n", (int)afx_map.fxdevs.size());
						//if (have_high) {
						//	lfxUtil.FillInfo();
						//	//lfxUtil.GetStatus();
						//}

						for (auto cDev = afx_map.fxdevs.begin(); cDev != afx_map.fxdevs.end(); cDev++) {
							printf("正在探测设备 VID_%04x, PID_%04x", cDev->vid, cDev->pid);
							printf("，当前名称: %s", cDev->name.c_str());
							printf("，新名称 (直接回车跳过): ");
							ReadLineUtf8(name, sizeof(name));
							if (name[0])
								//cDev->name = isdigit(name[0]) && have_high ? lfxUtil.GetDevInfo(atoi(name))->desc : name;
								cDev->name = name;
							printf("新名称为 %s\n", cDev->name.c_str());
							// How many lights to check?
							int fnumlights = numlights == -1 ? cDev->vid == 0x0d62 ? 0x88 : 23 : numlights;
							AlienRGB_SDK::Afx_lightblock lon{ 0, { { 0 } } };
							for (byte i = 0; i < fnumlights; i++)
								if (lightID == -1 || lightID == i) {
									printf("正在测试灯光 #%d", i);
									lon.index = i;
									lon.act.front().g = 255;
									AlienRGB_SDK::Afx_light* lmap = afx_map.GetMappingByDev(&(*cDev), i);
									if (lmap)
										printf("，当前名称: %s", lmap->name.c_str());
									printf("，新名称 (直接回车跳过): ");
									cDev->dev->SetAction(&lon);
									cDev->dev->UpdateColors();
									ReadLineUtf8(name, sizeof(name));
									if (name[0]) {
										if (lmap)
											lmap->name = name;
										else
											cDev->lights.push_back({ i, {0,0}, name });
										afx_map.SaveMappings();
										printf("新名称为 %s，", name);
									}
									else
										printf("已跳过，");
									lon.act.front().g = 0;
									cDev->dev->SetAction(&lon);
									cDev->dev->UpdateColors();
									afx_map.SaveMappings();
								}
						}
					}
				}
			} break;
			case COMMANDS::loop:
				cc = 1;
				break;
			case COMMANDS::reset:
				if (devType) {
					byte resetCommand[]{ 0x2, 0x3, 0xff };
					for (auto& i : afx_map.fxdevs) {
						if (i.present && i.dev->version == AlienRGB_SDK::API_V4) {
							printf("重置%s\n", i.dev->PrepareAndSend(resetCommand) ? "成功。" : "失败！");
						}
					}
				}
				break;
			case -2:
				printf("未知命令: %s\n", command.c_str());
				break;
			}
		}
		printf("完成。\n");
	}
	else
		printf("未检测到灯光设备，程序退出！\n");

	if (have_high)
		lfxUtil.Release();

	return 0;
}