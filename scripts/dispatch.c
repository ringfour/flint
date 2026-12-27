#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
static pthread_once_t once=PTHREAD_ONCE_INIT;
static PFN_vkGetInstanceProcAddr lookup;
static void load_driver(void) {
    extern VkResult vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t*);
    extern PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance,const char *);
    uint32_t v=7;
    if(vk_icdNegotiateLoaderICDInterfaceVersion(&v)!=VK_SUCCESS || v<5 || v>7) return;
    lookup=vk_icdGetInstanceProcAddr;
    fprintf(stderr,"Flint ICD static KosmicKrisp interface %u\n",v);
}
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance i,const char *name){
    pthread_once(&once,load_driver);
    if(!lookup){fprintf(stderr,"KosmicKrisp unavailable\n");abort();}
    return lookup(i,name);
}
#ifdef FLINT_CHECK
int main(void){
    pthread_once(&once,load_driver);
    if(!lookup)return 1;
    PFN_vkCreateInstance create=(PFN_vkCreateInstance)lookup(NULL,"vkCreateInstance");
    VkApplicationInfo a={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_2};
    VkInstanceCreateInfo ci={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&a};
    VkInstance i;
    if(!create || create(&ci,NULL,&i)) return 2;
    PFN_vkEnumeratePhysicalDevices enumerate=(void*)lookup(i,"vkEnumeratePhysicalDevices");
    PFN_vkGetPhysicalDeviceProperties props=(void*)lookup(i,"vkGetPhysicalDeviceProperties");
    VkPhysicalDevice gpu; uint32_t n=1;
    if(enumerate(i,&n,&gpu)||!n)return 3;
    VkPhysicalDeviceProperties p; props(gpu,&p);
    printf("%s vendor=%x API=%u.%u\n",p.deviceName,p.vendorID,VK_VERSION_MAJOR(p.apiVersion),VK_VERSION_MINOR(p.apiVersion));
    ((PFN_vkDestroyInstance)lookup(i,"vkDestroyInstance"))(i,NULL);
    return p.vendorID!=0x106b;
}
#endif
