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

static jclass g_cls_sh_s = NULL;
static jfieldID g_fid_shs_d = NULL;
static jfieldID g_fid_shf_h = NULL;
static jfieldID g_fid_shf_j = NULL;
static jfieldID g_fid_shf_k = NULL;
static jfieldID g_fid_n3ba_a = NULL;
static jclass g_cls_al = NULL;
static jmethodID g_mid_al_init = NULL;
static jmethodID g_mid_al_size = NULL;
static jmethodID g_mid_al_get = NULL;
static jmethodID g_mid_al_add = NULL;
static jmethodID g_mid_al_set = NULL;
static jclass g_cls_string = NULL;
static jmethodID g_mid_str_len = NULL;
static jclass g_cls_ec = NULL;
static jmethodID g_mid_ec_u = NULL;
static jmethodID g_mid_ec_c = NULL;
static jfieldID g_fid_ec_z = NULL;
static jfieldID g_fid_mug_b = NULL;
static jfieldID g_fid_mug_c = NULL;
static jfieldID g_fid_mug_d = NULL;
static jfieldID g_fid_mug_e = NULL;
static jfieldID g_fid_mug_f = NULL;
static jfieldID g_fid_mug_g = NULL;
static jfieldID g_fid_mug_h = NULL;
static jfieldID g_fid_mug_i = NULL;
static jfieldID g_fid_mug_j = NULL;
static jfieldID g_fid_shs_b = NULL;
static jfieldID g_fid_sha_f = NULL;
static jmethodID g_mid_al_clear = NULL;
static atomic_uint g_cleared_cnt = 0;
static atomic_uint g_split_cnt = 0;

/* v1.9.1 front-camera fixes */
static jclass g_cls_m6n = NULL;
static jfieldID g_fid_m6n_i = NULL;
static jfieldID g_fid_m6n_A = NULL;
static jclass g_cls_size = NULL;
static jmethodID g_mid_size_init = NULL;
static jmethodID g_mid_size_w = NULL;
static jmethodID g_mid_size_h = NULL;

static jclass g_cls_img = NULL;
static jmethodID g_mid_img_w = NULL;
static jmethodID g_mid_img_h = NULL;
static jmethodID g_mid_img_planes = NULL;
static jmethodID g_mid_plane_buf = NULL;
static jmethodID g_mid_plane_pstride = NULL;

static jclass g_cls_vhe = NULL;
static jmethodID g_mid_vhe_size = NULL;
static jmethodID g_mid_vhe_b = NULL;
static jmethodID g_mid_xpa_bb = NULL;

static jclass g_cls_datad = NULL;
static jfieldID g_fid_datad_r = NULL;

static jmethodID g_mid_shs_f = NULL;
static jfieldID g_fid_n3ba_e = NULL;
static jclass g_cls_sif = NULL;
static jmethodID g_mid_sif_d = NULL;
static jmethodID g_mid_o3b_a = NULL;
static jfieldID g_fid_o3b_k = NULL;
static jclass g_cls_global = NULL;
static jmethodID g_mid_global_ctx = NULL;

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

static const char *find_substr(const char *s, const char *sub) {
    if (!s || !sub) {
        return NULL;
    }
    if (sub[0] == '\0') {
        return s;
    }
    for (const char *p = s; *p != '\0'; p++) {
        const char *a = p;
        const char *b = sub;
        while (*a != '\0' && *b != '\0' && *a == *b) {
            a++;
            b++;
        }
        if (*b == '\0') {
            return p;
        }
    }
    return NULL;
}

static int has_substr(const char *s, const char *sub) {
    return find_substr(s, sub) != NULL;
}

static int str_eq(const char *a, const char *b) {
    if (!a || !b) {
        return 0;
    }
    while (*a != '\0' && *b != '\0') {
        if (*a != *b) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

static int list_has_palette_script(JNIEnv *env, jobject list, jint sz) {
    int found = 0;
    for (jint i = 0; i < sz; i++) {
        jobject elem = (*env)->CallObjectMethod(env, list, g_mid_al_get, i);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            break;
        }
        if (elem && (*env)->IsInstanceOf(env, elem, g_cls_string)) {
            const char *utf = (*env)->GetStringUTFChars(env, (jstring)elem, NULL);
            if (utf) {
                if (has_substr(utf, "StyleAdjustEffect") ||
                    has_substr(utf, "BlackMistEffect") ||
                    has_substr(utf, "WhiteMistEffect")) {
                    found = 1;
                }
                (*env)->ReleaseStringUTFChars(env, (jstring)elem, utf);
            }
            clear_exc(env);
        }
        if (elem) {
            (*env)->DeleteLocalRef(env, elem);
        }
        if (found) {
            break;
        }
    }
    return found;
}

static jobject hook_l7t_a(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }

    if ((*env)->PushLocalFrame(env, 24) >= 0) {
        jobject task = find_arg_instance(env, args, g_cls_sh_s);
        if (task) {
            jobject sha = (*env)->GetObjectField(env, task, g_fid_shs_b);
            clear_exc(env);
            jint ptype = sha ? (*env)->GetIntField(env, sha, g_fid_sha_f) : -1;
            clear_exc(env);
            if (ptype != -1) {
                jobject shf = (*env)->GetObjectField(env, task, g_fid_shs_d);
                clear_exc(env);
                if (shf) {
                    jobject list = (*env)->GetObjectField(env, shf, g_fid_shf_j);
                    clear_exc(env);
                    jint sz = 0;
                    if (list) {
                        sz = (*env)->CallIntMethod(env, list, g_mid_al_size);
                        if ((*env)->ExceptionCheck(env)) {
                            (*env)->ExceptionClear(env);
                            sz = 0;
                        }
                    }
                    if (list && sz > 0 && list_has_palette_script(env, list, sz)) {
                        (*env)->CallVoidMethod(env, list, g_mid_al_clear);
                        clear_exc(env);
                        jobject kobj = (*env)->GetObjectField(env, shf, g_fid_shf_k);
                        clear_exc(env);
                        if (kobj) {
                            jobject cur = (*env)->GetObjectField(env, kobj, g_fid_n3ba_a);
                            clear_exc(env);
                            if (cur && (*env)->IsInstanceOf(env, cur, g_cls_string)) {
                                const char *utf = (*env)->GetStringUTFChars(env, (jstring)cur, NULL);
                                int is_palette = 0;
                                if (utf) {
                                    is_palette = str_eq(utf, "palette");
                                    (*env)->ReleaseStringUTFChars(env, (jstring)cur, utf);
                                }
                                clear_exc(env);
                                if (is_palette) {
                                    jstring empty = (*env)->NewStringUTF(env, "");
                                    clear_exc(env);
                                    if (empty) {
                                        (*env)->SetObjectField(env, kobj, g_fid_n3ba_a, empty);
                                        clear_exc(env);
                                    }
                                }
                            }
                        }
                        atomic_fetch_add(&g_cleared_cnt, 1);
                    }
                }
            }
        }
        (*env)->PopLocalFrame(env, NULL);
    } else {
        clear_exc(env);
    }

    if (g_zf_k && backup) {
        return g_zf_k(env, backup, args);
    }
    return NULL;
}

