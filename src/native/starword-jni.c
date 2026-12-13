#include <jni.h>

#include <stdlib.h>

#include "core/src/star_base.h"
#include "core/src/star_json.h"
#include "core/src/star_text.h"

static void ParseObjectToMethod(JNIEnv *env, jobject methodObject,
                                StarMethod *method) {
  jclass methodClass = (*env)->GetObjectClass(env, methodObject);

  jmethodID glbMid =
      (*env)->GetMethodID(env, methodClass, "getLeftBorder", "()I");
  method->left_border = (*env)->CallIntMethod(env, methodObject, glbMid);

  jmethodID grbMid =
      (*env)->GetMethodID(env, methodClass, "getRightBorder", "()I");
  method->right_border = (*env)->CallIntMethod(env, methodObject, grbMid);

  jmethodID glbcMid =
      (*env)->GetMethodID(env, methodClass, "getRightBorderChar", "()C");
  method->right_border_char =
      (*env)->CallCharMethod(env, methodObject, glbcMid);
}

JNIEXPORT jstring JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starProcess(
    JNIEnv *env, jobject thisObject, jobject methodObject, jstring content) {
  StarMethod method;
  if (methodObject) {
    ParseObjectToMethod(env, methodObject, &method);
  }

  jsize length = content == NULL ? 0 : (*env)->GetStringLength(env, content);
  if (length < 1) {
    return content;
  }

  skchar_t *buffer = (skchar_t *)malloc((length + 1) * sizeof(skchar_t));
  (*env)->GetStringRegion(env, content, 0, length, (jchar *)buffer);

  jstring result = StarBaseProcessBuffer(buffer, length, &method)
                       ? (*env)->NewString(env, (jchar *)buffer, length)
                       : content;
  free(buffer);

  return result;
}

static void ParseObjectToJsonOptions(JNIEnv *env, jobject optionsObject,
                                     StarJsonOptions *options) {
  jclass optionsClass = (*env)->GetObjectClass(env, optionsObject);

  jmethodID iicMid =
      (*env)->GetMethodID(env, optionsClass, "isIgnoreCase", "()Z");
  options->ignore_case = (*env)->CallBooleanMethod(env, optionsObject, iicMid);

  jmethodID gmMid = (*env)->GetMethodID(
      env, optionsClass, "getMethod", "()Lorg/vxwo/free/starword/StarMethod;");
  jobject methodObject = (*env)->CallObjectMethod(env, optionsObject, gmMid);
  ParseObjectToMethod(env, methodObject, &options->method);
}

JNIEXPORT jlong JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starJsonCreate(
    JNIEnv *env, jobject thisObject, jobject optionsObject,
    jobjectArray keywordsArray, jobjectArray strategiesArray) {
  StarJsonOptions options = {false, {0, 0, kNULL}};
  if (optionsObject) {
    ParseObjectToJsonOptions(env, optionsObject, &options);
  }

  StarJson *starJson = (StarJson *)malloc(sizeof(StarJson));
  StarJsonInit(starJson, &options);

  jsize count =
      keywordsArray == NULL ? 0 : (*env)->GetArrayLength(env, keywordsArray);
  for (int i = 0; i < count; ++i) {
    jstring keyword =
        (jstring)(*env)->GetObjectArrayElement(env, keywordsArray, i);
    if (keyword) {
      const jchar *buffer = (*env)->GetStringCritical(env, keyword, 0);
      StarJsonAddWord(starJson, (skchar_t *)buffer,
                      (*env)->GetStringLength(env, keyword));
      (*env)->ReleaseStringCritical(env, keyword, buffer);
      (*env)->DeleteLocalRef(env, keyword);
    }
  }

  jsize sCount =
      strategiesArray == NULL
          ? 0
          : (*env)->GetArrayLength(env, strategiesArray);
  for (int i = 0; i < sCount; ++i) {
    jobject strategyObject =
        (*env)->GetObjectArrayElement(env, strategiesArray, i);
    if (!strategyObject) {
      continue;
    }

    jclass strategyClass = (*env)->GetObjectClass(env, strategyObject);

    jmethodID gmMid = (*env)->GetMethodID(
        env, strategyClass, "getMethod",
        "()Lorg/vxwo/free/starword/StarMethod;");
    jobject methodObject =
        (*env)->CallObjectMethod(env, strategyObject, gmMid);

    StarMethod method = {0, 0, kNULL};
    if (methodObject) {
      ParseObjectToMethod(env, methodObject, &method);
    }

    jmethodID gksMid = (*env)->GetMethodID(
        env, strategyClass, "getKeywords", "()[Ljava/lang/String;");
    jobjectArray strategyKeywords =
        (jobjectArray)(*env)->CallObjectMethod(env, strategyObject, gksMid);

    jsize skCount =
        strategyKeywords == NULL
            ? 0
            : (*env)->GetArrayLength(env, strategyKeywords);
    for (int j = 0; j < skCount; ++j) {
      jstring keyword =
          (jstring)(*env)->GetObjectArrayElement(env, strategyKeywords, j);
      if (keyword) {
        const jchar *buffer = (*env)->GetStringCritical(env, keyword, 0);
        StarJsonAddWordWithMethod(starJson, (skchar_t *)buffer,
                                  (*env)->GetStringLength(env, keyword),
                                  &method);
        (*env)->ReleaseStringCritical(env, keyword, buffer);
        (*env)->DeleteLocalRef(env, keyword);
      }
    }

    (*env)->DeleteLocalRef(env, strategyObject);
  }

  StarJsonFinishAdd(starJson);

  return (jlong)starJson;
}

