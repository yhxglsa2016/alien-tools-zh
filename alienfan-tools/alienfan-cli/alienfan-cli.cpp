#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <combaseapi.h>
#include <PowrProf.h>
#include "alienfan-SDK.h"
#include "ConfigFan.h"

#pragma comment(lib, "PowrProf.lib")

#undef NOLIGHTS

using namespace std;

struct ARG {
    string str;
    int num;
};

AlienFan_SDK::Control acpi;
ConfigFan fan_conf;

string command;
vector<ARG> args;
fan_overboost bestBoostPoint;

bool CheckArgs(size_t minArgs, size_t maxZeroArg, bool print = true) {
    if (minArgs > args.size()) {
        if (print) printf("%s: 参数数量不足 (至少需要 %zd 个参数)\n", command.c_str(), minArgs);
    }
    else
        if (args.size() && (maxZeroArg <= args[0].num || args[0].num < 0))
            printf("%s: 参数值无效 %d (有效范围 [0..%zd])\n", command.c_str(), args[0].num, maxZeroArg - 1);
        else
            return true;
    return false;
}

int SetFanSteady(byte fanID, byte boost, bool downtrend = false) {
    printf("正在探测风扇 #%d (增益 %d): ", fanID, boost);
    acpi.SetFanBoost(fanID, boost);
    // Check the trend...
    int pRpm, maxRPM, bRpm = acpi.GetFanRPM(fanID), fRpm;
    Sleep(3000);
    fRpm = acpi.GetFanRPM(fanID);
    do {
        pRpm = bRpm;
        bRpm = fRpm;
        Sleep(3000);
        fRpm = acpi.GetFanRPM(fanID);
        //printf("\rProbing Fan#%d at boost %d: %4d-%4d-%4d (%+d, %+d)        ", bestBoostPoint.fanID, boost, pRpm, bRpm, fRpm, bRpm - pRpm, fRpm - bRpm);
        printf("\r正在探测风扇 #%d (增益 %d): %4d (%+d)   \r", fanID, boost, fRpm, fRpm - bRpm);
        maxRPM = max(bRpm, fRpm);
        bestBoostPoint.maxRPM = max(bestBoostPoint.maxRPM, maxRPM);
    } while ((fRpm > bRpm || bRpm < pRpm || fRpm != pRpm) && (!downtrend || !(fRpm < bRpm && bRpm < pRpm)));
    printf("风扇 #%d (增益 %d) 探测完成，%d RPM ", fanID, boost, maxRPM);
    return maxRPM;
}

void CheckFanOverboost(byte num, byte boost) {
    int rpm = acpi.GetFanRPM(num), cSteps = 8,
        oldBoost = acpi.GetFanBoost(num), downScale, crpm;
    printf("正在检测风扇 #%d:\n", num);
    bestBoostPoint = { (byte)boost, (WORD)rpm };
    SetFanSteady(num, boost);
    if (boost == 100) {
        printf("    \n");
        for (int steps = cSteps; steps; steps = steps >> 1) {
            // Check for uptrend
            boost += steps;
            while ((crpm = SetFanSteady(num, boost, true)) > rpm)
            {
                rpm = bestBoostPoint.maxRPM;
                cSteps = steps;
                bestBoostPoint.maxBoost = boost;
                printf("(新最佳值: %d @ %d RPM)\n", boost, bestBoostPoint.maxRPM);
                boost += steps;
            }
            printf("(已跳过)\n");
            boost = bestBoostPoint.maxBoost;
        }
        printf("上限检测完成，最佳值 %d @ %d RPM，开始回退精细检测:\n", bestBoostPoint.maxBoost, bestBoostPoint.maxRPM);
        // 100 rpm step patch
        downScale = (rpm / 100) * 100 == rpm ? 101 : 56;
        for (int steps = cSteps; steps; steps = steps >> 1) {
            // Check for downtrend
            boost -= steps;
            while (boost >= 100 && SetFanSteady(num, boost) > bestBoostPoint.maxRPM - downScale) {
                bestBoostPoint.maxBoost = boost;
                boost -= steps;
                printf("(新最佳值: %d @ %d RPM)\n", bestBoostPoint.maxBoost, bestBoostPoint.maxRPM);
            }
            if (boost > 100) {
                printf("(回退)\n");
                boost = bestBoostPoint.maxBoost;
            }
        }
        bestBoostPoint.maxBoost = max(bestBoostPoint.maxBoost, 100);
    }
    printf("最终增益 - %d, %d RPM\n\n", bestBoostPoint.maxBoost, bestBoostPoint.maxRPM);
    acpi.SetFanBoost(num, oldBoost);
    fan_conf.UpdateBoost(num, bestBoostPoint.maxBoost, bestBoostPoint.maxRPM);
    fan_conf.Save();
}

