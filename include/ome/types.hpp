#pragma once

#include <cstdint>

namespace ome
{
    // Alias for fast, lock free queue friendly size type.
    using OrderId = uint64_t;
    using InstrumentId = uint32_t;
    using Price = uint64_t;
    using Quantity = uint64_t;
    using Timestamp = uint64_t; // Nanoseconds since epoch.
    using AccountId = uint32_t;

    enum class Side : uint8_t
    {
        Buy = 1,
        Sell = 2
    };

    enum class OrderType : uint8_t
    {
        Market,
        Limit,
        IOC,
        FOK,
        Stop,
        StopLimit
    };

    enum class TimeInForce : uint8_t
    {
        Day,
        GTC, // Good Till Cancelled
        IOC, // Immediate Or Cancel
        FOK,  // Fill Or Kill
        GTD   // Good Till Date
    };

    enum class OrderStatus : uint8_t
    {
        PendingNew,
        New,
        PartiallyFilled,
        Filled,
        Cancelled,
        Rejected,
        Expired
    };

} // namespace ome