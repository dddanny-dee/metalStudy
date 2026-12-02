#include <SDL3/SDL.h>
#include <SDL3/SDL_metal.h>

#include "instance.h"

#include <iostream>
#include <chrono>

auto now = std::chrono::high_resolution_clock::now();
auto nowSecs = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
auto tenSecsFromNow = nowSecs + std::chrono::seconds(3);

int main() {

    MetalInstance instance;

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("test", 800, 600, SDL_WINDOW_METAL);

    if (!window) return -1;

    SDL_MetalView metalView = SDL_Metal_CreateView(window);
    CA::MetalLayer* layer = static_cast<CA::MetalLayer*>(SDL_Metal_GetLayer(metalView));
    layer->setPixelFormat(MTL::PixelFormat::PixelFormatBGRA8Unorm);
    layer->setMaximumDrawableCount(2);
    layer->setDevice(instance.device);

    MTL::RenderPassDescriptor* rpDescriptor = MTL::RenderPassDescriptor::alloc()->init();

    /*
    instance.device->newLibrary()

    MTL::RenderPipelineDescriptor* rpDesc = MTL::RenderPipelineDescriptor::alloc()->init();
    rpDesc->setVertexFunction()
    rpDesc->setVertexFunction()

    MTL::RenderPipelineState* rplState = instance.device->newRenderPipelineState()
    */

    while (nowSecs <= tenSecsFromNow) {

        SDL_Event event;

        while(SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                std::cout << "you may never leave" << std::endl;
            }
        }

        // These autorelease pools nest by the way!!!
        NS::AutoreleasePool* loopPool = NS::AutoreleasePool::alloc()->init();

        auto mainpass = layer->nextDrawable();
        rpDescriptor->colorAttachments()->object(0)->setTexture(mainpass->texture());
        rpDescriptor->colorAttachments()->object(0)->setClearColor(MTL::ClearColor(1.5f,0.5f,1.5f,1.5f));
        rpDescriptor->colorAttachments()->object(0)->setLoadAction(MTL::LoadActionClear);

        // Per frame
        MTL::CommandBuffer* commandBuffer = instance.cmdq->commandBuffer();
        // Per pass, this is like a scope
        MTL::RenderCommandEncoder* commandEncoder = commandBuffer->renderCommandEncoder(rpDescriptor);

        // commandEncoder->setRenderPipelineState()

        commandEncoder->endEncoding();
        commandBuffer->presentDrawable(mainpass);
        commandBuffer->commit();
        commandBuffer->waitUntilCompleted();

        // Insanely important to have a pool because we are creating a buffer and encoder obj-c object.
        // each iteration, each frame, each pass.
        loopPool->release();

        now = std::chrono::high_resolution_clock::now();
        nowSecs = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
    }

    SDL_Metal_DestroyView(metalView);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;

}