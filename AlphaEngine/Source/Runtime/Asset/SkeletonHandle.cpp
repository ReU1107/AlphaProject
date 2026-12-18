#include "SkeletonHandle.h"
#include "Animation/Skeleton.h"

namespace Alpha
{
	SkeletonHandle::~SkeletonHandle() = default;

	void SkeletonHandle::SetSkeleton(TUnique<Animation::Skeleton>&& skeleton)
    {
        m_skeleton = std::move(skeleton);
    }
}