static jobject hook_s7a_h(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }

    if ((*env)->PushLocalFrame(env, 32) >= 0) {
        jobject task = find_arg_instance(env, args, g_cls_sh_s);
        jobject shf = task ? (*env)->GetObjectField(env, task, g_fid_shs_d) : NULL;
        clear_exc(env);
        jobject list = shf ? (*env)->GetObjectField(env, shf, g_fid_shf_j) : NULL;
        clear_exc(env);

        if (list) {
            jint sz = (*env)->CallIntMethod(env, list, g_mid_al_size);
            if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionClear(env);
                sz = 0;
            }
            if (sz == 1) {
                jobject elem0 = (*env)->CallObjectMethod(env, list, g_mid_al_get, 0);
                if ((*env)->ExceptionCheck(env)) {
                    (*env)->ExceptionClear(env);
                    elem0 = NULL;
                }
                if (elem0 && (*env)->IsInstanceOf(env, elem0, g_cls_string)) {
                    const char *utf = (*env)->GetStringUTFChars(env, (jstring)elem0, NULL);
                    if (utf) {
                        if (find_substr(utf, "CubeLutEffect")) {
                            const char *s1 = find_substr(utf, "@StyleAdjustEffect");
                            const char *s2 = find_substr(utf, "@BlackMistEffect");
                            const char *s3 = find_substr(utf, "@WhiteMistEffect");
                            const char *split = s1;
                            if (s2 && (!split || s2 < split)) {
                                split = s2;
                            }
                            if (s3 && (!split || s3 < split)) {
                                split = s3;
                            }
                            if (split && split > utf) {
                                size_t plen = (size_t)(split - utf);
                                while (plen > 0 && utf[plen - 1] == '@') {
                                    plen--;
                                }
                                if (plen > 0 && plen < 1024) {
                                    char prefix[1024];
                                    for (size_t i = 0; i < plen; i++) {
                                        prefix[i] = utf[i];
                                        asm volatile("" : "+r"(i));
                                    }
                                    prefix[plen] = '\0';
                                    jstring jp = (*env)->NewStringUTF(env, prefix);
                                    clear_exc(env);
                                    jstring js = (*env)->NewStringUTF(env, split);
                                    clear_exc(env);
                                    if (jp && js) {
                                        (void)(*env)->CallObjectMethod(env, list, g_mid_al_set, 0, jp);
                                        clear_exc(env);
                                        (void)(*env)->CallBooleanMethod(env, list, g_mid_al_add, js);
                                        clear_exc(env);
                                        atomic_fetch_add(&g_split_cnt, 1);
                                    }
                                }
                            }
                        } else if (has_substr(utf, "StyleAdjustEffect") ||
                                   has_substr(utf, "BlackMistEffect") ||
                                   has_substr(utf, "WhiteMistEffect")) {
                            jobject luts = (*env)->GetObjectField(env, shf, g_fid_shf_h);
                            clear_exc(env);
                            jint lut_sz = 0;
                            if (luts) {
                                lut_sz = (*env)->CallIntMethod(env, luts, g_mid_al_size);
                                if ((*env)->ExceptionCheck(env)) {
                                    (*env)->ExceptionClear(env);
                                    lut_sz = 1;
                                }
                            }
                            if (lut_sz == 0) {
                                jstring empty = (*env)->NewStringUTF(env, "");
                                clear_exc(env);
                                if (empty) {
                                    (void)(*env)->CallObjectMethod(env, list, g_mid_al_set, 0, empty);
                                    clear_exc(env);
                                    (void)(*env)->CallBooleanMethod(env, list, g_mid_al_add, elem0);
                                    clear_exc(env);
                                    atomic_fetch_add(&g_split_cnt, 1);
                                }
                            }
                        }
                        (*env)->ReleaseStringUTFChars(env, (jstring)elem0, utf);
                        clear_exc(env);
                    }
                }
            }
        }
        (*env)->PopLocalFrame(env, NULL);
    } else {
        clear_exc(env);
    }

    if (g_zf_k && backup) {
        return g_zf_k(env, backup, args);
    }
    return NULL;
}

static void ensure_filter_gate(JNIEnv *env, jobject shf) {
    jobject kobj = (*env)->GetObjectField(env, shf, g_fid_shf_k);
    clear_exc(env);
    if (!kobj) {
        return;
    }
    jobject cur = (*env)->GetObjectField(env, kobj, g_fid_n3ba_a);
    clear_exc(env);
    int need_set = 0;
    if (!cur) {
        need_set = 1;
    } else if ((*env)->IsInstanceOf(env, cur, g_cls_string)) {
        jint len = (*env)->CallIntMethod(env, cur, g_mid_str_len);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            len = 1;
        }
        if (len == 0) {
            need_set = 1;
        }
    }
    if (need_set) {
        jstring tag = (*env)->NewStringUTF(env, "palette");
        clear_exc(env);
        if (tag) {
            (*env)->SetObjectField(env, kobj, g_fid_n3ba_a, tag);
            clear_exc(env);
        }
    }
}

