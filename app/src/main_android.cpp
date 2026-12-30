#include "hello_vr.h"

#include <android/log.h>
#include <android_native_app_glue.h>
#include <jni.h>

namespace wuhu::vr {

void LogLine(const char* line) {
  __android_log_print(ANDROID_LOG_INFO, "WuhuHelloVR", "%s", line);
}

}  // namespace wuhu::vr

namespace {

struct AndroidState {
  bool destroy_requested = false;
};

void OnAppCmd(android_app* app, int32_t cmd) {
  auto* state = static_cast<AndroidState*>(app->userData);
  switch (cmd) {
    case APP_CMD_DESTROY:
      state->destroy_requested = true;
      break;
    default:
      break;
  }
}

bool PollAndroid(void* user_data) {
  auto* app = static_cast<android_app*>(user_data);
  for (;;) {
    int events = 0;
    android_poll_source* source = nullptr;
    const int ident = ALooper_pollOnce(0, nullptr, &events, reinterpret_cast<void**>(&source));
    if (ident < 0) {
      break;
    }
    if (source != nullptr) {
      source->process(app, source);
    }
  }
  const auto* state = static_cast<const AndroidState*>(app->userData);
  return app->destroyRequested != 0 || state->destroy_requested;
}

}  // namespace

void android_main(android_app* app) {
  AndroidState state;
  app->userData = &state;
  app->onAppCmd = OnAppCmd;

  JavaVM* vm = app->activity->vm;
  JNIEnv* env = nullptr;
  if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK || env == nullptr) {
    __android_log_print(ANDROID_LOG_ERROR, "WuhuHelloVR", "AttachCurrentThread failed");
    return;
  }

  jobject activity = app->activity->clazz;
  jobject context = nullptr;
  jclass activity_class = env->GetObjectClass(activity);
  jmethodID get_application_context =
      activity_class != nullptr
          ? env->GetMethodID(activity_class, "getApplicationContext", "()Landroid/content/Context;")
          : nullptr;
  if (get_application_context != nullptr) {
    jobject local_context = env->CallObjectMethod(activity, get_application_context);
    if (env->ExceptionCheck()) {
      env->ExceptionClear();
    }
    if (local_context != nullptr) {
      context = env->NewGlobalRef(local_context);
      env->DeleteLocalRef(local_context);
    }
  }
  if (context == nullptr) {
    context = env->NewGlobalRef(activity);
  }

  wuhu::vr::RunOptions options;
  options.max_frames = 0;
  options.log_every = 72;
  wuhu::vr::LoaderInit loader;
  loader.java_vm = vm;
  loader.android_context = context;
  const int code = wuhu::vr::RunHelloVr(options, loader, &PollAndroid, app);
  __android_log_print(ANDROID_LOG_INFO, "WuhuHelloVR", "exit code=%d", code);

  if (context != nullptr) {
    env->DeleteGlobalRef(context);
  }
  vm->DetachCurrentThread();
}
