//
// RT64
//

#pragma once

#include "rhi/rt64_render_interface.h"

#include <atomic>
#include <chrono>

namespace RT64 {
    // One finished picture. The pixels are only valid during the callback.
    struct OffscreenFrame {
        const uint8_t *pixels = nullptr; // B8G8R8A8, top row first.
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t rowBytes = 0;
        std::chrono::steady_clock::time_point screenTime; // When the VI asked for this picture.
        std::chrono::steady_clock::time_point drawTime; // When drawing it into the output texture started.
    };

    // Called from the present thread.
    using OffscreenFrameCallback = void(const OffscreenFrame &frame);

    struct OffscreenOutput {
        uint32_t width = 0;
        uint32_t height = 0;
        OffscreenFrameCallback *callback = nullptr;
    };

    // Must be set before Application::setup(). The application then never creates a swap chain for its window:
    // every picture is drawn into a texture of this size, copied to memory and handed to the callback. Nothing
    // waits for a display, so the window can stay hidden.
    void SetOffscreenOutput(const OffscreenOutput &output);
    const OffscreenOutput &GetOffscreenOutput();

    // Pictures that were never drawn because a newer one was already waiting.
    extern std::atomic<uint64_t> offscreenSkippedFrames;

    struct OffscreenSwapChain : RenderSwapChain {
        OffscreenOutput output;
        RenderWindow renderWindow = {};
        uint32_t rowBytes = 0;
        std::unique_ptr<RenderTexture> texture;
        std::unique_ptr<RenderBuffer> readbackBuffer;
        OffscreenFrame frame;

        OffscreenSwapChain(RenderDevice *device, RenderWindow renderWindow, RenderFormat format, const OffscreenOutput &output);

        // Records the copy of the texture to memory. The caller must wait for the command list before present().
        void copyToMemory(RenderCommandList *commandList);

        bool present(uint32_t textureIndex, RenderCommandSemaphore **waitSemaphores, uint32_t waitSemaphoreCount) override;
        void wait() override { }
        bool resize() override { return true; }
        bool needsResize() const override { return false; }
        void setVsyncEnabled(bool vsyncEnabled) override { }
        bool isVsyncEnabled() const override { return false; }
        uint32_t getWidth() const override { return output.width; }
        uint32_t getHeight() const override { return output.height; }
        RenderTexture *getTexture(uint32_t textureIndex) override { return texture.get(); }
        uint32_t getTextureCount() const override { return 1; }
        bool acquireTexture(RenderCommandSemaphore *signalSemaphore, uint32_t *textureIndex) override;
        RenderWindow getWindow() const override { return renderWindow; }
        bool isEmpty() const override { return false; }
        uint32_t getRefreshRate() const override { return 0; }
    };
};