void PrintFanType(int index, int val, const char* type) {
    const char* res;
    switch (acpi.fans[index].type) {
    case 1: res = " CPU"; break;
    case 6: res = " GPU"; break;
    default: res = "";
    }
    printf("风扇%s %d %s: %d\n", res, index, type, val);
}

inline void Usage() {
    printf("\n用法: alienfan-cli 命令[=值{,值}] {命令...}\n\
可用命令:\n\
rpm[=id]\t\t\t显示风扇转速 (RPM)\n\
maxrpm[=id]\t\t\t显示 BIOS 风扇最大转速 (RPM)\n\
percent[=id]\t\t\t显示风扇转速百分比\n\
temp[=id]\t\t\t显示已知温度传感器读数\n\
unlock\t\t\t\t解锁风扇控制\n\
getpower\t\t\t显示当前电源模式\n\
setpower=<电源模式>\t\t设置电源模式\n\
setperf=<插电>,<电池>\t\t设置 CPU 性能提升模式\n\
getfans[=[风扇ID,]<模式>]\t显示风扇增益 (0..100 百分比)\n\
setfans=<风扇1>[,<风扇N>][,模式]\t设置风扇增益 (0..100 百分比)\n\
setover[=风扇ID[,增益]]\t\t检测或设置风扇最大超频增益 (手动或自动)\n\
setgmode=<模式>\t\t\t开关 G-Mode (1-开启, 0-关闭)\n\
gmode\t\t\t\t显示 G-Mode 状态\n\
toggledisk\t\t\t开关硬盘温度传感器\n\
gettcc\t\t\t\t显示当前 TCC 温度墙\n\
settcc=<值>\t\t\t设置 TCC 温度墙\n\
getxmp\t\t\t\t显示当前内存 XMP 配置挡位\n\
setxmp=<挡位>\t\t\t设置内存 XMP 配置挡位\n");
#ifndef NOLIGHTS
    printf("setcolor=<id>,r,g,b\t\t设置灯光颜色\n\
setbrightness=<亮度>\t\t设置灯光亮度\n");
#endif
    printf("\t电源模式取值范围 0..N，取决于检测到的系统电源状态\n\
\tCPU 性能提升模式取值 0..4: 关闭、启用、积极、高效、高效积极\n\
\t风扇增益值的数量应与检测到的风扇数量一致\n\
\t模式参数省略表示换算百分比，传入 \"raw\" 表示原始增益值\n\
\t亮度取值范围 0..15\n");
}

static UINT g_origOutCP = 0, g_origInCP = 0;
static void RestoreConsoleCP() {
    if (g_origOutCP) SetConsoleOutputCP(g_origOutCP);
    if (g_origInCP) SetConsoleCP(g_origInCP);
}

