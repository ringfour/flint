#include <vulkan/vulkan.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <time.h>
#define VK(x) do { VkResult r=(x); if(r!=VK_SUCCESS){fprintf(stderr,"%s: %d\n",#x,r);exit(1);} }while(0)
#include <GLFW/glfw3.h>
#include "tri.h"
static VkPhysicalDevice gpu;
static VkDevice dev;
static VkDeviceMemory memory(VkMemoryRequirements req,VkMemoryPropertyFlags flags){
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu,&mp);
    for(unsigned i=0;i<mp.memoryTypeCount;i++){
        if((req.memoryTypeBits&(1u<<i)) && (mp.memoryTypes[i].propertyFlags&flags)==flags){
            VkDeviceMemory mem;
            VkMemoryAllocateInfo a={VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,NULL,req.size,i};
            VK(vkAllocateMemory(dev,&a,NULL,&mem));
            return mem;
        }
    }
    fprintf(stderr,"No compatible memory: mask=%x flags=%x\n",req.memoryTypeBits,flags);
    exit(1);
}
static VkShaderModule shader(const char *path){
    FILE *f=fopen(path,"rb"); assert(f);
    uint32_t code[8192];
    size_t n=fread(code,1,sizeof code,f);
    assert(feof(f) && n && n%4==0);
    fclose(f);
    VkShaderModuleCreateInfo ci={VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,NULL,0,n,code};
    VkShaderModule module;
    VK(vkCreateShaderModule(dev,&ci,NULL,&module));
    return module;
}
static double now(void){
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec+t.tv_nsec/1e9;
}
int main(int argc,char **argv){
    setbuf(stdout,NULL);
    assert(argc==4);
    int W=atoi(argv[1]),H=atoi(argv[2]),sync=atoi(argv[3]),off=sync<0;
    GLFWwindow *win=NULL;
    VkSurfaceKHR surface=0;
    if(!off){
        assert(glfwInit());
        glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE,GLFW_FALSE);
        win=glfwCreateWindow(W,H,"Flint Vulkan triangle",NULL,NULL);assert(win);
    }
    VkInstance instance;
    VkApplicationInfo app={VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_1};
    VkInstanceCreateInfo ic={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app};
    if(!off)ic.ppEnabledExtensionNames=glfwGetRequiredInstanceExtensions(&ic.enabledExtensionCount);
    VK(vkCreateInstance(&ic,NULL,&instance));
    VkPhysicalDevice devices[16];
    uint32_t count=16;
    VK(vkEnumeratePhysicalDevices(instance,&count,devices));
    for(unsigned i=0;i<count;i++){
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i],&props);
        printf("device=%s vendor=%x\n",props.deviceName,props.vendorID);
        if(props.vendorID==0x106b && strstr(props.deviceName,"Venus") && strstr(props.deviceName,"Apple"))
            gpu=devices[i];
    }
    assert(gpu);
    VkQueueFamilyProperties families[32];
    count=32;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu,&count,families);
    unsigned q=0;
    while(q<count && !(families[q].queueFlags&VK_QUEUE_GRAPHICS_BIT))q++;
    assert(q<count);
    float priority=1;
    VkDeviceQueueCreateInfo qc={VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,NULL,0,q,1,&priority};
    VkDeviceCreateInfo dc={VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qc};
    const char *sw=VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    if(!off){
        VK(glfwCreateWindowSurface(instance,win,NULL,&surface));
        VkBool32 supported;
        VK(vkGetPhysicalDeviceSurfaceSupportKHR(gpu,q,surface,&supported));assert(supported);
        dc.enabledExtensionCount=1; dc.ppEnabledExtensionNames=&sw;
    }
    VK(vkCreateDevice(gpu,&dc,NULL,&dev));
    VkQueue queue;
    vkGetDeviceQueue(dev,q,0,&queue);
    VkImage images[16];
    VkDeviceMemory mem=0;
    VkSwapchainKHR chain=0;
    VkFormat fmt=VK_FORMAT_B8G8R8A8_UNORM;
    count=1;
    if(off){
        VkImageCreateInfo ci={VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,
            .format=fmt,.extent={W,H,1},.mipLevels=1,.arrayLayers=1,.samples=1,.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT};
        VK(vkCreateImage(dev,&ci,NULL,images));
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(dev,*images,&req);
        mem=memory(req,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VK(vkBindImageMemory(dev,*images,mem,0));
    }else{
        VkSurfaceCapabilitiesKHR caps;
        VK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,surface,&caps));
        VkPresentModeKHR modes[32],mode=sync?VK_PRESENT_MODE_FIFO_KHR:VK_PRESENT_MODE_IMMEDIATE_KHR;
        count=32;
        VK(vkGetPhysicalDeviceSurfacePresentModesKHR(gpu,surface,&count,modes));
        int ok=0;
        for(int i=0;i<count;i++){printf("mode %d\n",modes[i]);ok|=mode==modes[i];}
        if(!ok){puts("unsupported mode");return 2;}
        VkSurfaceFormatKHR formats[64];count=64;
        VK(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&count,formats));
        int k=0;while(k<count&&formats[k].format!=fmt)k++;
        assert(k<count);
        if(caps.currentExtent.width!=UINT32_MAX){W=caps.currentExtent.width;H=caps.currentExtent.height;}
        VkSwapchainCreateInfoKHR ci={VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,.surface=surface,
            .minImageCount=caps.minImageCount,.imageFormat=fmt,.imageColorSpace=formats[k].colorSpace,
            .imageExtent={W,H},.imageArrayLayers=1,.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .preTransform=caps.currentTransform,.compositeAlpha=caps.supportedCompositeAlpha&-caps.supportedCompositeAlpha,
            .presentMode=mode,.clipped=VK_TRUE};
        VK(vkCreateSwapchainKHR(dev,&ci,NULL,&chain));
        count=16;VK(vkGetSwapchainImagesKHR(dev,chain,&count,images));
    }
    printf("SIZE %d %d\n",W,H);
    VkAttachmentReference ref={0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentDescription desc={.format=fmt,.samples=1,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_STORE,
        .finalLayout=off?VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
    VkSubpassDescription sub={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,.pColorAttachments=&ref};
    VkRenderPassCreateInfo rc={VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,NULL,0,1,&desc,1,&sub};
    VkRenderPass pass;VK(vkCreateRenderPass(dev,&rc,NULL,&pass));
    VkFramebuffer fb[16];VkImageView views[16];
    for(int i=0;i<count;i++){
        VkImageViewCreateInfo vi={VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=images[i],
            .viewType=VK_IMAGE_VIEW_TYPE_2D,.format=fmt,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
        VK(vkCreateImageView(dev,&vi,NULL,views+i));
        VkFramebufferCreateInfo fc={VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,NULL,0,pass,1,views+i,W,H,1};
        VK(vkCreateFramebuffer(dev,&fc,NULL,fb+i));
    }
    struct Frame {float angle,aspect; int reverse;};
    VkPushConstantRange range={VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(struct Frame)};
    VkPipelineLayoutCreateInfo lc={VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.pushConstantRangeCount=1,.pPushConstantRanges=&range};
    VkPipelineLayout layout;
    VK(vkCreatePipelineLayout(dev,&lc,NULL,&layout));
    VkPipelineShaderStageCreateInfo stages[]={
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,NULL,0,VK_SHADER_STAGE_VERTEX_BIT,shader("/tmp/vert.spv"),"main",NULL},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,NULL,0,VK_SHADER_STAGE_FRAGMENT_BIT,shader("/tmp/frag.spv"),"main",NULL}};
    VkPipelineVertexInputStateCreateInfo vertex={.sType=VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly={VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkViewport vp={0,0,W,H,0,1};
    VkRect2D rect={{0,0},{W,H}};
    VkPipelineViewportStateCreateInfo viewport={VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,NULL,0,1,&vp,1,&rect};
    VkPipelineRasterizationStateCreateInfo raster={VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,.lineWidth=1};
    VkPipelineMultisampleStateCreateInfo ms={VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,.rasterizationSamples=1};
    VkPipelineDepthStencilStateCreateInfo depth={VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable=0,.depthWriteEnable=0,.depthCompareOp=VK_COMPARE_OP_LESS};
    VkPipelineColorBlendAttachmentState color={.colorWriteMask=15};
    VkPipelineColorBlendStateCreateInfo blend={VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,.attachmentCount=1,.pAttachments=&color};
    VkGraphicsPipelineCreateInfo pc={VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,.stageCount=2,.pStages=stages,
        .pVertexInputState=&vertex,.pInputAssemblyState=&assembly,.pViewportState=&viewport,.pRasterizationState=&raster,
        .pMultisampleState=&ms,.pDepthStencilState=&depth,.pColorBlendState=&blend,.layout=layout,.renderPass=pass};
    VkPipeline pipeline;
    VK(vkCreateGraphicsPipelines(dev,VK_NULL_HANDLE,1,&pc,NULL,&pipeline));
    VkCommandPool pool;
    VkCommandPoolCreateInfo poolinfo={VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,NULL,VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,q};
    VK(vkCreateCommandPool(dev,&poolinfo,NULL,&pool));
    VkCommandBuffer cmd;
    VkCommandBufferAllocateInfo alloc={VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,NULL,pool,VK_COMMAND_BUFFER_LEVEL_PRIMARY,1};
    VK(vkAllocateCommandBuffers(dev,&alloc,&cmd));
    VkFence fence;
    VkFenceCreateInfo fi={VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VK(vkCreateFence(dev,&fi,NULL,&fence));
    double base=now();
    for(;;){
        double t=stamp();
        uint32_t i=0;
        if(!off){
            VK(vkAcquireNextImageKHR(dev,chain,UINT64_MAX,0,fence,&i));
            VK(vkWaitForFences(dev,1,&fence,VK_TRUE,UINT64_MAX));
            VK(vkResetFences(dev,1,&fence));
        }
        VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        VK(vkBeginCommandBuffer(cmd,&begin));
        VkClearValue clear={.color={{.06,.09,.16,1}}};
        VkRenderPassBeginInfo render={VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,NULL,pass,fb[i],rect,1,&clear};
        vkCmdBeginRenderPass(cmd,&render,VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        struct Frame f={(now()-base)*1.57079633,(float)W/H,0};
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof f,&f);
        vkCmdDraw(cmd,3,1,0,0);
        vkCmdEndRenderPass(cmd);
        VK(vkEndCommandBuffer(cmd));
        VkSubmitInfo si={VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmd};
        VK(vkQueueSubmit(queue,1,&si,fence));
        VK(vkWaitForFences(dev,1,&fence,VK_TRUE,UINT64_MAX));
        VK(vkResetFences(dev,1,&fence));
        double a=stamp();
        if(!off){
            VkPresentInfoKHR present={VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,.swapchainCount=1,.pSwapchains=&chain,.pImageIndices=&i};
            VK(vkQueuePresentKHR(queue,&present));glfwPollEvents();
        }
        if(!record(t,a,stamp()))break;
    }
    report();
    VK(vkDeviceWaitIdle(dev));
    vkDestroyFence(dev,fence,NULL);vkDestroyCommandPool(dev,pool,NULL);
    vkDestroyPipeline(dev,pipeline,NULL);vkDestroyPipelineLayout(dev,layout,NULL);
    for(int i=0;i<2;i++)vkDestroyShaderModule(dev,stages[i].module,NULL);
    for(int i=0;i<count;i++){vkDestroyFramebuffer(dev,fb[i],NULL);vkDestroyImageView(dev,views[i],NULL);}
    vkDestroyRenderPass(dev,pass,NULL);
    if(off){vkDestroyImage(dev,*images,NULL);vkFreeMemory(dev,mem,NULL);}
    else vkDestroySwapchainKHR(dev,chain,NULL);
    vkDestroyDevice(dev,NULL);
    if(!off){vkDestroySurfaceKHR(instance,surface,NULL);glfwTerminate();}
    vkDestroyInstance(instance,NULL);
}
