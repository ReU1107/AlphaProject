#pragma once
#include "Core/Common.h"

namespace Alpha
{
    class RenderCore;
    class CommandList;
    class Buffer;
    class TransientBufferAllocator;


    class FrameDataUploader
    {
    private:

        TUnique<TransientBufferAllocator> m_staging_allocator{ nullptr };

    public:
        ~FrameDataUploader();

        struct Args
        {
            RenderCore* render_core{ nullptr };

            UInt64 buffer_size{ 0 };
        };

        bool Initialize(const Args& args);
        void Finalize();

        void Reset(UInt32 current_buffer_index);

        void UploadBuffer(CommandList* command_list, Buffer* buffer, UInt64 offset, const void* data, UInt64 size);
    };

}