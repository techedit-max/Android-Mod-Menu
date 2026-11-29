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

MemoryPatch healthPatch1;
MemoryPatch healthPatch2;
MemoryPatch soulPatch1;
MemoryPatch soulPatch2;
MemoryPatch jumpPatch1;
MemoryPatch jumpPatch2;
MemoryPatch dashPatch;

uintptr_t getLibBaseAddress(const char *libraryName) {
    uintptr_t address = 0;
    char buffer[1024];
    FILE *fp = fopen("/proc/self/maps", "rt");
    if (fp != NULL) {
        while (fgets(buffer, sizeof(buffer), fp)) {
            if (strstr(buffer, libraryName)) {
                address = (uintptr_t)strtoul(buffer, NULL, 16);
                break;
            }
        }
        fclose(fp);
    }
    return address;
}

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

    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

void Changes(JNIEnv *env, jclass clazz, jobject obj,
             jint featNum, jstring featName, jint value, jlong lvalue,
             jboolean boolean, jstring str) {

    switch (featNum) {
        case 1:
            godMode = boolean;
            if (boolean) {
                healthPatch1.Modify();
                healthPatch2.Modify();
            } else {
                healthPatch1.Restore();
                healthPatch2.Restore();
            }
            break;
        case 2:
            if (boolean) {
                soulPatch1.Modify();
                soulPatch2.Modify();
            } else {
                soulPatch1.Restore();
                soulPatch2.Restore();
            }
            break;
        case 3:
            infGeo = boolean;
            break;
        case 4:
            if (boolean) {
                jumpPatch1.Modify();
                jumpPatch2.Modify();
            } else {
                jumpPatch1.Restore();
                jumpPatch2.Restore();
            }
            break;
        case 5:
            if (boolean) {
                dashPatch.Modify();
            } else {
                dashPatch.Restore();
            }
            break;
    }
}

void *hack_thread(void *) {
    uintptr_t libBase = 0;
    while (libBase == 0) {
        libBase = getLibBaseAddress(targetLibName);
        sleep(1);
    }

    sleep(5);

    healthPatch1 = MemoryPatch::createWithHex(libBase + 0xF3ED60, "C0 03 5F D6");
    healthPatch2 = MemoryPatch::createWithHex(libBase + 0xBFEECC, "C0 03 5F D6");

    soulPatch1 = MemoryPatch::createWithHex(libBase + 0xF3F15C, "C0 03 5F D6");
    soulPatch2 = MemoryPatch::createWithHex(libBase + 0xBFAA4C, "C0 03 5F D6");

    jumpPatch1 = MemoryPatch::createWithHex(libBase + 0xC019E4, "20 00 80 52 C0 03 5F D6");
    jumpPatch2 = MemoryPatch::createWithHex(libBase + 0xC01B70, "20 00 80 52 C0 03 5F D6");

    dashPatch = MemoryPatch::createWithHex(libBase + 0xC01BBC, "20 00 80 52 C0 03 5F D6");

    DobbyHook((void *)(libBase + 0xF3F068), (void *)WouldDie, (void **)&old_WouldDie);
    DobbyHook((void *)(libBase + 0xF3EEE4), (void *)AddGeo, (void **)&old_AddGeo);

    LOGI(OBFUSCATE("Hollow Knight Hooks Applied!"));
    return NULL;
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread, nullptr).detach();
}
