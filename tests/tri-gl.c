#define GL_GLEXT_PROTOTYPES
#include <GLFW/glfw3.h>
#include "tri.h"
int main(int argc,char **argv){
 assert(argc==4);
 int w=atoi(argv[1]),h=atoi(argv[2]),sync=atoi(argv[3]),off=sync<0;
 assert(glfwInit());
 glfwWindowHint(GLFW_VISIBLE,!off);
 glfwWindowHint(GLFW_RESIZABLE,GLFW_FALSE);
 GLFWwindow *win=glfwCreateWindow(off?32:w,off?32:h,"Flint GL triangle",NULL,NULL);
 assert(win);glfwMakeContextCurrent(win);
 const char *r=(const char*)glGetString(GL_RENDERER);
 printf("GL_RENDERER %s\n",r);fflush(stdout);
 assert(strstr(r,"Apple")&&strstr(r,"Venus")&&strstr(r,"zink"));
 if(off){
  GLuint f,tex;glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);
  glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 }else{glfwSwapInterval(sync);glfwGetFramebufferSize(win,&w,&h);}
 printf("SIZE %d %d\n",w,h);
 glViewport(0,0,w,h);glClearColor(.06,.09,.16,1);
 double base=stamp();
 for(;;){
  double t=stamp();
  glClear(GL_COLOR_BUFFER_BIT);glLoadIdentity();glScalef((float)h/w,1,1);glRotatef((t-base)*90,0,0,1);
  glBegin(GL_TRIANGLES);
  glColor3f(1,.4,.1);glVertex2f(0,.65);
  glColor3f(.1,1,.6);glVertex2f(-.56,-.325);
  glColor3f(.25,.55,1);glVertex2f(.56,-.325);
  glEnd();glFinish();
  double a=stamp();
  if(!off){glfwSwapBuffers(win);glfwPollEvents();}
  if(!record(t,a,stamp()))break;
 }
 assert(!glGetError());report();glfwTerminate();
}
