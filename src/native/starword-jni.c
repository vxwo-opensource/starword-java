#include <jni.h>

#include <stdint.h>
#include <stdlib.h>

#include "core/src/star_base.h"
#include "core/src/star_json.h"
#include "core/src/star_text.h"

static void ThrowException(JNIEnv *env, const char *className,
                           const char *message) {
  jclass exceptionClass = (*env)->FindClass(env, className);
  if (exceptionClass == NULL) {
    return;
  }
  (*env)->ThrowNew(env, exceptionClass, message);
  (*env)->DeleteLocalRef(env, exceptionClass);
}

static void ThrowStarError(JNIEnv *env, const StarError *error) {
  const char *className = "java/lang/IllegalStateException";
  const char *message = "native error";
  if (error != NULL) {
    if (error->message != NULL) {
      message = error->message;
    }
    switch (error->code) {
    case kStarErrorOutOfMemory:
      className = "java/lang/OutOfMemoryError";
      break;
    case kStarErrorInvalidArgument:
    case kStarErrorLimitExceeded:
      className = "java/lang/IllegalArgumentException";
      break;
    case kStarErrorInvalidState:
    case kStarErrorInternal:
    case kStarErrorNone:
      break;
    }
  }
  ThrowException(env, className, message);
}

static skchar_t *AllocateBuffer(JNIEnv *env, jsize length) {
  if ((size_t)length + 1 > SIZE_MAX / sizeof(skchar_t)) {
    ThrowException(env, "java/lang/OutOfMemoryError", "allocate buffer failed");
    return NULL;
  }
  skchar_t *buffer =
      (skchar_t *)malloc(((size_t)length + 1) * sizeof(skchar_t));
  if (buffer == NULL) {
    ThrowException(env, "java/lang/OutOfMemoryError", "allocate buffer failed");
  }
  return buffer;
}

static bool ParseObjectToMethod(JNIEnv *env, jobject methodObject,
                                StarMethod *method) {
  jclass methodClass = (*env)->GetObjectClass(env, methodObject);
  if (methodClass == NULL) {
    return false;
  }

  jmethodID glbMid =
      (*env)->GetMethodID(env, methodClass, "getLeftBorder", "()I");
  if (glbMid == NULL) {
    (*env)->DeleteLocalRef(env, methodClass);
    return false;
  }
  method->left_border = (*env)->CallIntMethod(env, methodObject, glbMid);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->DeleteLocalRef(env, methodClass);
    return false;
  }

  jmethodID grbMid =
      (*env)->GetMethodID(env, methodClass, "getRightBorder", "()I");
  if (grbMid == NULL) {
    (*env)->DeleteLocalRef(env, methodClass);
    return false;
  }
  method->right_border = (*env)->CallIntMethod(env, methodObject, grbMid);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->DeleteLocalRef(env, methodClass);
    return false;
  }

  jmethodID glbcMid =
      (*env)->GetMethodID(env, methodClass, "getRightBorderChar", "()C");
  if (glbcMid == NULL) {
    (*env)->DeleteLocalRef(env, methodClass);
    return false;
  }
  method->right_border_char =
      (*env)->CallCharMethod(env, methodObject, glbcMid);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->DeleteLocalRef(env, methodClass);
    return false;
  }

  (*env)->DeleteLocalRef(env, methodClass);
  return true;
}

JNIEXPORT jstring JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starProcess(
    JNIEnv *env, jobject thisObject, jobject methodObject, jstring content) {
  StarMethod method = {0, 0, kNULL};
  if (methodObject) {
    if (!ParseObjectToMethod(env, methodObject, &method)) {
      return NULL;
    }
  }

  jsize length = content == NULL ? 0 : (*env)->GetStringLength(env, content);
  if (length < 1) {
    return content;
  }

  skchar_t *buffer = AllocateBuffer(env, length);
  if (buffer == NULL) {
    return NULL;
  }
  (*env)->GetStringRegion(env, content, 0, length, (jchar *)buffer);

  jstring result = StarBaseProcessBuffer(buffer, length, &method)
                       ? (*env)->NewString(env, (jchar *)buffer, length)
                       : content;
  free(buffer);

  return result;
}

