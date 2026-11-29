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
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include "dobby.h"

#define targetLibName OBFUSCATE("libil2cpp.so")

bool godMode = false;
bool infSoul = false;
bool infGeo = false;

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Category_Hollow Knight Mods"),
            OBFUSCATE("1_Toggle_God Mode (صحة لا نهائية)"),
            OBFUSCATE("2_Toggle_Infinite Soul (روح لا نهائية)"),
            OBFUSCATE("3_Toggle_Infinite Geo (نقود لا نهائية)")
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
             jint featNum, jstring featName, jint value,
             jboolean boolean, jstring str) {

    switch (featNum) {
        case 1:
            godMode = boolean;
            break;
        case 2:
            infSoul = boolean;
            break;
        case 3:
            infGeo = boolean;
            break;
    }
}

void *hack_thread(void *) {
    while (!isLibraryLoaded(targetLibName)) {
        sleep(1);
    }
    LOGI(OBFUSCATE("Hollow Knight Mod Menu Loaded!"));
    return NULL;
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread, nullptr).detach();
}