static jobject hook_w6b_a(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }

    if ((*env)->PushLocalFrame(env, 48) >= 0) {
        jobject task = find_arg_instance(env, args, g_cls_sh_s);
        jobject shf = task ? (*env)->GetObjectField(env, task, g_fid_shs_d) : NULL;
        clear_exc(env);

        if (shf) {
            jobject list = (*env)->GetObjectField(env, shf, g_fid_shf_j);
            clear_exc(env);
            jint sz = 0;
            int list_ok = 1;
            if (list) {
                sz = (*env)->CallIntMethod(env, list, g_mid_al_size);
                if ((*env)->ExceptionCheck(env)) {
                    (*env)->ExceptionClear(env);
                    list_ok = 0;
                    sz = 0;
                }
            }

            if (list_ok) {
                int already_has = (sz > 0) ? list_has_palette_script(env, list, sz) : 0;

                if (already_has) {
                    ensure_filter_gate(env, shf);
                } else {
                    jobject ec = (*env)->CallStaticObjectMethod(env, g_cls_ec, g_mid_ec_u);
                    if ((*env)->ExceptionCheck(env)) {
                        (*env)->ExceptionClear(env);
                        ec = NULL;
                    }
                    jobject mug = NULL;
                    if (ec) {
                        jobject lock = (*env)->GetObjectField(env, ec, g_fid_ec_z);
                        clear_exc(env);
                        int locked = 0;
                        if (lock) {
                            if ((*env)->MonitorEnter(env, lock) == 0) {
                                locked = 1;
                            } else {
                                clear_exc(env);
                            }
                        }
                        mug = (*env)->CallObjectMethod(env, ec, g_mid_ec_c);
                        if ((*env)->ExceptionCheck(env)) {
                            (*env)->ExceptionClear(env);
                            mug = NULL;
                        }
                        if (locked) {
                            (void)(*env)->MonitorExit(env, lock);
                            clear_exc(env);
                        }
                    }

                    if (mug) {
                        jint algos = (*env)->GetIntField(env, mug, g_fid_mug_b);
                        clear_exc(env);
                        jint soft_light = (*env)->GetIntField(env, mug, g_fid_mug_j);
                        clear_exc(env);

                        if (algos > 0 || soft_light > 0) {
                            char script[512];
                            int pos = 0;
                            script[0] = '\0';

                            if (algos > 0) {
                                float sharpen = (*env)->GetFloatField(env, mug, g_fid_mug_c);
                                float contrast = (*env)->GetFloatField(env, mug, g_fid_mug_d);
                                float sat = (*env)->GetFloatField(env, mug, g_fid_mug_e);
                                float temp = (*env)->GetFloatField(env, mug, g_fid_mug_f);
                                float tint = (*env)->GetFloatField(env, mug, g_fid_mug_g);
                                float grain = (*env)->GetFloatField(env, mug, g_fid_mug_h);
                                float vignette = (*env)->GetFloatField(env, mug, g_fid_mug_i);
                                clear_exc(env);

                                int n = snprintf(
                                    script, sizeof(script),
                                    "@StyleAdjustEffect;Algos=%d;SharpenIntensity=%.4f;"
                                    "ContrastIntensity=%.4f;SaturationIntensity=%.4f;"
                                    "Temperature=%.4f;Tint=%.4f;Grain=%.4f;VignetteIntensity=%.4f",
                                    (int)algos, (double)sharpen, (double)contrast, (double)sat,
                                    (double)temp, (double)tint, (double)grain, (double)vignette);
                                if (n > 0) {
                                    pos = (n < (int)sizeof(script)) ? n : ((int)sizeof(script) - 1);
                                }
                            }

                            const char *mist = NULL;
                            if (soft_light == 1) {
                                mist = "@BlackMistEffect;LumThresh=0.5;Raduis=4.0;MixRatio=0.3";
                            } else if (soft_light == 2) {
                                mist = "@BlackMistEffect;LumThresh=0.5;Raduis=4.0;MixRatio=0.5";
                            } else if (soft_light == 3) {
                                mist = "@BlackMistEffect;LumThresh=0.5;Raduis=4.0;MixRatio=0.8";
                            } else if (soft_light == 4) {
                                mist = "@WhiteMistEffect;LumThresh=0.1;Raduis=4.0;MixRatio=0.6";
                            } else if (soft_light == 5) {
                                mist = "@WhiteMistEffect;LumThresh=0.1;Raduis=4.0;MixRatio=0.8";
                            }

                            if (mist && pos < (int)sizeof(script) - 1) {
                                int n = snprintf(script + pos, sizeof(script) - (size_t)pos, "%s", mist);
                                if (n > 0) {
                                    int rem = (int)sizeof(script) - 1 - pos;
                                    pos += (n < rem) ? n : rem;
                                }
                            }

                            if (pos > 0 && script[0] != '\0') {
                                int applied = 0;
                                if (!list || sz == 0) {
                                    if (!list) {
                                        list = (*env)->NewObject(env, g_cls_al, g_mid_al_init);
                                        clear_exc(env);
                                        if (list) {
                                            (*env)->SetObjectField(env, shf, g_fid_shf_j, list);
                                            clear_exc(env);
                                        }
                                    }
                                    if (list) {
                                        jstring empty = (*env)->NewStringUTF(env, "");
                                        clear_exc(env);
                                        jstring js = (*env)->NewStringUTF(env, script);
                                        clear_exc(env);
                                        if (empty && js) {
                                            (void)(*env)->CallBooleanMethod(env, list, g_mid_al_add, empty);
                                            clear_exc(env);
                                            (void)(*env)->CallBooleanMethod(env, list, g_mid_al_add, js);
                                            clear_exc(env);
                                            applied = 1;
                                        }
                                    }
                                } else if (sz == 1) {
                                    jstring js = (*env)->NewStringUTF(env, script);
                                    clear_exc(env);
                                    if (js) {
                                        (void)(*env)->CallBooleanMethod(env, list, g_mid_al_add, js);
                                        clear_exc(env);
                                        applied = 1;
                                    }
                                } else {
                                    jobject last = (*env)->CallObjectMethod(env, list, g_mid_al_get, sz - 1);
                                    if ((*env)->ExceptionCheck(env)) {
                                        (*env)->ExceptionClear(env);
                                        last = NULL;
                                    }
                                    if (last && (*env)->IsInstanceOf(env, last, g_cls_string)) {
                                        const char *last_utf = (*env)->GetStringUTFChars(env, (jstring)last, NULL);
                                        if (last_utf) {
                                            char merged[1024];
                                            int mn = snprintf(merged, sizeof(merged), "%s%s", last_utf, script);
                                            (*env)->ReleaseStringUTFChars(env, (jstring)last, last_utf);
                                            clear_exc(env);
                                            if (mn > 0 && mn < (int)sizeof(merged)) {
                                                jstring jm = (*env)->NewStringUTF(env, merged);
                                                clear_exc(env);
                                                if (jm) {
                                                    (void)(*env)->CallObjectMethod(env, list, g_mid_al_set, sz - 1, jm);
                                                    clear_exc(env);
                                                    applied = 1;
                                                }
                                            }
                                        } else {
                                            clear_exc(env);
                                        }
                                    }
                                }
                                if (applied) {
                                    ensure_filter_gate(env, shf);
                                }
                            }
                        }
                    }
                }
            }
        }

        (*env)->PopLocalFrame(env, NULL);
    } else {
        clear_exc(env);
    }

    if (g_zf_k && backup) {
        return g_zf_k(env, backup, args);
    }
    return NULL;
}