static bool ParseObjectToJsonOptions(JNIEnv *env, jobject optionsObject,
                                     StarJsonOptions *options) {
  jclass optionsClass = (*env)->GetObjectClass(env, optionsObject);
  if (optionsClass == NULL) {
    return false;
  }

  jmethodID iicMid =
      (*env)->GetMethodID(env, optionsClass, "isIgnoreCase", "()Z");
  if (iicMid == NULL) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }
  options->ignore_case = (*env)->CallBooleanMethod(env, optionsObject, iicMid);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }

  jmethodID gmMid = (*env)->GetMethodID(
      env, optionsClass, "getMethod", "()Lorg/vxwo/free/starword/StarMethod;");
  if (gmMid == NULL) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }
  jobject methodObject = (*env)->CallObjectMethod(env, optionsObject, gmMid);
  if ((*env)->ExceptionCheck(env)) {
    if (methodObject) {
      (*env)->DeleteLocalRef(env, methodObject);
    }
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }
  if (methodObject) {
    bool parsed = ParseObjectToMethod(env, methodObject, &options->method);
    (*env)->DeleteLocalRef(env, methodObject);
    if (!parsed) {
      (*env)->DeleteLocalRef(env, optionsClass);
      return false;
    }
  }
  (*env)->DeleteLocalRef(env, optionsClass);
  return true;
}

static void DestroyJson(StarJson *starJson) {
  StarJsonDestroy(starJson);
  free(starJson);
}

static jlong ThrowJsonError(JNIEnv *env, StarJson *starJson) {
  ThrowStarError(env, StarJsonGetError(starJson));
  DestroyJson(starJson);
  return 0;
}

