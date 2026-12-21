#pragma GCC visibility push(hidden)
#include <dlfcn.h>
#include <stdio.h>
#pragma GCC visibility pop
#include <jni.h>
#include <stdatomic.h>

typedef jclass (*find_class_fn)(JNIEnv *, const char *);
typedef jobject (*zf_j_fn)(JNIEnv *, jobject, void *, void *);
typedef jobject (*zf_k_fn)(JNIEnv *, jobject, jobjectArray);

static atomic_int g_installed = 0;

static zf_k_fn g_zf_k = NULL;

static jclass g_cls_capture_result = NULL;
static jmethodID g_mid_cr_get = NULL;
static jobject g_key_focal_length = NULL;
static jobject g_key_zoom_ratio = NULL;

static jclass g_cls_float = NULL;
static jmethodID g_mid_float_value = NULL;
static jmethodID g_mid_float_value_of = NULL;

static jclass g_cls_da = NULL;
static jfieldID g_fid_da_b = NULL;
static jfieldID g_fid_da_k = NULL;
static jfieldID g_fid_db_a = NULL;
static jmethodID g_mid_vfb_u = NULL;

static jobject g_bool_true = NULL;
static jobject g_bool_false = NULL;

static void clear_exc(JNIEnv *env) {
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
    }
}

static jobject to_global_ref(JNIEnv *env, jobject obj) {
    if (!obj) {
        return NULL;
    }
    jobject g = (*env)->NewGlobalRef(env, obj);
    clear_exc(env);
    return g;
}

static float calc_focal35(JNIEnv *env, jobject cr) {
    if (!cr || !g_mid_cr_get || !g_key_focal_length || !g_cls_float || !g_mid_float_value) {
        return 0.0f;
    }

    jobject fl_obj = (*env)->CallObjectMethod(env, cr, g_mid_cr_get, g_key_focal_length);
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        return 0.0f;
    }
    if (!fl_obj || !(*env)->IsInstanceOf(env, fl_obj, g_cls_float)) {
        return 0.0f;
    }
    float fl = (*env)->CallFloatMethod(env, fl_obj, g_mid_float_value);
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        return 0.0f;
    }
    if (!(fl > 0.0f)) {
        return 0.0f;
    }

    float z = 1.0f;
    if (g_key_zoom_ratio) {
        jobject z_obj = (*env)->CallObjectMethod(env, cr, g_mid_cr_get, g_key_zoom_ratio);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            z_obj = NULL;
        }
        if (z_obj && (*env)->IsInstanceOf(env, z_obj, g_cls_float)) {
            float zv = (*env)->CallFloatMethod(env, z_obj, g_mid_float_value);
            if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionClear(env);
            } else if (zv > 0.0f) {
                z = zv;
            }
        }
    }

    /* Xiaomi MIX 4 (odin) optical table:
     *   UW   1.72mm -> 13mm eq   (SAT < 0.99x uses 24mm * z)
     *   Front 3.14mm -> 26mm eq
     *   Main 6.55mm -> 24mm eq
     *   Tele 11.60mm -> 120mm eq (SAT >= 4.5x uses 24mm * z)
     */
    float f35;
    if (fl < 2.5f) {
        f35 = (z < 0.99f) ? (24.0f * z) : (13.0f * z);
    } else if (fl < 5.0f) {
        f35 = 26.0f * z;
    } else if (fl < 9.0f) {
        f35 = 24.0f * z;
    } else {
        f35 = (z >= 4.5f) ? (24.0f * z) : (120.0f * z);
    }

    return (f35 >= 1.0f) ? f35 : 0.0f;
}

static jobject find_arg_instance(JNIEnv *env, jobjectArray args, jclass cls) {
    if (!args || !cls) {
        return NULL;
    }
    jsize n = (*env)->GetArrayLength(env, args);
    clear_exc(env);
    for (jsize i = 0; i < n; i++) {
        jobject elem = (*env)->GetObjectArrayElement(env, args, i);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            continue;
        }
        if (elem && (*env)->IsInstanceOf(env, elem, cls)) {
            return elem;
        }
        if (elem) {
            (*env)->DeleteLocalRef(env, elem);
        }
    }
    return NULL;
}

static jobject hook_q0_c(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }
    if ((*env)->PushLocalFrame(env, 32) < 0) {
        clear_exc(env);
        return NULL;
    }

    jobject orig = NULL;
    if (g_zf_k && backup) {
        orig = g_zf_k(env, backup, args);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            orig = NULL;
        }
    }

    if (orig && g_cls_float && g_mid_float_value && (*env)->IsInstanceOf(env, orig, g_cls_float)) {
        float ov = (*env)->CallFloatMethod(env, orig, g_mid_float_value);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
        } else if (ov > 0.0f) {
            return (*env)->PopLocalFrame(env, orig);
        }
    }

    jobject cr = find_arg_instance(env, args, g_cls_capture_result);
    float f = cr ? calc_focal35(env, cr) : 0.0f;
    if (f > 0.0f && g_cls_float && g_mid_float_value_of) {
        jobject boxed = (*env)->CallStaticObjectMethod(env, g_cls_float, g_mid_float_value_of, f);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            boxed = NULL;
        }
        if (boxed) {
            return (*env)->PopLocalFrame(env, boxed);
        }
    }

    return (*env)->PopLocalFrame(env, orig);
}

