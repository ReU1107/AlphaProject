#pragma once

#ifdef __cplusplus

#include <cstdint>
#include <cstddef>

namespace Alpha
{
    using UInt8 = std::uint8_t;
    using UInt16 = std::uint16_t;
    using UInt32 = std::uint32_t;
    using UInt64 = std::uint64_t;

    using Int8 = std::int8_t;
    using Int16 = std::int16_t;
    using Int32 = std::int32_t;
    using Int64 = std::int64_t;

    // HLSL用
    using uint = UInt32;

    // かっこつけて用意したんだけど辞める;;
    using USize = std::size_t;
    using Float = float;
    using Bool = bool;
}

#define SHARED_CONST inline constexpr

#else

// HLSL
#define SHARED_CONST static const

#endif