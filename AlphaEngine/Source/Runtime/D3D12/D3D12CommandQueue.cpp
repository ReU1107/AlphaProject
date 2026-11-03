#include "D3D12CommandQueue.h"
#include "D3D12CommandBuffer.h"
#include "D3D12Timeline.h"
#include "RHI/Definitions.h"
#include "RHI/Constants.h"

#include "Core/String/StringUtil.h"

#if RHI_D3D12

namespace
{
	static D3D12_COMMAND_LIST_TYPE GetD3D12CommandType(Alpha::ERHICommandType type)
	{
		switch (type)
		{
		case Alpha::ERHICommandType::Direct:	return D3D12_COMMAND_LIST_TYPE_DIRECT;
		case Alpha::ERHICommandType::Bundle:	return D3D12_COMMAND_LIST_TYPE_BUNDLE;
		case Alpha::ERHICommandType::Compute:	return D3D12_COMMAND_LIST_TYPE_COMPUTE;
		case Alpha::ERHICommandType::Copy:		return D3D12_COMMAND_LIST_TYPE_COPY;
		default:
			break;
		}
		return D3D12_COMMAND_LIST_TYPE_DIRECT;
	}

}

namespace Alpha
{
	D3D12CommandQueue::D3D12CommandQueue(D3D12Device* device)
		: RHICommandQueue()
		, D3D12DeviceChild(device)
	{
	}
	
	D3D12CommandQueue::~D3D12CommandQueue()
	{
	}

	bool D3D12CommandQueue::Initialize(const RHICommandQueueDesc& desc)
	{
		HRESULT hr = S_OK;
		D3D12_COMMAND_QUEUE_DESC queue_desc = {};
		queue_desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

		queue_desc.Type = GetD3D12CommandType(desc.type);

		auto device = GetD3D12Device();
		//queue_desc.NodeMask = 0;
		queue_desc.NodeMask = device->GetNodeCount();

		hr = device->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&m_queue));

		if (ALPHA_CHECK_ERROR(SUCCEEDED(hr), "コマンドキューの作成に失敗しました"))
		{
			return false;
		}
		return true;
	}

	void D3D12CommandQueue::ExecuteCommandBuffer(RHICommandBuffer* command_buffer_)
	{
		auto command_buffer = static_cast<D3D12CommandBuffer*>(command_buffer_);

		
		auto native_list = command_buffer->GetNativeHandle();
		ID3D12CommandList* lists[] = { native_list };

		m_queue->ExecuteCommandLists(1, lists);
	}

	void D3D12CommandQueue::ExecuteCommandBuffers(std::span<RHICommandBuffer*> command_buffers)
	{
		TFixedArray<ID3D12CommandList*, MaxSubmitCommandBufferCount> lists{};
		UINT count = 0;
		for (size_t i = 0; i < command_buffers.size(); ++i)
		{
			RHICommandBuffer* command_buffer = command_buffers[i];
			if (!command_buffer)
				break;

			auto* d3d12_command_buffer = static_cast<D3D12CommandBuffer*>(command_buffer);

			lists[count++] = d3d12_command_buffer->GetNativeHandle();
		}
	
		m_queue->ExecuteCommandLists(count, lists.data());
	}

	void D3D12CommandQueue::Signal(RHITimeline* timeline_, UINT64 value)
	{
		auto timeline = static_cast<D3D12Timeline*>(timeline_);
		m_queue->Signal(timeline->GetNativeHandle(), value);
	}
	
	void D3D12CommandQueue::Wait(RHITimeline* timeline_, UINT64 value)
	{
		auto timeline = static_cast<D3D12Timeline*>(timeline_);
		m_queue->Wait(timeline->GetNativeHandle(), value);
	}

	void D3D12CommandQueue::SetName(StringView name)
	{
		std::wstring wide_name = StringUtil::ConveretToUtf16(name);

		m_queue->SetName(wide_name.c_str());
	}

	UInt64 D3D12CommandQueue::GetTimestampFrequency()
	{
		UInt64 frequency = 0;
		m_queue->GetTimestampFrequency(&frequency);

		return frequency;
	}

}

#endif