static jobject hook_da_d(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }
    if ((*env)->PushLocalFrame(env, 32) < 0) {
        clear_exc(env);
        return NULL;
    }

    jobject orig = NULL;
    if (g_zf_k && backup) {
        orig = g_zf_k(env, backup, args);
        if ((*env)->ExceptionCheck(env)) {
            return (*env)->PopLocalFrame(env, NULL);
        }
    }

    jobject self = find_arg_instance(env, args, g_cls_da);
    if (self && g_fid_da_b && g_fid_da_k && g_fid_db_a && g_mid_vfb_u) {
        jobject exif = (*env)->GetObjectField(env, self, g_fid_da_b);
        clear_exc(env);
        jobject holder = (*env)->GetObjectField(env, self, g_fid_da_k);
        clear_exc(env);
        jobject cr = holder ? (*env)->GetObjectField(env, holder, g_fid_db_a) : NULL;
        clear_exc(env);

        if (exif && cr) {
            float f = calc_focal35(env, cr);
            int f_int = (int)(f + 0.5f);
            if (f_int > 0) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", f_int);
                jstring k = (*env)->NewStringUTF(env, "FocalLengthIn35mmFilm");
                jstring v = (*env)->NewStringUTF(env, buf);
                if (k && v) {
                    (*env)->CallVoidMethod(env, exif, g_mid_vfb_u, k, v);
                }
                clear_exc(env);
            }
        }
    }

    return (*env)->PopLocalFrame(env, orig);
}

static jobject hook_h_i4(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }
    if (!g_bool_true || !g_bool_false) {
        if (g_zf_k && backup) {
            jobject orig = g_zf_k(env, backup, args);
            clear_exc(env);
            return orig;
        }
        return NULL;
    }
    if ((*env)->PushLocalFrame(env, 16) < 0) {
        clear_exc(env);
        return g_bool_false;
    }

    jobject arg0 = NULL;
    if (args) {
        jsize n = (*env)->GetArrayLength(env, args);
        clear_exc(env);
        if (n >= 1) {
            arg0 = (*env)->GetObjectArrayElement(env, args, 0);
            clear_exc(env);
        }
    }

    return (*env)->PopLocalFrame(env, arg0 ? g_bool_true : g_bool_false);
}

static jobject hook_t_m(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    (void)env;
    (void)backup;
    (void)args;
    return NULL;
}