int main(int argc, char* argv[])
{
    g_origOutCP = GetConsoleOutputCP();
    g_origInCP = GetConsoleCP();
    atexit(RestoreConsoleCP);
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    printf("AlienFan-CLI v10.2.0 (中文版)\n");
#ifndef NOLIGHTS
    AlienFan_SDK::Lights* lights = NULL;
#endif
    if (acpi.Probe(fan_conf.diskSensors)) {
#ifndef NOLIGHTS
        lights = new AlienFan_SDK::Lights(&acpi);
#endif
        printf("检测到兼容硬件 (%d): %d 个风扇, %d 个传感器, %d 个电源模式%s%s%s%s。\n",
            acpi.systemID, (int)acpi.fans.size(), (int)acpi.sensors.size(), (int)acpi.powers.size(),
            (acpi.isGmode ? ", G-Mode" : ""),
            (acpi.isTcc ? ", TCC" : ""),
            (acpi.isXMP ? ", XMP" : ""),
            (
#ifndef NOLIGHTS
                lights->isActivated ? ", 灯光控制" :
#endif
                ""));
    }
    else {
        printf("%s硬件不兼容。\n", acpi.isAlienware ? "检测到外星人系统，但" : "");
    }


    if (argc < 2)
    {
        Usage();
    }
    else {
        for (int cc = 1; cc < argc; cc++) {
            string arg = argv[cc];
            size_t vid = arg.find_first_of('=');
            command = arg.substr(0, vid);
            args.clear();
            while (vid != string::npos) {
                size_t argPos = arg.find(',', vid + 1);
                args.push_back({ arg.substr(vid + 1, (argPos == string::npos ? arg.length() : argPos) - vid - 1) });
                args.back().num = atoi(args.back().str.c_str());
                vid = argPos;
            }

            if (command == "rpm") {
                for (int i = 0; i < acpi.fans.size(); i++)
                    if (args.empty() || args[0].num == i)
                        PrintFanType(i, acpi.GetFanRPM(i), "转速 (RPM)");
                continue;
            }
            if (command == "maxrpm") {
                for (int i = 0; i < acpi.fans.size(); i++)
                    if (args.empty() || args[0].num == i)
                        PrintFanType(i, acpi.GetMaxRPM(i), "最大转速 (RPM)");
                continue;
            }
            if (command == "percent") {
                for (int i = 0; i < acpi.fans.size(); i++)
                    if (args.empty() || args[0].num == i) {
                        PrintFanType(i, (acpi.GetFanRPM(i) * 100) / (fan_conf.boosts[i].maxRPM ?
                            fan_conf.boosts[i].maxRPM : acpi.GetMaxRPM(i)), "百分比");
                    }
                continue;
            }
            if (command == "temp") {
                for (int i = 0; i < acpi.sensors.size(); i++)
                    if (args.empty() || i == args[0].num) {
                        printf("%s: %d\n", fan_conf.GetSensorName(&acpi.sensors[i]).c_str(), acpi.GetTempValue(i));
                    }
                continue;
            }
            if (command == "unlock") {
                printf("%s", acpi.SetPower(0) < 0 ? "解锁失败！\n" : "已解锁。\n");
                continue;
            }
            if (command == "gmode") {
                printf("G-Mode 当前状态: %s\n", acpi.GetGMode() ? "开启" : "关闭");
                continue;
            }
            if (command == "setpower" && CheckArgs(1, acpi.powers.size())) {
                if (acpi.SetPower(acpi.powers[args[0].num]) < 0)
                    printf("电源模式设置失败。\n");
                else
                    printf("电源模式已设为 %s (%x)\n", fan_conf.GetPowerName(&acpi.powers, args[0].num).c_str(), acpi.powers[args[0].num]);
                continue;
            }
            if (command == "setperf" && CheckArgs(2, 5)) {
                GUID* sch_guid, perfset;
                IIDFromString(L"{be337238-0d82-4146-a960-4f3749d470c7}", &perfset);
                PowerGetActiveScheme(NULL, &sch_guid);
                PowerWriteACValueIndex(NULL, sch_guid, &GUID_PROCESSOR_SETTINGS_SUBGROUP, &perfset, args[0].num);
                PowerWriteDCValueIndex(NULL, sch_guid, &GUID_PROCESSOR_SETTINGS_SUBGROUP, &perfset, args[1].num);
                PowerSetActiveScheme(NULL, sch_guid);
                printf("CPU 性能提升模式已设为 %d,%d\n", args[0].num, args[1].num);
                LocalFree(sch_guid);
                continue;
            }
            if (command == "getpower") {
                int res = acpi.GetPower(true);
                if (res < 0)
                    printf("读取电源模式失败。\n");
                else
                    printf("当前电源模式: %s (%x)\n", fan_conf.GetPowerName(res).c_str(), res);
                continue;
            }
            if (command == "getfans") {
                int rawboost;
                bool single = CheckArgs(1, acpi.fans.size(), false) && args[0].str != "raw";
                for (int i = 0; i < acpi.fans.size(); i++)
                    if (!single || i == args[0].num) {
                        rawboost = acpi.GetFanBoost(i);
                        PrintFanType(i, args.size() && args.back().str == "raw" ? rawboost : (rawboost * 100) / fan_conf.GetFanScale(i), "增益");
                    }
                continue;
            }
            if (command == "setfans" && CheckArgs(acpi.fans.size(), 256)) {
                for (int i = 0; i < acpi.fans.size(); i++)
                    if (acpi.SetFanBoost(i, args.back().str == "raw" ? args[i].num : (args[i].num * fan_conf.GetFanScale(i)) / 100) >= 0)
                        PrintFanType(i, args[i].num, "已设置增益");
                continue;
            }
            if (command == "setover") {
                int oldMode = acpi.GetPower(), boost = CheckArgs(2, acpi.fans.size(), false) ? args[1].num : 100;
                acpi.Unlock();
                for (int i = 0; i < acpi.fans.size(); i++)
                    if (args.empty() || i == args[0].num)
                        CheckFanOverboost(i, boost);
                acpi.SetPower(acpi.powers[oldMode]);
                continue;
            }
            if (command == "setgmode" && CheckArgs(1, 2) && acpi.isGmode /*&& acpi.GetGMode() != args[0].num*/) {
                acpi.SetGMode(args[0].num);
                if (!args[0].num)
                    acpi.SetPower(acpi.powers[fan_conf.prof.powerStage]);
                printf("G-Mode 已%s\n", args[0].num ? "开启" : "关闭");
                continue;
            }
#ifndef NOLIGHTS
            if (command == "setcolor" && lights->isActivated && CheckArgs(4, 255)) { // Set light color for Aurora
                printf("设置灯光颜色结果: %d。\n", lights->SetColor(args[0].num, args[1].num, args[2].num, args[3].num));
                continue;
            }
            if (command == "setbrightness" && lights->isActivated && CheckArgs(1, 15)) { // set brightness for Aurora
                printf("设置灯光亮度结果: %d。\n", lights->SetBrightness(args[0].num));
                continue;
            }
#endif
            if (command == "toggledisk") {
                fan_conf.diskSensors = !fan_conf.diskSensors;
                printf("硬盘传感器已%s\n", fan_conf.diskSensors ? "开启" : "关闭");
                fan_conf.Save();
                continue;
            }
#ifndef ALIENFAN_SDK_V1
            if (command == "gettcc") {
                printf("当前 TCC 温度墙: %d (最大 %d)\n", acpi.GetTCC(), acpi.maxTCC);
                continue;
            }
            if (command == "settcc" && CheckArgs(1, 255)) {
                if (args[0].num <= acpi.maxTCC && acpi.maxTCC - args[0].num <= acpi.maxOffset) {
                    acpi.SetTCC(args[0].num);
                    printf("TCC 温度墙已设为 %d\n", args[0].num);
                }
                else
                    printf("TCC 数值无效，应在 [%d..%d] 范围内\n", acpi.maxTCC - acpi.maxOffset, acpi.maxTCC);

                continue;
            }
            if (command == "getxmp") {
                printf("当前 XMP 配置挡位: %d\n", acpi.GetXMP());
                continue;
            }
            if (command == "setxmp" && CheckArgs(1, 3)) {
                if (!acpi.SetXMP(args[0].num))
                    printf("XMP 配置挡位已设为 %d\n", args[0].num);
                else
                    printf("XMP 切换已锁定\n");
                continue;
            }
            if (command == "dump" && acpi.isAlienware) { // dump WMI functions
                BSTR name;
                // Command dump
                acpi.m_AWCCGetObj->GetObjectText(0, &name);
                wprintf(L"Names:\n%s\n", name);
                continue;
            }
            //if (command == "probe" && acpi.isAlienware && CheckArgs(1, 2)) { // manual detection dump
            //    VARIANT result{ VT_I4 };
            //    result.intVal = -1;
            //    IWbemClassObject* m_outParameters = NULL;
            //    VARIANT parameters = { VT_I4 };
            //    parameters.uintVal = AlienFan_SDK::ALIENFAN_INTERFACE{ (byte)args[0].num, 0, 0, 0 }.args;
            //    acpi.m_InParamaters->Put((BSTR)L"arg2", NULL, &parameters, 0);
            //    if (acpi.m_WbemServices->ExecMethod(acpi.m_instancePath.bstrVal,
            //        (BSTR)L"Set_OCUIBIOSControl", 0, NULL, acpi.m_InParamaters, &m_outParameters, NULL) == S_OK && m_outParameters) {
            //        m_outParameters->Get(L"argr", 0, &result, nullptr, nullptr);
            //        m_outParameters->Release();
            //    }
            //    printf("Subcommand %d - result %x\n", args[0].num, result.intVal);
            //    continue;
            //}
            //if (command == "test") { // Test
            //    IWbemClassObject* m_outParameters = NULL;
            //    VARIANT result{ VT_I4 };
            //    result.intVal = -1;
            //    if (acpi.m_WbemServices->ExecMethod(acpi.m_instancePath.bstrVal,
            //        (BSTR)L"Return_OverclockingReport", 0, NULL, NULL, &m_outParameters, NULL) == S_OK && m_outParameters) {
            //        m_outParameters->Get(L"argr", 0, &result, nullptr, nullptr);
            //        m_outParameters->Release();
            //    }
            //    printf("Subcommand %d - result %x\n", 0, result.intVal);
            //    continue;
            //}
            printf("未知命令 - %s，不带参数运行可查看帮助。\n", command.c_str());
#else
            //if (command == "getcharge" && acpi.isCharge) {
            //    printf("Charge is %s\n", acpi.GetCharge() & 0x10 ? "Off" : "On");
            //    continue;
            //}
            //if (command == "setcharge" && acpi.isCharge && CheckArgs(1, 255)) {
            //    printf("Charge set to %d\n", acpi.SetCharge(args[0].num ? 0 : 0x10));
            //    continue;
            //}
#endif // !ALIENFAN_SDK_V1
        }
    }
#ifndef NOLIGHTS
    if (lights)
        delete lights;
#endif
}
