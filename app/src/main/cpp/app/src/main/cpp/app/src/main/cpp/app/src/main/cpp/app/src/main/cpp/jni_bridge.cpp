#include <jni.h>
#include <string>
#include <memory>
#include <android/log.h>
#include "samp_client.h"

static std::unique_ptr<SAMPClient> gClient;

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_samp_client_GameActivity_nativeConnect(
        JNIEnv* env, jobject,
        jstring host, jint port,
        jstring nickname, jstring password) {
    const char* h  = env->GetStringUTFChars(host, nullptr);
    const char* n  = env->GetStringUTFChars(nickname, nullptr);
    const char* pw = env->GetStringUTFChars(password, nullptr);
    if (!gClient) gClient = std::make_unique<SAMPClient>();
    bool result = gClient->connect(h, (uint16_t)port, n, pw);
    env->ReleaseStringUTFChars(host, h);
    env->ReleaseStringUTFChars(nickname, n);
    env->ReleaseStringUTFChars(password, pw);
    return (jboolean)result;
}

JNIEXPORT void JNICALL
Java_com_samp_client_GameActivity_nativeDisconnect(
        JNIEnv* env, jobject) {
    if (gClient) gClient->disconnect();
}

JNIEXPORT void JNICALL
Java_com_samp_client_GameActivity_nativeTick(
        JNIEnv* env, jobject) {
    if (gClient) gClient->tick();
}

JNIEXPORT void JNICALL
Java_com_samp_client_GameActivity_nativeSendChat(
        JNIEnv* env, jobject, jstring message) {
    const char* msg = env->GetStringUTFChars(message, nullptr);
    if (gClient) gClient->sendChat(msg);
    env->ReleaseStringUTFChars(message, msg);
}

JNIEXPORT jstring JNICALL
Java_com_samp_client_GameActivity_nativeGetPendingMessages(
        JNIEnv* env, jobject) {
    if (!gClient) return env->NewStringUTF("[]");
    return env->NewStringUTF(gClient->getPendingMessagesJson().c_str());
}

JNIEXPORT jstring JNICALL
Java_com_samp_client_GameActivity_nativeGetPlayerList(
        JNIEnv* env, jobject) {
    if (!gClient) return env->NewStringUTF("[]");
    return env->NewStringUTF(gClient->getPlayerListJson().c_str());
}

JNIEXPORT jint JNICALL
Java_com_samp_client_GameActivity_nativeGetPing(
        JNIEnv* env, jobject) {
    if (!gClient) return 9999;
    return (jint)gClient->getPing();
}

} // extern "C"