static jobject hook_m6n_p(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }
    if ((*env)->PushLocalFrame(env, 24) < 0) {
        clear_exc(env);
        if (g_zf_k && backup) {
            return g_zf_k(env, backup, args);
        }
        return NULL;
    }

    jobject orig = NULL;
    if (g_zf_k && backup) {
        orig = g_zf_k(env, backup, args);
        if ((*env)->ExceptionCheck(env)) {
            return (*env)->PopLocalFrame(env, NULL);
        }
    }

    jobject self = find_arg_instance(env, args, g_cls_m6n);
    if (self && g_fid_m6n_i && g_fid_m6n_A &&
        g_cls_size && g_mid_size_init && g_mid_size_w && g_mid_size_h) {
        jobject sz_i = (*env)->GetObjectField(env, self, g_fid_m6n_i);
        clear_exc(env);
        jobject sz_a = (*env)->GetObjectField(env, self, g_fid_m6n_A);
        clear_exc(env);

        int fix_i = 0;
        int i_is_2400 = 0;
        if (sz_i && (*env)->IsInstanceOf(env, sz_i, g_cls_size)) {
            jint w = (*env)->CallIntMethod(env, sz_i, g_mid_size_w);
            jint h = (*env)->CallIntMethod(env, sz_i, g_mid_size_h);
            if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionClear(env);
            } else if (w == 1200 && h == 540) {
                fix_i = 1;
            } else if (w == 2400 && h == 1080) {
                i_is_2400 = 1;
            }
        }

        int fix_a = 0;
        if (sz_a && (*env)->IsInstanceOf(env, sz_a, g_cls_size)) {
            jint w = (*env)->CallIntMethod(env, sz_a, g_mid_size_w);
            jint h = (*env)->CallIntMethod(env, sz_a, g_mid_size_h);
            if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionClear(env);
            } else if (w == 1200 && h == 540) {
                fix_a = 1;
            }
        }

        if (fix_a && i_is_2400) {
            fix_i = 1;
        }

        if (fix_i || fix_a) {
            jobject fixed = (*env)->NewObject(env, g_cls_size, g_mid_size_init, 1600, 720);
            clear_exc(env);
            if (fixed) {
                if (fix_i) {
                    (*env)->SetObjectField(env, self, g_fid_m6n_i, fixed);
                    clear_exc(env);
                }
                if (fix_a) {
                    (*env)->SetObjectField(env, self, g_fid_m6n_A, fixed);
                    clear_exc(env);
                }
            }
        }
    }

    return (*env)->PopLocalFrame(env, orig);
}

static jobject hook_mpn_t(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }

    if ((*env)->PushLocalFrame(env, 24) >= 0) {
        jobject img = find_arg_instance(env, args, g_cls_img);
        if (img && g_mid_img_w && g_mid_img_h && g_mid_img_planes &&
            g_mid_plane_buf && g_mid_plane_pstride) {
            jint w = (*env)->CallIntMethod(env, img, g_mid_img_w);
            jint h = (*env)->CallIntMethod(env, img, g_mid_img_h);
            clear_exc(env);
            if (w == 1600 && h == 720) {
                jobjectArray planes = (jobjectArray)(*env)->CallObjectMethod(
                    env, img, g_mid_img_planes);
                clear_exc(env);
                if (planes && (*env)->GetArrayLength(env, planes) >= 3) {
                    jobject p2 = (*env)->GetObjectArrayElement(env, planes, 2);
                    clear_exc(env);
                    if (p2) {
                        jint ps = (*env)->CallIntMethod(env, p2, g_mid_plane_pstride);
                        clear_exc(env);
                        jobject buf = (*env)->CallObjectMethod(env, p2, g_mid_plane_buf);
                        clear_exc(env);
                        if (ps == 2 && buf) {
                            unsigned char *ptr = (unsigned char *)(*env)->GetDirectBufferAddress(env, buf);
                            jlong cap = (*env)->GetDirectBufferCapacity(env, buf);
                            if (ptr && cap >= 2) {
                                for (jlong i = 0; i + 1 < cap; i += 2) {
                                    unsigned char tmp = ptr[i];
                                    ptr[i] = ptr[i + 1];
                                    ptr[i + 1] = tmp;
                                }
                            }
                        }
                    }
                }
            }
        }
        (*env)->PopLocalFrame(env, NULL);
    } else {
        clear_exc(env);
    }

    if (g_zf_k && backup) {
        return g_zf_k(env, backup, args);
    }
    return NULL;
}