JNIEXPORT jlong JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starJsonCreate(
    JNIEnv *env, jobject thisObject, jobject optionsObject,
    jobjectArray keywordsArray, jobjectArray strategiesArray) {
  StarJsonOptions options = {false, {0, 0, kNULL}};
  if (optionsObject) {
    if (!ParseObjectToJsonOptions(env, optionsObject, &options)) {
      return 0;
    }
  }

  StarJson *starJson = (StarJson *)malloc(sizeof(StarJson));
  if (starJson == NULL) {
    ThrowException(env, "java/lang/OutOfMemoryError",
                   "allocate json engine failed");
    return 0;
  }
  if (!StarJsonInit(starJson, &options)) {
    return ThrowJsonError(env, starJson);
  }

  jsize count =
      keywordsArray == NULL ? 0 : (*env)->GetArrayLength(env, keywordsArray);
  for (int i = 0; i < count; ++i) {
    jstring keyword =
        (jstring)(*env)->GetObjectArrayElement(env, keywordsArray, i);
    if (keyword) {
      jsize keywordLength = (*env)->GetStringLength(env, keyword);
      const jchar *buffer = (*env)->GetStringCritical(env, keyword, 0);
      if (buffer == NULL) {
        (*env)->DeleteLocalRef(env, keyword);
        if (!(*env)->ExceptionCheck(env)) {
          ThrowException(env, "java/lang/OutOfMemoryError",
                         "get keyword string failed");
        }
        DestroyJson(starJson);
        return 0;
      }
      bool added =
          StarJsonAddWord(starJson, (skchar_t *)buffer, keywordLength);
      (*env)->ReleaseStringCritical(env, keyword, buffer);
      (*env)->DeleteLocalRef(env, keyword);
      if (!added) {
        return ThrowJsonError(env, starJson);
      }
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
    if (strategyClass == NULL) {
      (*env)->DeleteLocalRef(env, strategyObject);
      DestroyJson(starJson);
      return 0;
    }

    jmethodID gmMid = (*env)->GetMethodID(
        env, strategyClass, "getMethod",
        "()Lorg/vxwo/free/starword/StarMethod;");
    if (gmMid == NULL) {
      (*env)->DeleteLocalRef(env, strategyClass);
      (*env)->DeleteLocalRef(env, strategyObject);
      DestroyJson(starJson);
      return 0;
    }
    jobject methodObject =
        (*env)->CallObjectMethod(env, strategyObject, gmMid);
    if ((*env)->ExceptionCheck(env)) {
      if (methodObject) {
        (*env)->DeleteLocalRef(env, methodObject);
      }
      (*env)->DeleteLocalRef(env, strategyClass);
      (*env)->DeleteLocalRef(env, strategyObject);
      DestroyJson(starJson);
      return 0;
    }

    StarMethod method = {0, 0, kNULL};
    if (methodObject) {
      bool parsed = ParseObjectToMethod(env, methodObject, &method);
      (*env)->DeleteLocalRef(env, methodObject);
      if (!parsed) {
        (*env)->DeleteLocalRef(env, strategyClass);
        (*env)->DeleteLocalRef(env, strategyObject);
        DestroyJson(starJson);
        return 0;
      }
    }

    jmethodID gksMid = (*env)->GetMethodID(
        env, strategyClass, "getKeywords", "()[Ljava/lang/String;");
    if (gksMid == NULL) {
      (*env)->DeleteLocalRef(env, strategyClass);
      (*env)->DeleteLocalRef(env, strategyObject);
      DestroyJson(starJson);
      return 0;
    }
    jobjectArray strategyKeywords =
        (jobjectArray)(*env)->CallObjectMethod(env, strategyObject, gksMid);
    if ((*env)->ExceptionCheck(env)) {
      if (strategyKeywords) {
        (*env)->DeleteLocalRef(env, strategyKeywords);
      }
      (*env)->DeleteLocalRef(env, strategyClass);
      (*env)->DeleteLocalRef(env, strategyObject);
      DestroyJson(starJson);
      return 0;
    }

    jsize skCount =
        strategyKeywords == NULL
            ? 0
            : (*env)->GetArrayLength(env, strategyKeywords);
    for (int j = 0; j < skCount; ++j) {
      jstring keyword =
          (jstring)(*env)->GetObjectArrayElement(env, strategyKeywords, j);
      if (keyword) {
        jsize keywordLength = (*env)->GetStringLength(env, keyword);
        const jchar *buffer = (*env)->GetStringCritical(env, keyword, 0);
        if (buffer == NULL) {
          (*env)->DeleteLocalRef(env, keyword);
          if (!(*env)->ExceptionCheck(env)) {
            ThrowException(env, "java/lang/OutOfMemoryError",
                           "get keyword string failed");
          }
          DestroyJson(starJson);
          return 0;
        }
        bool added = StarJsonAddWordWithMethod(
            starJson, (skchar_t *)buffer, keywordLength, &method);
        (*env)->ReleaseStringCritical(env, keyword, buffer);
        (*env)->DeleteLocalRef(env, keyword);
        if (!added) {
          return ThrowJsonError(env, starJson);
        }
      }
    }

    if (strategyKeywords) {
      (*env)->DeleteLocalRef(env, strategyKeywords);
    }
    (*env)->DeleteLocalRef(env, strategyClass);
    (*env)->DeleteLocalRef(env, strategyObject);
  }

  if (!StarJsonFinishAdd(starJson)) {
    return ThrowJsonError(env, starJson);
  }

  return (jlong)starJson;
}

JNIEXPORT void JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starJsonCleanup(
    JNIEnv *env, jobject thisObject, jlong ptr) {
  StarJson *starJson = (StarJson *)ptr;
  if (starJson == NULL) {
    return;
  }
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

  skchar_t *buffer = AllocateBuffer(env, length);
  if (buffer == NULL) {
    return NULL;
  }
  (*env)->GetStringRegion(env, content, 0, length, (jchar *)buffer);

  StarJson *starJson = (StarJson *)ptr;
  jstring result = StarJsonProcessBuffer(starJson, buffer, length)
                       ? (*env)->NewString(env, (jchar *)buffer, length)
                       : content;
  free(buffer);

  return result;
}

static bool ParseObjectToTextOptions(JNIEnv *env, jobject optionsObject,
                                     StarTextOptions *options) {
  jclass optionsClass = (*env)->GetObjectClass(env, optionsObject);
  if (optionsClass == NULL) {
    return false;
  }

  jmethodID iicMid =
      (*env)->GetMethodID(env, optionsClass, "isIgnoreCase", "()Z");
  if (iicMid == NULL) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }
  options->ignore_case = (*env)->CallBooleanMethod(env, optionsObject, iicMid);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }

  jmethodID glbMid =
      (*env)->GetMethodID(env, optionsClass, "getLeftBorder", "()I");
  if (glbMid == NULL) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }
  options->left_border = (*env)->CallIntMethod(env, optionsObject, glbMid);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }

  jmethodID grbMid =
      (*env)->GetMethodID(env, optionsClass, "getRightBorder", "()I");
  if (grbMid == NULL) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }
  options->right_border = (*env)->CallIntMethod(env, optionsObject, grbMid);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->DeleteLocalRef(env, optionsClass);
    return false;
  }

  (*env)->DeleteLocalRef(env, optionsClass);
  return true;
}

