#version 450
layout(push_constant) uniform Frame {float angle; float aspect; int reverse;} f;
layout(location=0) out vec3 color;
void main(){
 vec2 p=vec2[](vec2(0,.65),vec2(-.56,-.325),vec2(.56,-.325))[gl_VertexIndex];
 color=vec3[](vec3(1,.4,.1),vec3(.1,1,.6),vec3(.25,.55,1))[gl_VertexIndex];
 float c=cos(f.angle),s=sin(f.angle);
 vec2 a=mat2(c,s,-s,c)*p;
 gl_Position=vec4(a.x/f.aspect,-a.y,0,1);
}