static jobject hook_m0_e(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }
    if ((*env)->PushLocalFrame(env, 16) < 0) {
        clear_exc(env);
        if (g_zf_k && backup) {
            return g_zf_k(env, backup, args);
        }
        return NULL;
    }

    jobject orig = NULL;
    if (g_zf_k && backup) {
        orig = g_zf_k(env, backup, args);
        if ((*env)->ExceptionCheck(env)) {
            return (*env)->PopLocalFrame(env, NULL);
        }
    }

    if (orig && g_cls_datad && g_fid_datad_r && g_cls_string &&
        (*env)->IsInstanceOf(env, orig, g_cls_datad)) {
        jobject cur = (*env)->GetObjectField(env, orig, g_fid_datad_r);
        clear_exc(env);
        if (cur && (*env)->IsInstanceOf(env, cur, g_cls_string)) {
            const char *utf = (*env)->GetStringUTFChars(env, (jstring)cur, NULL);
            int is_four = 0;
            if (utf) {
                is_four = str_eq(utf, "4");
                (*env)->ReleaseStringUTFChars(env, (jstring)cur, utf);
            }
            clear_exc(env);
            if (is_four) {
                jstring two = (*env)->NewStringUTF(env, "2");
                clear_exc(env);
                if (two) {
                    (*env)->SetObjectField(env, orig, g_fid_datad_r, two);
                    clear_exc(env);
                }
            }
        }
    }

    return (*env)->PopLocalFrame(env, orig);
}

static jobject hook_shs_a(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }

    if ((*env)->PushLocalFrame(env, 16) >= 0) {
        if (args && g_cls_vhe && g_mid_vhe_size && g_mid_vhe_b && g_mid_xpa_bb) {
            jobject vhe = find_arg_instance(env, args, g_cls_vhe);
            if (vhe) {
                jint sz = (*env)->CallIntMethod(env, vhe, g_mid_vhe_size);
                clear_exc(env);
                if (sz == 1728000) {
                    jobject xpa = (*env)->CallObjectMethod(env, vhe, g_mid_vhe_b);
                    clear_exc(env);
                    jobject bb = xpa ? (*env)->CallObjectMethod(env, xpa, g_mid_xpa_bb) : NULL;
                    clear_exc(env);
                    if (bb) {
                        unsigned char *ptr = (unsigned char *)(*env)->GetDirectBufferAddress(env, bb);
                        jlong cap = (*env)->GetDirectBufferCapacity(env, bb);
                        if (ptr && cap >= 1728000) {
                            for (jlong i = 1152000; i + 1 < 1728000; i += 2) {
                                unsigned char tmp = ptr[i];
                                ptr[i] = ptr[i + 1];
                                ptr[i + 1] = tmp;
                            }
                        }
                    }
                }
            }
        }
        (*env)->PopLocalFrame(env, NULL);
    } else {
        clear_exc(env);
    }

    if (g_zf_k && backup) {
        return g_zf_k(env, backup, args);
    }
    return NULL;
}

