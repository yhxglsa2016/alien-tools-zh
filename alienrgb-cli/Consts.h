#pragma once

struct ARG {
	string str;
	int num;
};

struct COMMAND {
	const int id;
	const char* name, *desc;
	const byte minArgs;
};

struct ZONECODE {
	const char* name;
	unsigned code;
};

struct ACTIONCODE {
	const char* name;
	int afx_code;
	unsigned dell_code;
};

const ZONECODE zonecodes[]{
	{"left", LFX_ALL_LEFT },
	{"right", LFX_ALL_RIGHT},
	{"top", LFX_ALL_UPPER},
	{"bottom", LFX_ALL_LOWER},
	{"front", LFX_ALL_FRONT},
	{"rear", LFX_ALL_REAR}
};

const ACTIONCODE actioncodes[]{
	{"pulse", AlienRGB_SDK::Action::AlienFX_A_Pulse, LFX_ACTION_PULSE },
	{"morph", AlienRGB_SDK::Action::AlienFX_A_Morph, LFX_ACTION_MORPH },
	{"breath", AlienRGB_SDK::Action::AlienFX_A_Breathing, LFX_ACTION_MORPH },
	{"spectrum", AlienRGB_SDK::Action::AlienFX_A_Spectrum, LFX_ACTION_MORPH },
	{"rainbow", AlienRGB_SDK::Action::AlienFX_A_Rainbow, LFX_ACTION_MORPH }
};

enum COMMANDS {
	setall = 0,
	setone = 1,
	setzone = 2,
	setaction = 3,
	setzoneact = 4,
	setpower = 5,
	settempo = 6,
	setdim = 8,
	setglobal = 9,
	lowlevel = 10,
	highlevel = 11,
	probe = 12,
	status = 13,
	loop = 14,
	reset = 15
};

const COMMAND commands[]{
	{COMMANDS::setall,"setall","\tr,g,b - 设置所有灯光颜色",3},
	{COMMANDS::setone,"setone","\tdev,light,r,g,b - 设置单个灯光颜色",5},
	{COMMANDS::setzone,"setzone","\tzone,r,g,b - 设置灯区颜色",4},
	{COMMANDS::setaction,"setaction","dev,light,action,r,g,b[,action,r,g,b] - 设置单个灯光并启用动态效果",6},
	{COMMANDS::setzoneact,"setzoneaction","zone,action,r,g,b[,action,r,g,b] - 设置灯区灯光并启用动态效果",5},
	{COMMANDS::setpower,"setpower","dev,light,r,g,b,r2,g2,b2 - 设置电源键颜色 (仅底层 SDK)",8},
	{COMMANDS::settempo,"settempo","tempo[,length] - 设置动态效果速率与持续时长",1},
	{COMMANDS::setdim,"setdim","\t[dev,]br - 设置亮度等级",1},
	{COMMANDS::setglobal,"setglobal","dev,type,mode[,r,g,b[,r,g,b]] - 设置全局硬件特效 (v5, v8 设备)",3},
	{COMMANDS::lowlevel,"lowlevel","切换至底层 SDK (USB)"},
	{COMMANDS::highlevel,"highlevel","切换至高级 SDK (LightFX)"},
	{COMMANDS::probe,"probe","\t[l][d][,lights][,devID[,lightID]] - 探测灯光并设置名称"},
	{COMMANDS::status,"status","\t显示设备、灯光与灯区的 ID 及名称"},
	{COMMANDS::loop,"loop","\t循环重复执行命令，按 CTRL+C 停止"},
	{COMMANDS::reset,"reset","\t重置设备 (如果支持)"},
};