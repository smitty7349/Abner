#include "engine.h"
#include <jni.h>
#include <string>
#include <exception>

namespace {
// All requests arrive on the same serial worker. Keep world data on this side.
// A byte array preserves standard UTF-8 including non-ASCII journal entries.
std::string stringArg(JNIEnv* env, jstring arg) {
    auto* text = env->GetStringUTFChars(arg, nullptr);
    if (!text) return {};
    std::string result(text);
    env->ReleaseStringUTFChars(arg, text);
    return result;
}
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_org_abner_empires_CampaignSession_call(JNIEnv* env, jclass, jstring command,
        jint a, jint b, jint c, jint d, jint e, jstring savePath) {
    static mobile::Engine engine;
    std::string response;
    try {
        auto op = stringArg(env,command);
        auto file = stringArg(env,savePath);
        if (env->ExceptionCheck()) return nullptr;
        response = engine.request(op,a,b,c,d,e,file);
    } catch (const std::exception&) {
        response = R"({"error":"Campaign unavailable. Try continuing from the last save."})";
    }
    auto length=static_cast<jsize>(response.size());
    auto out=env->NewByteArray(length);
    if(out)env->SetByteArrayRegion(out,0,length,reinterpret_cast<const jbyte*>(response.data()));
    return out;
}
