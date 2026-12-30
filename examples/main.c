// SPDX-License-Identifier: MIT
#include <GLFW/glfw3edos.h>
#include <stdio.h>
static int down,up,clicks,x=210,y=140;
static void key(GLFWwindow *w,int k,int scan,int action,int mods) {
    if (k==GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w,1);
    else if (action==GLFW_PRESS) down++;
    else if (action==GLFW_RELEASE) up++;
}
static void cursor(GLFWwindow *w,double a,double b) {x=(int)a; y=(int)b;}
static void button(GLFWwindow *w,int b,int action,int mods) {if (action==GLFW_PRESS) clicks++;}
static void error(int code,const char *why) {printf("GLFW %d: %s\n",code,why);}
int main(void) {
    glfwSetErrorCallback(error);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);
    GLFWwindow *w=glfwCreateWindow(420,280,"GLFW | Orbit",NULL,NULL);
    if (!w) return 1;
    glfwSetKeyCallback(w,key);
    glfwSetCursorPosCallback(w,cursor);
    glfwSetMouseButtonCallback(w,button);
    while (!glfwWindowShouldClose(w)) {
        int width,height;
        uint32_t *pixels=glfwGetEDOSFramebuffer(w,&width,&height);
        if (!pixels) return 2;
        for (int j=0;j<height;j++) for (int i=0;i<width;i++) {
            int dx=i-x,dy=j-y,r=dx*dx+dy*dy;
            pixels[j*width+i]=r<64?0xffffff:r<3600?(clicks%2?0xff5f59:0xffbb51):
                (r>7000 && r<7400)?0x6ae2cf:(down%2?0x443376:0x173759);
        }
        if (!glfwPresentEDOS(w)) return 3;
        glfwWaitEventsTimeout(0.03);
    }
    glfwDestroyWindow(w);
    glfwTerminate();
    printf("GLFW down %d up %d clicks %d\n",down,up,clicks);
    return 0;
}