__attribute__((section(".text.entry")))
void f35(JNIEnv *env, find_class_fn find_class, zf_j_fn zf_j) {
    if (!env || !find_class || !zf_j) {
        return;
    }
    if (atomic_exchange(&g_installed, 1) != 0) {
        return;
    }

    void *qh = dlopen("/vendor/framework/qcos/libqcoshook.so", RTLD_NOW | RTLD_NOLOAD);
    if (!qh) {
        qh = dlopen("libqcoshook.so", RTLD_NOW | RTLD_NOLOAD);
    }
    g_zf_k = (zf_k_fn)dlsym(qh ? qh : RTLD_DEFAULT, "zf_k");
    if (!g_zf_k) {
        return;
    }

    if ((*env)->PushLocalFrame(env, 64) < 0) {
        clear_exc(env);
        return;
    }

    jclass cls_cr = (*env)->FindClass(env, "android/hardware/camera2/CaptureResult");
    clear_exc(env);
    jclass cls_fl = (*env)->FindClass(env, "java/lang/Float");
    clear_exc(env);
    if (!cls_cr || !cls_fl) {
        (*env)->PopLocalFrame(env, NULL);
        return;
    }

    g_cls_capture_result = (jclass)to_global_ref(env, cls_cr);
    g_mid_cr_get = (*env)->GetMethodID(
        env, cls_cr, "get",
        "(Landroid/hardware/camera2/CaptureResult$Key;)Ljava/lang/Object;");
    clear_exc(env);

    jfieldID fid_fl = (*env)->GetStaticFieldID(
        env, cls_cr, "LENS_FOCAL_LENGTH",
        "Landroid/hardware/camera2/CaptureResult$Key;");
    clear_exc(env);
    if (fid_fl) {
        g_key_focal_length = to_global_ref(env, (*env)->GetStaticObjectField(env, cls_cr, fid_fl));
    }

    jfieldID fid_zr = (*env)->GetStaticFieldID(
        env, cls_cr, "CONTROL_ZOOM_RATIO",
        "Landroid/hardware/camera2/CaptureResult$Key;");
    clear_exc(env);
    if (fid_zr) {
        g_key_zoom_ratio = to_global_ref(env, (*env)->GetStaticObjectField(env, cls_cr, fid_zr));
    }

    g_cls_float = (jclass)to_global_ref(env, cls_fl);
    g_mid_float_value = (*env)->GetMethodID(env, cls_fl, "floatValue", "()F");
    clear_exc(env);
    g_mid_float_value_of = (*env)->GetStaticMethodID(env, cls_fl, "valueOf", "(F)Ljava/lang/Float;");
    clear_exc(env);

    if (!g_cls_capture_result || !g_mid_cr_get || !g_key_focal_length ||
        !g_cls_float || !g_mid_float_value || !g_mid_float_value_of) {
        (*env)->PopLocalFrame(env, NULL);
        return;
    }

    jclass cls_q0 = find_class(env, "l9.q0");
    clear_exc(env);
    if (cls_q0) {
        jmethodID mid_q0_c = (*env)->GetStaticMethodID(
            env, cls_q0, "c", "(Landroid/hardware/camera2/CaptureResult;)F");
        clear_exc(env);
        if (mid_q0_c) {
            jobject ref_q0_c = (*env)->ToReflectedMethod(env, cls_q0, mid_q0_c, JNI_TRUE);
            clear_exc(env);
            if (ref_q0_c) {
                (void)zf_j(env, ref_q0_c, (void *)hook_q0_c, NULL);
                clear_exc(env);
            }
        }
    }

    jclass cls_da = find_class(env, "l7.d$a");
    clear_exc(env);
    jclass cls_db = find_class(env, "l7.d$b");
    clear_exc(env);
    jclass cls_vfb = find_class(env, "vf.b");
    clear_exc(env);

    if (cls_da && cls_db && cls_vfb) {
        g_cls_da = (jclass)to_global_ref(env, cls_da);
        g_fid_da_b = (*env)->GetFieldID(env, cls_da, "b", "Lvf/b;");
        clear_exc(env);
        g_fid_da_k = (*env)->GetFieldID(env, cls_da, "k", "Ll7/d$b;");
        clear_exc(env);
        g_fid_db_a = (*env)->GetFieldID(
            env, cls_db, "a", "Landroid/hardware/camera2/CaptureResult;");
        clear_exc(env);
        g_mid_vfb_u = (*env)->GetMethodID(
            env, cls_vfb, "U", "(Ljava/lang/String;Ljava/lang/String;)V");
        clear_exc(env);

        if (g_cls_da && g_fid_da_b && g_fid_da_k && g_fid_db_a && g_mid_vfb_u) {
            jmethodID mid_da_d = (*env)->GetMethodID(env, cls_da, "d", "()V");
            clear_exc(env);
            if (mid_da_d) {
                jobject ref_da_d = (*env)->ToReflectedMethod(env, cls_da, mid_da_d, JNI_FALSE);
                clear_exc(env);
                if (ref_da_d) {
                    (void)zf_j(env, ref_da_d, (void *)hook_da_d, NULL);
                    clear_exc(env);
                }
            }
        }
    }

    jclass cls_bool = (*env)->FindClass(env, "java/lang/Boolean");
    clear_exc(env);
    if (cls_bool) {
        jfieldID fid_true = (*env)->GetStaticFieldID(env, cls_bool, "TRUE", "Ljava/lang/Boolean;");
        clear_exc(env);
        jfieldID fid_false = (*env)->GetStaticFieldID(env, cls_bool, "FALSE", "Ljava/lang/Boolean;");
        clear_exc(env);
        if (fid_true) {
            jobject b_true = (*env)->GetStaticObjectField(env, cls_bool, fid_true);
            clear_exc(env);
            g_bool_true = to_global_ref(env, b_true);
        }
        if (fid_false) {
            jobject b_false = (*env)->GetStaticObjectField(env, cls_bool, fid_false);
            clear_exc(env);
            g_bool_false = to_global_ref(env, b_false);
        }
    }

    if (g_bool_true && g_bool_false) {
        jclass cls_h = find_class(env, "l9.h");
        clear_exc(env);
        if (cls_h) {
            jmethodID mid_h_i4 = (*env)->GetStaticMethodID(env, cls_h, "I4", "(Ll9/g;)Z");
            clear_exc(env);
            if (mid_h_i4) {
                jobject ref_h_i4 = (*env)->ToReflectedMethod(env, cls_h, mid_h_i4, JNI_TRUE);
                clear_exc(env);
                if (ref_h_i4) {
                    (void)zf_j(env, ref_h_i4, (void *)hook_h_i4, NULL);
                    clear_exc(env);
                }
            }
        }
    }

    jclass cls_t = find_class(env, "r2.T");
    clear_exc(env);
    if (cls_t) {
        jmethodID mid_t_m = (*env)->GetStaticMethodID(env, cls_t, "m", "(Ljava/util/ArrayList;)V");
        clear_exc(env);
        if (mid_t_m) {
            jobject ref_t_m = (*env)->ToReflectedMethod(env, cls_t, mid_t_m, JNI_TRUE);
            clear_exc(env);
            if (ref_t_m) {
                (void)zf_j(env, ref_t_m, (void *)hook_t_m, NULL);
                clear_exc(env);
            }
        }
    }

    (*env)->PopLocalFrame(env, NULL);
}
