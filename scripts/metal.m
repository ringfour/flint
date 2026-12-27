#import <Metal/Metal.h>
int main(){@autoreleasepool{
id<MTLDevice> d=MTLCreateSystemDefaultDevice();
NSError *e=nil;
id lib=[d newLibraryWithSource:@"#include <metal_stdlib>\nusing namespace metal; kernel void test(){}" options:nil error:&e];
NSLog(@"%@ %@",d.name,e);
return lib?0:1;}}