JNIEXPORT void JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starJsonCleanup(
    JNIEnv *env, jobject thisObject, jlong ptr) {
  StarJson *starJson = (StarJson *)ptr;
  StarJsonDestroy(starJson);
  free(starJson);
}

JNIEXPORT jstring JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starJsonProcess(
    JNIEnv *env, jobject thisObject, jlong ptr, jstring content) {
  jsize length = content == NULL ? 0 : (*env)->GetStringLength(env, content);
  if (length < 1) {
    return content;
  }

  skchar_t *buffer = (skchar_t *)malloc((length + 1) * sizeof(skchar_t));
  (*env)->GetStringRegion(env, content, 0, length, (jchar *)buffer);

  StarJson *starJson = (StarJson *)ptr;
  jstring result = StarJsonProcessBuffer(starJson, buffer, length)
                       ? (*env)->NewString(env, (jchar *)buffer, length)
                       : content;
  free(buffer);

  return result;
}

static void ParseObjectToTextOptions(JNIEnv *env, jobject optionsObject,
                                     StarTextOptions *options) {
  jclass optionsClass = (*env)->GetObjectClass(env, optionsObject);

  jmethodID iicMid =
      (*env)->GetMethodID(env, optionsClass, "isIgnoreCase", "()Z");
  options->ignore_case = (*env)->CallBooleanMethod(env, optionsObject, iicMid);

  jmethodID glbMid =
      (*env)->GetMethodID(env, optionsClass, "getLeftBorder", "()I");
  options->left_border = (*env)->CallIntMethod(env, optionsObject, glbMid);

  jmethodID grbMid =
      (*env)->GetMethodID(env, optionsClass, "getRightBorder", "()I");
  options->right_border = (*env)->CallIntMethod(env, optionsObject, grbMid);
}

JNIEXPORT jlong JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starTextCreate(
    JNIEnv *env, jobject thisObject, jobject optionsObject,
    jobjectArray keywordsArray) {
  StarTextOptions options = {false, 0, 0};
  if (optionsObject) {
    ParseObjectToTextOptions(env, optionsObject, &options);
  }

  StarText *starText = (StarText *)malloc(sizeof(StarText));
  StarTextInit(starText, &options);

  jsize count =
      keywordsArray == NULL ? 0 : (*env)->GetArrayLength(env, keywordsArray);
  for (int i = 0; i < count; ++i) {
    jstring keyword =
        (jstring)(*env)->GetObjectArrayElement(env, keywordsArray, i);
    if (keyword) {
      const jchar *buffer = (*env)->GetStringCritical(env, keyword, 0);
      StarTextAddWord(starText, (skchar_t *)buffer,
                      (*env)->GetStringLength(env, keyword));
      (*env)->ReleaseStringCritical(env, keyword, buffer);
      (*env)->DeleteLocalRef(env, keyword);
    }
  }
  StarTextFinishAdd(starText);

  return (jlong)starText;
}

JNIEXPORT void JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starTextCleanup(
    JNIEnv *env, jobject thisObject, jlong ptr) {
  StarText *starText = (StarText *)ptr;
  StarTextDestroy(starText);
  free(starText);
}

JNIEXPORT jstring JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starTextProcess(
    JNIEnv *env, jobject thisObject, jlong ptr, jstring content) {
  jsize length = content == NULL ? 0 : (*env)->GetStringLength(env, content);
  if (length < 1) {
    return content;
  }

  skchar_t *buffer = (skchar_t *)malloc((length + 1) * sizeof(skchar_t));
  (*env)->GetStringRegion(env, content, 0, length, (jchar *)buffer);

  StarText *starText = (StarText *)ptr;
  jstring result = StarTextProcessBuffer(starText, buffer, length)
                       ? (*env)->NewString(env, (jchar *)buffer, length)
                       : content;
  free(buffer);

  return result;
}
