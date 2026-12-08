/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Loaded as the EGL driver in place of libGLES_mali.so, which it links
 * against, so every other EGL and GLES entry point resolves from the blob.
 *
 * The Utgard libGLES_mali.so predates flexible YUV and refuses to import
 * buffers requested as HAL_PIXEL_FORMAT_YCbCr_420_888, the format the video
 * decoders allocate, with EGL_BAD_ALLOC. Gralloc already backs those with
 * NV21, so present them to the driver as HAL_PIXEL_FORMAT_YCrCb_420_SP.
 */

#define LOG_TAG "egl_shim"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <cutils/native_handle.h>
#include <dlfcn.h>
#include <log/log.h>
#include <nativebase/nativebase.h>
#include <pthread.h>

#define HAL_PIXEL_FORMAT_YCrCb_420_SP 0x11
#define HAL_PIXEL_FORMAT_YCbCr_420_888 0x23

/* Integers of the gralloc private_handle_t, after its file descriptors */
#define GRALLOC_MAGIC 0x3141592
#define GRALLOC_INT_MAGIC 0
#define GRALLOC_INT_REQ_FORMAT 4
#define GRALLOC_INT_INTERNAL_FORMAT 12
#define GRALLOC_INT_AM_FORMAT 40
#define GRALLOC_INTERNAL_NV21 0x101

typedef EGLImageKHR (*create_image_t)(EGLDisplay, EGLContext, EGLenum, EGLClientBuffer,
                                      const EGLint*);

static create_image_t real_create_image;
static pthread_once_t once = PTHREAD_ONCE_INIT;

static void resolve(void) {
    void* dso = dlopen("libGLES_mali.so", RTLD_NOW | RTLD_NOLOAD);

    if (dso) real_create_image = (create_image_t)dlsym(dso, "eglCreateImageKHR");
    if (!real_create_image)
        real_create_image = (create_image_t)dlsym(RTLD_NEXT, "eglCreateImageKHR");
    if (!real_create_image) ALOGE("Failed to find eglCreateImageKHR: %s", dlerror());
}

/* The handle integers, if it is a flexible YUV buffer that gralloc made NV21 */
static int* flexible_nv21_ints(EGLenum target, EGLClientBuffer buffer) {
    struct ANativeWindowBuffer* anwb = (struct ANativeWindowBuffer*)buffer;
    native_handle_t* handle;
    int* ints;

    if (target != EGL_NATIVE_BUFFER_ANDROID || !anwb ||
        anwb->common.magic != ANDROID_NATIVE_BUFFER_MAGIC)
        return NULL;

    handle = (native_handle_t*)anwb->handle;
    if (!handle || handle->numInts <= GRALLOC_INT_AM_FORMAT) return NULL;

    ints = &handle->data[handle->numFds];
    if (ints[GRALLOC_INT_MAGIC] != GRALLOC_MAGIC ||
        ints[GRALLOC_INT_REQ_FORMAT] != HAL_PIXEL_FORMAT_YCbCr_420_888 ||
        ints[GRALLOC_INT_INTERNAL_FORMAT] != GRALLOC_INTERNAL_NV21 ||
        ints[GRALLOC_INT_AM_FORMAT] != HAL_PIXEL_FORMAT_YCbCr_420_888)
        return NULL;

    return ints;
}

EGLImageKHR eglCreateImageKHR(EGLDisplay dpy, EGLContext ctx, EGLenum target,
                              EGLClientBuffer buffer, const EGLint* attrib_list) {
    EGLImageKHR image;
    int* ints;

    pthread_once(&once, resolve);
    if (!real_create_image) return EGL_NO_IMAGE_KHR;

    ints = flexible_nv21_ints(target, buffer);
    if (ints) {
        ints[GRALLOC_INT_REQ_FORMAT] = HAL_PIXEL_FORMAT_YCrCb_420_SP;
        ints[GRALLOC_INT_AM_FORMAT] = HAL_PIXEL_FORMAT_YCrCb_420_SP;
    }

    image = real_create_image(dpy, ctx, target, buffer, attrib_list);

    if (ints) {
        ints[GRALLOC_INT_REQ_FORMAT] = HAL_PIXEL_FORMAT_YCbCr_420_888;
        ints[GRALLOC_INT_AM_FORMAT] = HAL_PIXEL_FORMAT_YCbCr_420_888;
    }

    return image;
}