static void DestroyText(StarText *starText) {
  StarTextDestroy(starText);
  free(starText);
}

static jlong ThrowTextError(JNIEnv *env, StarText *starText) {
  ThrowStarError(env, StarTextGetError(starText));
  DestroyText(starText);
  return 0;
}

JNIEXPORT jlong JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starTextCreate(
    JNIEnv *env, jobject thisObject, jobject optionsObject,
    jobjectArray keywordsArray) {
  StarTextOptions options = {false, 0, 0};
  if (optionsObject) {
    if (!ParseObjectToTextOptions(env, optionsObject, &options)) {
      return 0;
    }
  }

  StarText *starText = (StarText *)malloc(sizeof(StarText));
  if (starText == NULL) {
    ThrowException(env, "java/lang/OutOfMemoryError",
                   "allocate text engine failed");
    return 0;
  }
  StarTextInit(starText, &options);

  jsize count =
      keywordsArray == NULL ? 0 : (*env)->GetArrayLength(env, keywordsArray);
  for (int i = 0; i < count; ++i) {
    jstring keyword =
        (jstring)(*env)->GetObjectArrayElement(env, keywordsArray, i);
    if (keyword) {
      jsize keywordLength = (*env)->GetStringLength(env, keyword);
      const jchar *buffer = (*env)->GetStringCritical(env, keyword, 0);
      if (buffer == NULL) {
        (*env)->DeleteLocalRef(env, keyword);
        if (!(*env)->ExceptionCheck(env)) {
          ThrowException(env, "java/lang/OutOfMemoryError",
                         "get keyword string failed");
        }
        DestroyText(starText);
        return 0;
      }
      bool added =
          StarTextAddWord(starText, (skchar_t *)buffer, keywordLength);
      (*env)->ReleaseStringCritical(env, keyword, buffer);
      (*env)->DeleteLocalRef(env, keyword);
      if (!added) {
        return ThrowTextError(env, starText);
      }
    }
  }
  if (!StarTextFinishAdd(starText)) {
    return ThrowTextError(env, starText);
  }

  return (jlong)starText;
}

JNIEXPORT void JNICALL
Java_org_vxwo_free_starword_internal_NativeEngine_starTextCleanup(
    JNIEnv *env, jobject thisObject, jlong ptr) {
  StarText *starText = (StarText *)ptr;
  if (starText == NULL) {
    return;
  }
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

  skchar_t *buffer = AllocateBuffer(env, length);
  if (buffer == NULL) {
    return NULL;
  }
  (*env)->GetStringRegion(env, content, 0, length, (jchar *)buffer);

  StarText *starText = (StarText *)ptr;
  jstring result = StarTextProcessBuffer(starText, buffer, length)
                       ? (*env)->NewString(env, (jchar *)buffer, length)
                       : content;
  free(buffer);

  return result;
}
