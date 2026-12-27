#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <EGL/egl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s GL=%x EGL=%x\n",__LINE__,#x,glGetError(),eglGetError());exit(1);} } while(0)
static void add(GLuint p, GLenum type, const char *src){
 GLuint s=glCreateShader(type);
 glShaderSource(s,1,&src,NULL); glCompileShader(s);
 GLint ok; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){char msg[4096];glGetShaderInfoLog(s,sizeof msg,NULL,msg);puts(msg);exit(2);}
 glAttachShader(p,s);glDeleteShader(s);
}
static void link_program(GLuint p){
 glLinkProgram(p); GLint ok; glGetProgramiv(p,GL_LINK_STATUS,&ok);
 if(!ok){char msg[4096];glGetProgramInfoLog(p,sizeof msg,NULL,msg);puts(msg);exit(3);}
 glUseProgram(p);
}
static void feedback(int geometry){
 GLuint p=glCreateProgram();
 add(p,GL_VERTEX_SHADER,"#version 330 core\nout float vs; void main(){vs=float(gl_VertexID+2);gl_Position=vec4(0,0,0,1);}");
 if(geometry)add(p,GL_GEOMETRY_SHADER,"#version 330 core\nlayout(points) in; layout(triangle_strip,max_vertices=3) out; in float vs[]; out float result; void main(){for(int i=0;i<3;i++){result=vs[0]*10.0+float(i);gl_Position=vec4(i==1?3.0:-1.0,i==2?3.0:-1.0,0,1);EmitVertex();}EndPrimitive();}");
 add(p,GL_FRAGMENT_SHADER,"#version 330 core\nout vec4 color;void main(){color=vec4(1,0,1,1);}");
 const char *vary=geometry?"result":"vs";glTransformFeedbackVaryings(p,1,&vary,GL_INTERLEAVED_ATTRIBS);link_program(p);
 GLuint buf,q;glGenBuffers(1,&buf);glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,buf);
 glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER,64,NULL,GL_STREAM_READ);
 glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,buf);
 glGenQueries(1,&q);
 glBeginQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN,q);
 glBeginTransformFeedback(geometry?GL_TRIANGLES:GL_POINTS);
 glDrawArrays(GL_POINTS,0,geometry?1:3);
 glEndTransformFeedback(); glEndQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN);
 GLuint count;glGetQueryObjectuiv(q,GL_QUERY_RESULT,&count);
 float f[3]={};glGetBufferSubData(GL_TRANSFORM_FEEDBACK_BUFFER,0,sizeof f,f);
 printf("geometry=%d primitives=%u feedback=%g,%g,%g\n",geometry,count,f[0],f[1],f[2]);
 CHECK(count==(geometry?1:3));
 for(int i=0;i<3;i++)CHECK(f[i]==(geometry?20:2)+i);
 if(geometry){unsigned char c[4];glReadPixels(8,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c);printf("pixel=%u,%u,%u,%u\n",c[0],c[1],c[2],c[3]); CHECK(c[0]==255&&c[1]==0&&c[2]==255&&c[3]==255);}
 CHECK(glGetError()==GL_NO_ERROR);
 glDeleteQueries(1,&q);glDeleteBuffers(1,&buf);glDeleteProgram(p);
}
#ifdef TEST_GL46
#define COMPUTE_VERSION "#version 460 core"
#define MINOR 6
#else
#define COMPUTE_VERSION "#version 430 core"
#define MINOR 3
#endif
static void rgb32(void){
 GLuint p=glCreateProgram();
 add(p,GL_COMPUTE_SHADER,
 COMPUTE_VERSION "\n"
 "layout(local_size_x=1) in;\n"
 "layout(binding=0) uniform samplerBuffer f;\n"
 "layout(binding=1) uniform isamplerBuffer s;\n"
 "layout(binding=2) uniform usamplerBuffer u;\n"
 "layout(std430,binding=0) buffer Output { ivec4 result[]; };\n"
 "void main(){int i=int(gl_GlobalInvocationID.x);"
 "result[4*i]=ivec4(texelFetch(f,i));"
 "result[4*i+1]=texelFetch(s,i);"
 "result[4*i+2]=ivec4(texelFetch(u,i));"
 "result[4*i+3]=ivec4(textureSize(f),textureSize(s),textureSize(u),i);}");
 link_program(p);
 GLuint buf[4],tex[3];glGenBuffers(4,buf);glGenTextures(3,tex);
 GLenum formats[]={GL_RGB32F,GL_RGB32I,GL_RGB32UI};
 GLint align=0; glGetIntegerv(GL_TEXTURE_BUFFER_OFFSET_ALIGNMENT,&align);
 CHECK(align>0 && align<=4096);
 printf("texture buffer offset alignment %d\n",align);
 for(int j=0;j<3;j++){
   float vals[9];int integers[9];
   for(int i=0;i<9;i++){vals[i]=i+1;integers[i]=(j==1?-1:1)*(10*j+i+1);}
   glActiveTexture(GL_TEXTURE0+j);glBindTexture(GL_TEXTURE_BUFFER,tex[j]);
   glBindBuffer(GL_TEXTURE_BUFFER,buf[j]);
   glBufferData(GL_TEXTURE_BUFFER,align+36,NULL,GL_STATIC_DRAW);
   glBufferSubData(GL_TEXTURE_BUFFER,align,36,j?(void*)integers:(void*)vals);
   glTexBufferRange(GL_TEXTURE_BUFFER,formats[j],buf[j],align,36);
   CHECK(glGetError()==GL_NO_ERROR);
 }
 int out[3][4][4]={};
 glBindBuffer(GL_SHADER_STORAGE_BUFFER,buf[3]);
 glBufferData(GL_SHADER_STORAGE_BUFFER,sizeof out,out,GL_DYNAMIC_READ);
 glBindBufferBase(GL_SHADER_STORAGE_BUFFER,0,buf[3]);
 glDispatchCompute(3,1,1);
 glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
 glGetBufferSubData(GL_SHADER_STORAGE_BUFFER,0,sizeof out,out);
 CHECK(glGetError()==GL_NO_ERROR);
 for(int i=0;i<3;i++)for(int j=0;j<4;j++){
    printf("element %d %s = %d %d %d %d\n",i,((const char*[]){"float","int","uint","sizes"})[j],out[i][j][0],out[i][j][1],out[i][j][2],out[i][j][3]);
    for(int k=0;k<4;k++){
       int expected=j==3?(k==3?i:3):k==3?1:(j==1?-1:1)*(10*j+i*3+k+1);
       CHECK(out[i][j][k]==expected);
    }
 }
 glDeleteProgram(p);glDeleteTextures(3,tex);glDeleteBuffers(4,buf);
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);
 int major=argc>1?atoi(argv[1]):3;
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);
 CHECK(eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_API));
 EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,major,EGL_CONTEXT_MINOR_VERSION,MINOR,EGL_CONTEXT_OPENGL_PROFILE_MASK,argc>2?EGL_CONTEXT_OPENGL_COMPATIBILITY_PROFILE_BIT:EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
 EGLContext ctx=eglCreateContext(d,(EGLConfig)0,EGL_NO_CONTEXT,attr);
 CHECK(ctx&&eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx));
 const char *r=(const char*)glGetString(GL_RENDERER);
 printf("%s %s\n",r,glGetString(GL_VERSION));CHECK(strstr(r,"zink")&&strstr(r,"Venus")&&strstr(r,"Apple"));
 GLint profile,ma,mi;
 glGetIntegerv(GL_CONTEXT_PROFILE_MASK,&profile);
 glGetIntegerv(GL_MAJOR_VERSION,&ma);glGetIntegerv(GL_MINOR_VERSION,&mi);
 CHECK(ma>major || (ma==major && mi>=MINOR));
 CHECK(profile & (argc>2?GL_CONTEXT_COMPATIBILITY_PROFILE_BIT:GL_CONTEXT_CORE_PROFILE_BIT));
 printf("requested=%d.%d GLSL=%s compute=%s\n",major,MINOR,glGetString(GL_SHADING_LANGUAGE_VERSION),major>=4?COMPUTE_VERSION:"none");
 GLuint vao,fb,rb; glGenVertexArrays(1,&vao);glBindVertexArray(vao);
 glGenFramebuffers(1,&fb);glBindFramebuffer(GL_FRAMEBUFFER,fb);
 glGenRenderbuffers(1,&rb);glBindRenderbuffer(GL_RENDERBUFFER,rb);glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,16,16);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
 CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 glViewport(0,0,16,16);glClear(GL_COLOR_BUFFER_BIT);
 feedback(0);feedback(1);
 if(major>=4)rgb32();
 eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,ctx);eglTerminate(d);
 puts("PASS");
}
