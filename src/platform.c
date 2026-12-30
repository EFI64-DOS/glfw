// SPDX-License-Identifier: MIT
#include "internal.h"
#include <GLFW/glfw3edos.h>
#include <edos_display.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// The SDK runtime currently has one thread per process.
static void *slots[2];
GLFWbool _glfwPlatformCreateTls(_GLFWtls *t) {
    t->posix.key=t==&_glfw.errorSlot ? 0 : 1;
    slots[t->posix.key]=NULL;
    return t->posix.allocated=GLFW_TRUE;
}
void _glfwPlatformDestroyTls(_GLFWtls *t) {
    if (t->posix.allocated) slots[t->posix.key]=NULL;
    t->posix.allocated=GLFW_FALSE;
}
void *_glfwPlatformGetTls(_GLFWtls *t) { return slots[t->posix.key]; }
void _glfwPlatformSetTls(_GLFWtls *t,void *p) { slots[t->posix.key]=p; }
GLFWbool _glfwPlatformCreateMutex(_GLFWmutex *m) { return m->posix.allocated=GLFW_TRUE; }
void _glfwPlatformDestroyMutex(_GLFWmutex *m) { m->posix.allocated=GLFW_FALSE; }
static unsigned lock;
void _glfwPlatformLockMutex(_GLFWmutex *m) {
    while (__atomic_exchange_n(&lock,1,__ATOMIC_ACQUIRE)) __asm__ volatile("pause");
}
void _glfwPlatformUnlockMutex(_GLFWmutex *m) { __atomic_store_n(&lock,0,__ATOMIC_RELEASE); }
void _glfwPlatformInitTimer(void) {}
uint64_t _glfwPlatformGetTimerValue(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
    return ts.tv_sec*1000000000ull+ts.tv_nsec;
}
uint64_t _glfwPlatformGetTimerFrequency(void) { return 1000000000; }

static _GLFWwindow *active;
static EdosDisplay display;
static uint32_t *pixels;
static int wake;
static GLFWbool create(_GLFWwindow *w,const _GLFWwndconfig *cfg,const _GLFWctxconfig *ctx,
                       const _GLFWfbconfig *fb) {
    if (ctx->client!=GLFW_NO_API) {
        _glfwInputError(GLFW_API_UNAVAILABLE,"EFI64-DOS requires GLFW_NO_API");
        return GLFW_FALSE;
    }
    if (!edos_display_open(&display,cfg->width,cfg->height)) {
        _glfwInputError(GLFW_PLATFORM_ERROR,"One foreground window is supported");
        return GLFW_FALSE;
    }
    if (!_glfwCreateWindowNull(w,cfg,ctx,fb)) {
        edos_display_close(&display);
        return GLFW_FALSE;
    }
    active=w;
    _glfwSetCursorPosNull(w,display.x,display.y);
    return GLFW_TRUE;
}
static void destroy(_GLFWwindow *w) {
    if (w==active) {
        edos_display_close(&display);
        _glfw_free(pixels);
        pixels=NULL;
        active=NULL;
    }
    _glfwDestroyWindowNull(w);
}
uint32_t *glfwGetEDOSFramebuffer(GLFWwindow *window,int *width,int *height) {
    if (!active || window!=(GLFWwindow *)active) return NULL;
    int x,y;
    _glfwGetFramebufferSizeNull(active,&x,&y);
    if (x<=0 || y<=0 || x>4096 || y>4096) return NULL;
    if (x!=display.width || y!=display.height) {
        if (display.windowed) efi64dos_syscall(SYS_WINDOW_TTY,WT_SURFACE,0,0);
        _glfw_free(pixels);
        pixels=NULL;
        display.width=x; display.height=y;
    }
    if (!pixels) pixels=_glfw_calloc(x*y,sizeof *pixels);
    if (width) *width=x;
    if (height) *height=y;
    return pixels;
}
int glfwPresentEDOS(GLFWwindow *window) {
    return active && window==(GLFWwindow *)active && active->null.visible &&
        edos_display_present(&display,active->title,pixels,display.width*4);
}

