#include <SDL3/SDL.h>
#include <SDL3/SDL_metal.h>

#include "instance.h"

#include <iostream>
#include <fstream>
#include <sstream>

struct Vertices {
    float position[3];
    float normal[3];
    float uv[2];
};

Vertices triangle[] = {
    {{ 0.0f,  0.5f, 0.0f}, {}, {}},
    {{-0.5f, -0.5f, 0.0f}, {}, {}},
    {{ 0.5f, -0.5f, 0.0f}, {}, {}},
};

int main() {

    MetalInstance instance;

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("test", 800, 600, SDL_WINDOW_METAL | SDL_WINDOW_RESIZABLE);

    if (!window) return -1;

    SDL_MetalView metalView = SDL_Metal_CreateView(window);
    CA::MetalLayer* layer = static_cast<CA::MetalLayer*>(SDL_Metal_GetLayer(metalView));
    layer->setPixelFormat(MTL::PixelFormat::PixelFormatRGBA16Float);
    layer->setMaximumDrawableCount(2);
    layer->setDevice(instance.device);
    // we do a little trolling
    layer->setWantsExtendedDynamicRangeContent(true);

    MTL::Buffer* vertexBuffer = instance.device->newBuffer(triangle, sizeof(triangle), MTL::ResourceStorageModeShared);
    
    MTL::VertexDescriptor* vertexDescriptor = MTL::VertexDescriptor::alloc()->init();

    MTL::VertexAttributeDescriptor* posAttr = vertexDescriptor->attributes()->object(0);
    posAttr->setFormat(MTL::VertexFormat::VertexFormatFloat3);
    posAttr->setOffset(0);
    posAttr->setBufferIndex(0);

    MTL::VertexAttributeDescriptor* normAttr = vertexDescriptor->attributes()->object(1);
    normAttr->setFormat(MTL::VertexFormat::VertexFormatFloat3);
    normAttr->setOffset(12);
    normAttr->setBufferIndex(0);
    
    MTL::VertexAttributeDescriptor* uvAttr = vertexDescriptor->attributes()->object(2);
    uvAttr->setFormat(MTL::VertexFormat::VertexFormatFloat2);
    uvAttr->setOffset(24);
    uvAttr->setBufferIndex(0);

    MTL::VertexBufferLayoutDescriptor* layout0 = vertexDescriptor->layouts()->object(0);
    layout0->setStride(sizeof(Vertices));

    std::ifstream file("triangle.metal");
    std::stringstream ss;
    ss << file.rdbuf();
    std::string src = ss.str();

    NS::Error* error = nullptr;
    MTL::Library* library = instance.device->newLibrary(
        NS::String::string(src.c_str(), NS::UTF8StringEncoding), nullptr, &error);
    if (!library) {
        std::cerr << error->localizedDescription()->utf8String() << std::endl;
        return -1;
    }

    MTL::Function* vertFn = library->newFunction(NS::String::string("vertexMain", NS::UTF8StringEncoding));
    MTL::Function* fragFn = library->newFunction(NS::String::string("fragmentMain", NS::UTF8StringEncoding));


    MTL::RenderPipelineDescriptor* triangleRPLD = MTL::RenderPipelineDescriptor::alloc()->init();
    triangleRPLD->setVertexDescriptor(vertexDescriptor);
    triangleRPLD->setVertexFunction(vertFn);
    triangleRPLD->setFragmentFunction(fragFn);
    triangleRPLD->colorAttachments()->object(0)->setPixelFormat(MTL::PixelFormat::PixelFormatRGBA16Float);
    auto triangleRPS = instance.device->newRenderPipelineState(triangleRPLD, &error);

    MTL::RenderPassDescriptor* clearScreenPD = MTL::RenderPassDescriptor::alloc()->init();
    clearScreenPD->colorAttachments()->object(0)->setClearColor(MTL::ClearColor(1.5f,1.5f,1.5f,1.5f));
    clearScreenPD->colorAttachments()->object(0)->setLoadAction(MTL::LoadActionClear);

    bool shouldClose = false;
    while (!shouldClose) {

        // These autorelease pools nest by the way!!!
        NS::AutoreleasePool* loopPool = NS::AutoreleasePool::alloc()->init();

        CA::MetalDrawable* mainpass = layer->nextDrawable();

        clearScreenPD->colorAttachments()->object(0)->setTexture(mainpass->texture());

        // Per frame
        MTL::CommandBuffer* commandBuffer = instance.cmdq->commandBuffer();
        // Per pass, this is like a scope
        MTL::RenderCommandEncoder* commandEncoder = commandBuffer->renderCommandEncoder(clearScreenPD);
        commandEncoder->setRenderPipelineState(triangleRPS);
        commandEncoder->setVertexBuffer(vertexBuffer, 0, 0);
        commandEncoder->drawPrimitives(MTL::PrimitiveType::PrimitiveTypeTriangle, NS::UInteger(0), NS::UInteger(3));

        commandEncoder->endEncoding();
        commandBuffer->presentDrawable(mainpass);
        commandBuffer->commit();
        commandBuffer->waitUntilCompleted();

        // Insanely important to have a pool because we are creating a buffer and encoder obj-c object.
        // each iteration, each frame, each pass.
        loopPool->release();

        SDL_Event event;

        while(SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                shouldClose = true;
            }
        }
    }

    SDL_Metal_DestroyView(metalView);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;

}