static jobject hook_mpn_u(void *ud, JNIEnv *env, jobject backup, jobjectArray args) {
    (void)ud;
    if (!env) {
        return NULL;
    }
    if ((*env)->PushLocalFrame(env, 24) < 0) {
        clear_exc(env);
        if (g_zf_k && backup) {
            return g_zf_k(env, backup, args);
        }
        return NULL;
    }

    jobject task = NULL;
    if (g_zf_k && backup) {
        task = g_zf_k(env, backup, args);
        if ((*env)->ExceptionCheck(env)) {
            return (*env)->PopLocalFrame(env, NULL);
        }
    }

    if (task && g_cls_sh_s && (*env)->IsInstanceOf(env, task, g_cls_sh_s) &&
        g_mid_shs_f && g_fid_shs_d && g_fid_shf_h && g_fid_shf_j &&
        g_cls_al && g_mid_al_init && g_mid_al_size && g_mid_al_add &&
        g_cls_sif && g_mid_sif_d && g_mid_o3b_a && g_fid_o3b_k &&
        g_cls_global && g_mid_global_ctx) {
        jint fid = (*env)->CallIntMethod(env, task, g_mid_shs_f);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            fid = 0;
        }
        /* 0x10200 (66048) == FILTER_ID_NONE */
        if (fid != 0 && fid != 66048) {
            jobject shf = (*env)->GetObjectField(env, task, g_fid_shs_d);
            clear_exc(env);
            if (shf) {
                jobject params = (*env)->GetObjectField(env, shf, g_fid_shf_j);
                clear_exc(env);
                jint psz = 0;
                if (params) {
                    psz = (*env)->CallIntMethod(env, params, g_mid_al_size);
                    if ((*env)->ExceptionCheck(env)) {
                        (*env)->ExceptionClear(env);
                        psz = 1;
                    }
                }
                jobject luts = (*env)->GetObjectField(env, shf, g_fid_shf_h);
                clear_exc(env);
                jint lsz = 0;
                if (luts) {
                    lsz = (*env)->CallIntMethod(env, luts, g_mid_al_size);
                    if ((*env)->ExceptionCheck(env)) {
                        (*env)->ExceptionClear(env);
                        lsz = 1;
                    }
                }
                if (psz == 0 || lsz == 0) {
                    jint degree = 100;
                    if (g_fid_shf_k && g_fid_n3ba_e) {
                        jobject kobj = (*env)->GetObjectField(env, shf, g_fid_shf_k);
                        clear_exc(env);
                        if (kobj) {
                            jint d = (*env)->GetIntField(env, kobj, g_fid_n3ba_e);
                            clear_exc(env);
                            if (d > 0 && d <= 100) {
                                degree = d;
                            }
                        }
                    }
                    jobject filter = (*env)->CallStaticObjectMethod(
                        env, g_cls_sif, g_mid_sif_d, fid, degree);
                    clear_exc(env);
                    if (filter) {
                        int lut_ok = (lsz > 0);
                        if (lsz == 0) {
                            jobject ctx = (*env)->CallStaticObjectMethod(
                                env, g_cls_global, g_mid_global_ctx);
                            clear_exc(env);
                            if (ctx) {
                                jobject bmp = (*env)->CallObjectMethod(
                                    env, filter, g_mid_o3b_a, ctx);
                                clear_exc(env);
                                if (bmp) {
                                    jobject new_luts = (*env)->NewObject(
                                        env, g_cls_al, g_mid_al_init);
                                    clear_exc(env);
                                    if (new_luts) {
                                        (void)(*env)->CallBooleanMethod(
                                            env, new_luts, g_mid_al_add, bmp);
                                        clear_exc(env);
                                        (*env)->SetObjectField(
                                            env, shf, g_fid_shf_h, new_luts);
                                        clear_exc(env);
                                        lut_ok = 1;
                                    }
                                }
                            }
                        }
                        if (psz == 0 && lut_ok) {
                            jint k = (*env)->GetIntField(env, filter, g_fid_o3b_k);
                            clear_exc(env);
                            if (k <= 0 || k > 100) {
                                k = degree;
                            }
                            char sbuf[80];
                            if (k >= 100) {
                                snprintf(sbuf, sizeof(sbuf),
                                         "@CubeLutEffect;cube_strength=1.0;lut_type=0;@");
                            } else {
                                snprintf(sbuf, sizeof(sbuf),
                                         "@CubeLutEffect;cube_strength=0.%02d;lut_type=0;@",
                                         (int)k);
                            }
                            jstring js = (*env)->NewStringUTF(env, sbuf);
                            clear_exc(env);
                            if (js) {
                                jobject new_params = (*env)->NewObject(
                                    env, g_cls_al, g_mid_al_init);
                                clear_exc(env);
                                if (new_params) {
                                    (void)(*env)->CallBooleanMethod(
                                        env, new_params, g_mid_al_add, js);
                                    clear_exc(env);
                                    (*env)->SetObjectField(
                                        env, shf, g_fid_shf_j, new_params);
                                    clear_exc(env);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return (*env)->PopLocalFrame(env, task);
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

    if ((*env)->PushLocalFrame(env, 128) < 0) {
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

    jclass cls_sh_s = find_class(env, "Sh.s");
    clear_exc(env);
    jclass cls_sh_a = find_class(env, "Sh.a");
    clear_exc(env);
    jclass cls_sh_f = find_class(env, "Sh.f");
    clear_exc(env);
    jclass cls_l7t = find_class(env, "l7.t");
    clear_exc(env);
    jclass cls_n3ba = find_class(env, "n3.b$a");
    clear_exc(env);
    jclass cls_al = (*env)->FindClass(env, "java/util/ArrayList");
    clear_exc(env);
    jclass cls_str = (*env)->FindClass(env, "java/lang/String");
    clear_exc(env);
    jclass cls_ec = find_class(env, "com.xiaomi.camera.effect.EffectController");
    clear_exc(env);
    jclass cls_mug = find_class(env, "Mu.g");
    clear_exc(env);
    jclass cls_w6b = find_class(env, "w6.b");
    clear_exc(env);

    if (cls_sh_s && cls_sh_a && cls_sh_f && cls_l7t &&
        cls_n3ba && cls_al && cls_str && cls_ec && cls_mug && cls_w6b) {
        g_cls_sh_s = (jclass)to_global_ref(env, cls_sh_s);
        g_fid_shs_b = (*env)->GetFieldID(env, cls_sh_s, "b", "LSh/a;");
        clear_exc(env);
        g_fid_sha_f = (*env)->GetFieldID(env, cls_sh_a, "f", "I");
        clear_exc(env);
        g_fid_shs_d = (*env)->GetFieldID(env, cls_sh_s, "d", "LSh/f;");
        clear_exc(env);
        g_fid_shf_h = (*env)->GetFieldID(env, cls_sh_f, "h", "Ljava/util/ArrayList;");
        clear_exc(env);
        g_fid_shf_j = (*env)->GetFieldID(env, cls_sh_f, "j", "Ljava/util/ArrayList;");
        clear_exc(env);
        g_fid_shf_k = (*env)->GetFieldID(env, cls_sh_f, "k", "Ln3/b$a;");
        clear_exc(env);
        g_fid_n3ba_a = (*env)->GetFieldID(env, cls_n3ba, "a", "Ljava/lang/String;");
        clear_exc(env);
        g_cls_al = (jclass)to_global_ref(env, cls_al);
        g_mid_al_init = (*env)->GetMethodID(env, cls_al, "<init>", "()V");
        clear_exc(env);
        g_mid_al_size = (*env)->GetMethodID(env, cls_al, "size", "()I");
        clear_exc(env);
        g_mid_al_get = (*env)->GetMethodID(env, cls_al, "get", "(I)Ljava/lang/Object;");
        clear_exc(env);
        g_mid_al_add = (*env)->GetMethodID(env, cls_al, "add", "(Ljava/lang/Object;)Z");
        clear_exc(env);
        g_mid_al_set = (*env)->GetMethodID(env, cls_al, "set", "(ILjava/lang/Object;)Ljava/lang/Object;");
        clear_exc(env);
        g_mid_al_clear = (*env)->GetMethodID(env, cls_al, "clear", "()V");
        clear_exc(env);
        g_cls_string = (jclass)to_global_ref(env, cls_str);
        g_mid_str_len = (*env)->GetMethodID(env, cls_str, "length", "()I");
        clear_exc(env);
        g_cls_ec = (jclass)to_global_ref(env, cls_ec);
        g_mid_ec_u = (*env)->GetStaticMethodID(
            env, cls_ec, "u", "()Lcom/xiaomi/camera/effect/EffectController;");
        clear_exc(env);
        g_mid_ec_c = (*env)->GetMethodID(env, cls_ec, "c", "()LMu/g;");
        clear_exc(env);
        g_fid_ec_z = (*env)->GetFieldID(env, cls_ec, "Z", "Ljava/lang/Object;");
        clear_exc(env);
        g_fid_mug_b = (*env)->GetFieldID(env, cls_mug, "b", "I");
        clear_exc(env);
        g_fid_mug_c = (*env)->GetFieldID(env, cls_mug, "c", "F");
        clear_exc(env);
        g_fid_mug_d = (*env)->GetFieldID(env, cls_mug, "d", "F");
        clear_exc(env);
        g_fid_mug_e = (*env)->GetFieldID(env, cls_mug, "e", "F");
        clear_exc(env);
        g_fid_mug_f = (*env)->GetFieldID(env, cls_mug, "f", "F");
        clear_exc(env);
        g_fid_mug_g = (*env)->GetFieldID(env, cls_mug, "g", "F");
        clear_exc(env);
        g_fid_mug_h = (*env)->GetFieldID(env, cls_mug, "h", "F");
        clear_exc(env);
        g_fid_mug_i = (*env)->GetFieldID(env, cls_mug, "i", "F");
        clear_exc(env);
        g_fid_mug_j = (*env)->GetFieldID(env, cls_mug, "j", "I");
        clear_exc(env);

        if (g_cls_sh_s && g_fid_shs_b && g_fid_sha_f &&
            g_fid_shs_d && g_fid_shf_h && g_fid_shf_j && g_fid_shf_k && g_fid_n3ba_a &&
            g_cls_al && g_mid_al_init &&
            g_mid_al_size && g_mid_al_get && g_mid_al_add && g_mid_al_set && g_mid_al_clear &&
            g_cls_string && g_mid_str_len && g_cls_ec && g_mid_ec_u && g_mid_ec_c && g_fid_ec_z &&
            g_fid_mug_b && g_fid_mug_c && g_fid_mug_d && g_fid_mug_e &&
            g_fid_mug_f && g_fid_mug_g && g_fid_mug_h && g_fid_mug_i && g_fid_mug_j) {
            jmethodID mid_l7t_a = (*env)->GetMethodID(env, cls_l7t, "a", "(LSh/s;)[Lq7/d;");
            clear_exc(env);
            jmethodID mid_w6b_a = (*env)->GetMethodID(env, cls_w6b, "a", "(LSh/s;)V");
            clear_exc(env);
            if (mid_w6b_a && mid_l7t_a) {
                jobject ref_w6b_a = (*env)->ToReflectedMethod(env, cls_w6b, mid_w6b_a, JNI_FALSE);
                clear_exc(env);
                if (ref_w6b_a) {
                    (void)zf_j(env, ref_w6b_a, (void *)hook_w6b_a, NULL);
                    clear_exc(env);
                }
                jobject ref_l7t_a = (*env)->ToReflectedMethod(env, cls_l7t, mid_l7t_a, JNI_FALSE);
                clear_exc(env);
                if (ref_l7t_a) {
                    (void)zf_j(env, ref_l7t_a, (void *)hook_l7t_a, NULL);
                    clear_exc(env);
                }
            }
            jclass cls_s7a = find_class(env, "s7.a");
            clear_exc(env);
            if (cls_s7a) {
                jmethodID mid_s7a_h = (*env)->GetStaticMethodID(
                    env, cls_s7a, "h",
                    "(LVh/e;ZZZLi3/a;Landroid/util/Size;ILSh/s;)LDa/b;");
                clear_exc(env);
                if (mid_s7a_h) {
                    jobject ref_s7a_h = (*env)->ToReflectedMethod(env, cls_s7a, mid_s7a_h, JNI_TRUE);
                    clear_exc(env);
                    if (ref_s7a_h) {
                        (void)zf_j(env, ref_s7a_h, (void *)hook_s7a_h, NULL);
                        clear_exc(env);
                    }
                }
            }

            /* Fix #3 (v1.9.1): Front-camera filter LUT/CandyParams population in Mp.n.u */
            g_mid_shs_f = (*env)->GetMethodID(env, cls_sh_s, "f", "()I");
            clear_exc(env);
            g_fid_n3ba_e = (*env)->GetFieldID(env, cls_n3ba, "e", "I");
            clear_exc(env);
            jclass cls_sif = find_class(env, "si.f");
            clear_exc(env);
            jclass cls_o3b = find_class(env, "o3.b");
            clear_exc(env);
            jclass cls_global = find_class(env, "com.xiaomi.camera.basic.Global");
            clear_exc(env);
            jclass cls_mpn = find_class(env, "Mp.n");
            clear_exc(env);
            if (g_mid_shs_f && cls_sif && cls_o3b && cls_global && cls_mpn) {
                g_cls_sif = (jclass)to_global_ref(env, cls_sif);
                g_mid_sif_d = (*env)->GetStaticMethodID(env, cls_sif, "d", "(II)Lo3/b;");
                clear_exc(env);
                g_mid_o3b_a = (*env)->GetMethodID(
                    env, cls_o3b, "a", "(Landroid/content/Context;)Landroid/graphics/Bitmap;");
                clear_exc(env);
                g_fid_o3b_k = (*env)->GetFieldID(env, cls_o3b, "k", "I");
                clear_exc(env);
                g_cls_global = (jclass)to_global_ref(env, cls_global);
                g_mid_global_ctx = (*env)->GetStaticMethodID(
                    env, cls_global, "getContext", "()Landroid/content/Context;");
                clear_exc(env);
                if (g_cls_sif && g_mid_sif_d && g_mid_o3b_a && g_fid_o3b_k &&
                    g_cls_global && g_mid_global_ctx) {
                    jmethodID mid_mpn_u = (*env)->GetMethodID(
                        env, cls_mpn, "u", "(J)LSh/s;");
                    clear_exc(env);
                    if (mid_mpn_u) {
                        jobject ref_mpn_u = (*env)->ToReflectedMethod(
                            env, cls_mpn, mid_mpn_u, JNI_FALSE);
                        clear_exc(env);
                        if (ref_mpn_u) {
                            (void)zf_j(env, ref_mpn_u, (void *)hook_mpn_u, NULL);
                            clear_exc(env);
                        }
                    }
                }
            }
        }
    }

    /* Fix #1 (v1.9.1): Front-camera Full ratio 1200x540 -> 1600x720 in m6.n.p */
    jclass cls_m6n = find_class(env, "m6.n");
    clear_exc(env);
    jclass cls_size = (*env)->FindClass(env, "android/util/Size");
    clear_exc(env);
    if (cls_m6n && cls_size) {
        g_cls_m6n = (jclass)to_global_ref(env, cls_m6n);
        g_fid_m6n_i = (*env)->GetFieldID(env, cls_m6n, "i", "Landroid/util/Size;");
        clear_exc(env);
        g_fid_m6n_A = (*env)->GetFieldID(env, cls_m6n, "A", "Landroid/util/Size;");
        clear_exc(env);
        g_cls_size = (jclass)to_global_ref(env, cls_size);
        g_mid_size_init = (*env)->GetMethodID(env, cls_size, "<init>", "(II)V");
        clear_exc(env);
        g_mid_size_w = (*env)->GetMethodID(env, cls_size, "getWidth", "()I");
        clear_exc(env);
        g_mid_size_h = (*env)->GetMethodID(env, cls_size, "getHeight", "()I");
        clear_exc(env);
        if (g_cls_m6n && g_fid_m6n_i && g_fid_m6n_A &&
            g_cls_size && g_mid_size_init && g_mid_size_w && g_mid_size_h) {
            jmethodID mid_m6n_p = (*env)->GetMethodID(env, cls_m6n, "p", "()V");
            clear_exc(env);
            if (mid_m6n_p) {
                jobject ref_m6n_p = (*env)->ToReflectedMethod(env, cls_m6n, mid_m6n_p, JNI_FALSE);
                clear_exc(env);
                if (ref_m6n_p) {
                    (void)zf_j(env, ref_m6n_p, (void *)hook_m6n_p, NULL);
                    clear_exc(env);
                }
            }
        }
    }

    /* Fix #2 (v1.9.1): Front-camera beauty button crash (type "4" -> "2") in v2.m0.E */
    jclass cls_m0 = find_class(env, "v2.m0");
    clear_exc(env);
    jclass cls_datad = find_class(env, "com.android.camera.data.data.d");
    clear_exc(env);
    if (cls_m0 && cls_datad) {
        g_cls_datad = (jclass)to_global_ref(env, cls_datad);
        g_fid_datad_r = (*env)->GetFieldID(env, cls_datad, "r", "Ljava/lang/String;");
        clear_exc(env);
        if (!g_cls_string) {
            jclass cls_str2 = (*env)->FindClass(env, "java/lang/String");
            clear_exc(env);
            if (cls_str2) {
                g_cls_string = (jclass)to_global_ref(env, cls_str2);
            }
        }
        if (g_cls_datad && g_fid_datad_r && g_cls_string) {
            jmethodID mid_m0_e = (*env)->GetStaticMethodID(
                env, cls_m0, "E", "(Ll9/g;)Lcom/android/camera/data/data/d;");
            clear_exc(env);
            if (mid_m0_e) {
                jobject ref_m0_e = (*env)->ToReflectedMethod(env, cls_m0, mid_m0_e, JNI_TRUE);
                clear_exc(env);
                if (ref_m0_e) {
                    (void)zf_j(env, ref_m0_e, (void *)hook_m0_e, NULL);
                    clear_exc(env);
                }
            }
        }
    }

    /* Fix #1b (v1.9.1): Swap U/V bytes in Mp.n.t (generateReprocessData) for 1600x720 NV12 front photos */
    jclass cls_mpn2 = find_class(env, "Mp.n");
    clear_exc(env);
    jclass cls_img = (*env)->FindClass(env, "android/media/Image");
    clear_exc(env);
    jclass cls_plane = (*env)->FindClass(env, "android/media/Image$Plane");
    clear_exc(env);
    if (cls_mpn2 && cls_img && cls_plane) {
        g_cls_img = (jclass)to_global_ref(env, cls_img);
        g_mid_img_w = (*env)->GetMethodID(env, cls_img, "getWidth", "()I");
        clear_exc(env);
        g_mid_img_h = (*env)->GetMethodID(env, cls_img, "getHeight", "()I");
        clear_exc(env);
        g_mid_img_planes = (*env)->GetMethodID(env, cls_img, "getPlanes", "()[Landroid/media/Image$Plane;");
        clear_exc(env);
        g_mid_plane_buf = (*env)->GetMethodID(env, cls_plane, "getBuffer", "()Ljava/nio/ByteBuffer;");
        clear_exc(env);
        g_mid_plane_pstride = (*env)->GetMethodID(env, cls_plane, "getPixelStride", "()I");
        clear_exc(env);
        if (g_cls_img && g_mid_img_w && g_mid_img_h && g_mid_img_planes &&
            g_mid_plane_buf && g_mid_plane_pstride) {
            jmethodID mid_mpn_t = (*env)->GetMethodID(
                env, cls_mpn2, "t",
                "(LSh/s;Landroid/media/Image;Ljava/lang/String;IZ)Lcom/xiaomi/camera/imagecodec/ReprocessData;");
            clear_exc(env);
            if (mid_mpn_t) {
                jobject ref_mpn_t = (*env)->ToReflectedMethod(env, cls_mpn2, mid_mpn_t, JNI_FALSE);
                clear_exc(env);
                if (ref_mpn_t) {
                    (void)zf_j(env, ref_mpn_t, (void *)hook_mpn_t, NULL);
                    clear_exc(env);
                }
            }
        }
    }

    /* Fix #1c (v1.9.1): Swap U/V bytes in Sh.s.a (ParallelTaskData.fillJpegData) for 1600x720 raw YUV */
    jclass cls_vhe = find_class(env, "Vh.e");
    clear_exc(env);
    jclass cls_xpa = find_class(env, "xp.a");
    clear_exc(env);
    if (g_cls_sh_s && cls_vhe && cls_xpa) {
        g_cls_vhe = (jclass)to_global_ref(env, cls_vhe);
        g_mid_vhe_size = (*env)->GetMethodID(env, cls_vhe, "getSize", "()I");
        clear_exc(env);
        g_mid_vhe_b = (*env)->GetMethodID(env, cls_vhe, "b", "()Lxp/a;");
        clear_exc(env);
        g_mid_xpa_bb = (*env)->GetMethodID(env, cls_xpa, "byteBuffer", "()Ljava/nio/ByteBuffer;");
        clear_exc(env);
        if (g_cls_vhe && g_mid_vhe_size && g_mid_vhe_b && g_mid_xpa_bb) {
            jmethodID mid_shs_a = (*env)->GetMethodID(env, g_cls_sh_s, "a", "(LVh/e;I)V");
            clear_exc(env);
            if (mid_shs_a) {
                jobject ref_shs_a = (*env)->ToReflectedMethod(env, g_cls_sh_s, mid_shs_a, JNI_FALSE);
                clear_exc(env);
                if (ref_shs_a) {
                    (void)zf_j(env, ref_shs_a, (void *)hook_shs_a, NULL);
                    clear_exc(env);
                }
            }
        }
    }

    (*env)->PopLocalFrame(env, NULL);
}
