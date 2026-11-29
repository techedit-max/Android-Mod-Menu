#include <list>
#include <vector>
#include <cstring>
#include <pthread.h>
#include <thread>
#include <string>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include "KittyMemory/MemoryPatch.hpp"
#include "dobby.h"

#define targetLibName OBFUSCATE("libil2cpp.so")

bool godMode = false;
bool infGeo = false;

MemoryPatch healthPatch1, healthPatch2;
MemoryPatch soulPatch1, soulPatch2;
MemoryPatch jumpPatch1, jumpPatch2;
MemoryPatch dashPatch;

// --- Hooks (تعديل سلوك الدوال بأمان) ---
bool (*old_WouldDie)(void *instance, int damage);
bool WouldDie(void *instance, int damage) {
    if (instance != NULL && godMode) {
        return false;
    }
    return old_WouldDie(instance, damage);
}

void (*old_AddGeo)(void *instance, int amount);
void AddGeo(void *instance, int amount) {
    if (instance != NULL && infGeo) {
        amount = 9999;
    }
    return old_AddGeo(instance, amount);
}

// --- واجهة الأزرار في قائمة المود ---
jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Category_Hollow Knight Mod Menu"),
            OBFUSCATE("1_Toggle_God Mode (عدم الموت وحماية القلوب)"),
            OBFUSCATE("2_Toggle_Infinite Soul (طاقة روح لا نهائية)"),
            OBFUSCATE("3_Toggle_Infinite Geo (+9999 عملة عند الالتقاط)"),
            OBFUSCATE("4_Toggle_Infinite Air Jump (قفز لا نهائي في الهواء)"),
            OBFUSCATE("5_Toggle_Infinite Dash (اندفاع لا نهائي)")
    };

    int Total_Feature = (sizeof features / sizeof features);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

// --- تنفيذ الخيارات عند الضغط عليها ---
void Changes(JNIEnv *env, jclass clazz, jobject obj,
             jint featNum, jstring featName, jint value, jlong lvalue,
             jboolean boolean, jstring str) {

    switch (featNum) {
        case 1: // God Mode
            godMode = boolean;
            if (boolean) {
                healthPatch1.Modify();
                healthPatch2.Modify();
            } else {
                healthPatch1.Restore();
                healthPatch2.Restore();
            }
            break;
        case 2: // Infinite Soul
            if (boolean) {
                soulPatch1.Modify();
                soulPatch2.Modify();
            } else {
                soulPatch1.Restore();
                soulPatch2.Restore();
            }
            break;
        case 3: // Infinite Geo
            infGeo = boolean;
            break;
        case 4: // Infinite Air Jump
            if (boolean) {
                jumpPatch1.Modify();
                jumpPatch2.Modify();
            } else {
                jumpPatch1.Restore();
                jumpPatch2.Restore();
            }
            break;
        case 5: // Infinite Dash
            if (boolean) {
                dashPatch.Modify();
            } else {
                dashPatch.Restore();
            }
            break;
    }
}

void *hack_thread(void *) {
    while (!isLibraryLoaded(targetLibName)) {
        sleep(1);
    }

    // مهلة 5 ثوانٍ لضمان استقرار اللعبة قبل الحقن ومنع الخروج المفاجئ
    sleep(5);

    uintptr_t libBase = findLibrary(targetLibName);

    // 1. حماية القلوب TakeHealth (RET = C0 03 5F D6)
    healthPatch1 = MemoryPatch::createWithHex(targetLibName, 0xF3ED60, "C0 03 5F D6");
    healthPatch2 = MemoryPatch::createWithHex(targetLibName, 0xBFEECC, "C0 03 5F D6");

    // 2. طاقة الروح اللانهائية TakeMP (RET = C0 03 5F D6)
    soulPatch1 = MemoryPatch::createWithHex(targetLibName, 0xF3F15C, "C0 03 5F D6");
    soulPatch2 = MemoryPatch::createWithHex(targetLibName, 0xBFAA4C, "C0 03 5F D6");

    // 3. القفز اللانهائي CanDoubleJump & CanInfiniteAirJump (MOV W0, #1; RET = 20 00 80 52 C0 03 5F D6)
    jumpPatch1 = MemoryPatch::createWithHex(targetLibName, 0xC019E4, "20 00 80 52 C0 03 5F D6");
    jumpPatch2 = MemoryPatch::createWithHex(targetLibName, 0xC01B70, "20 00 80 52 C0 03 5F D6");

    // 4. الاندفاع اللانهائي CanDash (MOV W0, #1; RET)
    dashPatch = MemoryPatch::createWithHex(targetLibName, 0xC01BBC, "20 00 80 52 C0 03 5F D6");

    // 5. تفعيل الـ Hooks بأمان
    if (libBase != 0) {
        DobbyHook((void *)(libBase + 0xF3F068), (void *)WouldDie, (void **)&old_WouldDie);
        DobbyHook((void *)(libBase + 0xF3EEE4), (void *)AddGeo, (void **)&old_AddGeo);
    }

    LOGI(OBFUSCATE("Hollow Knight Custom Mod Loaded!"));
    return NULL;
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread, nullptr).detach();
}
