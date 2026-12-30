#include "RenderCore.h"
#include "TransientBufferAllocator.h"
#include "CommandList.h"
#include "CommandQueue.h"
#include "Timeline.h"
#include "Buffer.h"
#include "FrameDataUploader.h"

#include "Util.h"

namespace Alpha
{
    FrameDataUploader::~FrameDataUploader() = default;

    bool FrameDataUploader::Initialize(const Args& args)
    {
        m_staging_allocator = CreateTransientAllocator(args.render_core, 4, args.buffer_size, EBufferPresetType::Upload, "FrameDataUploader");

        return true;
    }

    void FrameDataUploader::Finalize()
    {
        m_staging_allocator.reset();
    }

    void FrameDataUploader::Reset(UInt32 current_buffer_index)
    {
        m_staging_allocator->Reset(current_buffer_index);
    }

    void FrameDataUploader::UploadBuffer(CommandList* command_list, Buffer* buffer, UInt64 offset, const void* data, UInt64 size)
    {
        UInt64 src_offset = 0;

        auto* ptr = m_staging_allocator->Allocate(size, &src_offset);

        memcpy(ptr, data, size);

        command_list->Transition(buffer, ERHIResourceState::CopyDestination);

        command_list->CopyBufferRegion(m_staging_allocator->GetBuffer(), src_offset, buffer, offset, size);

    }

}