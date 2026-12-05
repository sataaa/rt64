//
// RT64
//

#include "rt64_offscreen_swap_chain.h"

namespace RT64 {
    static const uint32_t BytesPerPixel = 4;
    static const uint32_t RowAlignment = 256; // What D3D12 needs for a buffer that is the target of a texture copy.

    static OffscreenOutput offscreenOutput;
    std::atomic<uint64_t> offscreenSkippedFrames = 0;

    void SetOffscreenOutput(const OffscreenOutput &output) {
        offscreenOutput = output;
    }

    const OffscreenOutput &GetOffscreenOutput() {
        return offscreenOutput;
    }

    OffscreenSwapChain::OffscreenSwapChain(RenderDevice *device, RenderWindow renderWindow, RenderFormat format, const OffscreenOutput &output) {
        this->output = output;
        this->renderWindow = renderWindow;
        rowBytes = (output.width * BytesPerPixel + RowAlignment - 1) & ~(RowAlignment - 1);
        texture = device->createTexture(RenderTextureDesc::ColorTarget(output.width, output.height, format));
        texture->setName("Offscreen Output");
        readbackBuffer = device->createBuffer(RenderBufferDesc::ReadbackBuffer(uint64_t(rowBytes) * output.height));
        readbackBuffer->setName("Offscreen Output Readback");
    }

    void OffscreenSwapChain::copyToMemory(RenderCommandList *commandList) {
        commandList->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(texture.get(), RenderTextureLayout::COPY_SOURCE));
        commandList->copyTextureRegion(
            RenderTextureCopyLocation::PlacedFootprint(readbackBuffer.get(), RenderFormat::B8G8R8A8_UNORM, output.width, output.height, 1, rowBytes / BytesPerPixel),
            RenderTextureCopyLocation::Subresource(texture.get()));
    }

    bool OffscreenSwapChain::acquireTexture(RenderCommandSemaphore *signalSemaphore, uint32_t *textureIndex) {
        *textureIndex = 0;
        return true;
    }

    bool OffscreenSwapChain::present(uint32_t textureIndex, RenderCommandSemaphore **waitSemaphores, uint32_t waitSemaphoreCount) {
        const void *pixels = readbackBuffer->map();
        if (pixels != nullptr) {
            frame.pixels = static_cast<const uint8_t *>(pixels);
            frame.width = output.width;
            frame.height = output.height;
            frame.rowBytes = rowBytes;
            output.callback(frame);

            const RenderRange nothingWritten(0, 0);
            readbackBuffer->unmap(0, &nothingWritten);
        }

        return true;
    }
};
