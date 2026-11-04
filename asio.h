#pragma once

#ifdef DECHAMPS_ASIOUTIL_BUILD
#include <common/asiosys.h>

#include <common/asio.h>
#else
#include <dechamps_ASIOUtil/asiosdk/asiosys.h>

#include <dechamps_ASIOUtil/asiosdk/asio.h>
#endif

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace dechamps_ASIOUtil
{
    template <typename ASIOInt64>
    [[nodiscard]] std::int64_t ASIOToInt64(ASIOInt64) noexcept;
    template <typename ASIOInt64>
    [[nodiscard]] ASIOInt64 Int64ToASIO(std::int64_t) noexcept;

    [[nodiscard]] std::string GetASIOErrorString(ASIOError error);

    [[nodiscard]] std::string GetASIOSampleTypeString(ASIOSampleType sampleType);
    [[nodiscard]] std::optional<std::size_t> GetASIOSampleSize(ASIOSampleType sampleType);

    [[nodiscard]] std::string GetASIOFutureSelectorString(long selector);
    [[nodiscard]] std::string GetASIOMessageSelectorString(long selector);

    [[nodiscard]] std::string GetAsioTimeInfoFlagsString(unsigned long timeInfoFlags);
    [[nodiscard]] std::string GetASIOTimeCodeFlagsString(unsigned long timeCodeFlags);

    [[nodiscard]] std::string DescribeASIOTimeInfo(const AsioTimeInfo& asioTimeInfo);
    [[nodiscard]] std::string DescribeASIOTimeCode(const ASIOTimeCode& asioTimeCode);
    [[nodiscard]] std::string DescribeASIOTime(const ASIOTime& asioTime);

}