static int translate(int key) {
    static const int special[]={
        GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_LEFT,GLFW_KEY_RIGHT,GLFW_KEY_HOME,GLFW_KEY_END,
        GLFW_KEY_PAGE_UP,GLFW_KEY_PAGE_DOWN,GLFW_KEY_INSERT,GLFW_KEY_DELETE,
        GLFW_KEY_LEFT_SHIFT,GLFW_KEY_RIGHT_SHIFT,GLFW_KEY_LEFT_CONTROL,GLFW_KEY_RIGHT_CONTROL,
        GLFW_KEY_LEFT_ALT,GLFW_KEY_RIGHT_ALT,GLFW_KEY_CAPS_LOCK,GLFW_KEY_NUM_LOCK,
        GLFW_KEY_SCROLL_LOCK,GLFW_KEY_PRINT_SCREEN,GLFW_KEY_PAUSE
    };
    if (key>=KBD_UP && key<=KBD_PAUSE) return special[key-KBD_UP];
    if (key>=KBD_F1 && key<=KBD_F12) return GLFW_KEY_F1+key-KBD_F1;
    if (key>=KBD_KP0 && key<=KBD_KP9) return GLFW_KEY_KP_0+key-KBD_KP0;
    switch (key) {
        case KBD_ESCAPE:return GLFW_KEY_ESCAPE;
        case KBD_TAB:return GLFW_KEY_TAB;
        case KBD_ENTER:return GLFW_KEY_ENTER;
        case KBD_BACKSPACE:return GLFW_KEY_BACKSPACE;
        case KBD_KP_ENTER:return GLFW_KEY_KP_ENTER;
        case KBD_KP_DOT:return GLFW_KEY_KP_DECIMAL;
        case KBD_KP_PLUS:return GLFW_KEY_KP_ADD;
        case KBD_KP_MINUS:return GLFW_KEY_KP_SUBTRACT;
        case KBD_KP_MULTIPLY:return GLFW_KEY_KP_MULTIPLY;
        case KBD_KP_DIVIDE:return GLFW_KEY_KP_DIVIDE;
    }
    if (key>='a' && key<='z') return key-32;
    return key>=32 && key<127 ? key : GLFW_KEY_UNKNOWN;
}
static int modifiers(void) {
    return ((active->keys[GLFW_KEY_LEFT_SHIFT] || active->keys[GLFW_KEY_RIGHT_SHIFT])?GLFW_MOD_SHIFT:0) |
           ((active->keys[GLFW_KEY_LEFT_CONTROL] || active->keys[GLFW_KEY_RIGHT_CONTROL])?GLFW_MOD_CONTROL:0) |
           ((active->keys[GLFW_KEY_LEFT_ALT] || active->keys[GLFW_KEY_RIGHT_ALT])?GLFW_MOD_ALT:0);
}
static int pump(void) {
    OsWindowEvent e;
    int count=0;
    while (active && count<64 && edos_display_poll(&display,&e)) {
        count++;
        if (e.type==OS_KEY) {
            int key=translate(e.a);
            _glfwInputKey(active,key,e.a,e.b?GLFW_PRESS:GLFW_RELEASE,modifiers());
            if (active && e.b && e.a>=32 && e.a<127) {
                int c=e.a,mods=modifiers();
                if (mods&GLFW_MOD_SHIFT) {
                    const char *plain="1234567890-=[]\\;',./`";
                    const char *p=strchr(plain,c);
                    if (p) c="!@#$%^&*()_+{}|:\"<>?~"[p-plain];
                    else if (c>='a' && c<='z') c-=32;
                }
                _glfwInputChar(active,c,mods,!(mods&(GLFW_MOD_ALT|GLFW_MOD_CONTROL)));
            }
        } else if (e.type==OS_POINTER) {
            display.x=e.a&65535; display.y=e.a>>16;
            _glfwSetCursorPosNull(active,display.x,display.y);
            _glfwInputCursorPos(active,display.x,display.y);
            for (int b=0;active && b<3;b++) if ((display.buttons^e.b)&(1<<b))
                _glfwInputMouseClick(active,b,(e.b>>b)&1,modifiers());
            display.buttons=e.b;
        } else if (e.type==OS_WINDOW_CLOSE) _glfwInputWindowCloseRequest(active);
        else if (e.type==OS_RESIZE && active->resizable) _glfwSetWindowSizeNull(active,e.a,e.b);
    }
    return count;
}
static void pollEvents(void) { pump(); }
static void post(void) { wake=1; }
static void waitTimeout(double timeout) {
    double start=glfwGetTime();
    while (active && !wake && !pump() && (timeout<0 || glfwGetTime()-start<timeout)) usleep(1000);
    wake=0;
}
static void waitEvents(void) { waitTimeout(-1); }

GLFWbool connectEdos(int id,_GLFWplatform *p) {
    if (!_glfwConnectNull(id,p)) return GLFW_FALSE;
    p->platformID=GLFW_PLATFORM_EFI64DOS;
    p->createWindow=create;
    p->destroyWindow=destroy;
    p->pollEvents=pollEvents;
    p->waitEvents=waitEvents;
    p->waitEventsTimeout=waitTimeout;
    p->postEmptyEvent=post;
    return GLFW_TRUE;
}
