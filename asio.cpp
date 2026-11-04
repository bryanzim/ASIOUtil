#include "asio.h"

#include <dechamps_cpputil/endian.h>
#include <dechamps_cpputil/string.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <utility>

namespace dechamps_ASIOUtil
{
    // Somewhat surprisingly, ASIO 64-bit integer data types store the most significant 32 bits half *first*, even on little endian architectures. See the ASIO SDK documentation.
    // On x86, which is little endian, that means we can't simply represent the value as an int64_t - we need to swap the two halves first.

    template <typename ASIOInt64>
    std::int64_t ASIOToInt64(ASIOInt64 asioInt64) noexcept
    {
        if constexpr (::dechamps_cpputil::endianness == ::dechamps_cpputil::Endianness::LITTLE)
        {
            std::swap(asioInt64.hi, asioInt64.lo);
        }
        std::int64_t result{};
        static_assert(sizeof asioInt64 == sizeof result);
        std::memcpy(&result, &asioInt64, sizeof result);
        return result;
    }
    template std::int64_t ASIOToInt64<ASIOTimeStamp>(ASIOTimeStamp);
    template std::int64_t ASIOToInt64<ASIOSamples>(ASIOSamples);

    template <typename ASIOInt64>
    ASIOInt64 Int64ToASIO(std::int64_t int64) noexcept
    {
        ASIOInt64 result{};
        static_assert(sizeof int64 == sizeof result);
        std::memcpy(&result, &int64, sizeof result);
        if constexpr (::dechamps_cpputil::endianness == ::dechamps_cpputil::Endianness::LITTLE)
        {
            std::swap(result.hi, result.lo);
        }
        return result;
    }
    template ASIOTimeStamp Int64ToASIO<ASIOTimeStamp>(std::int64_t);
    template ASIOSamples Int64ToASIO<ASIOSamples>(std::int64_t);

    std::string GetASIOErrorString(ASIOError error)
    {
        return ::dechamps_cpputil::EnumToString(error, {
                                                           {               ASE_OK,               "ASE_OK" },
                                                           {          ASE_SUCCESS,          "ASE_SUCCESS" },
                                                           {       ASE_NotPresent,       "ASE_NotPresent" },
                                                           {    ASE_HWMalfunction,    "ASE_HWMalfunction" },
                                                           { ASE_InvalidParameter, "ASE_InvalidParameter" },
                                                           {      ASE_InvalidMode,      "ASE_InvalidMode" },
                                                           {   ASE_SPNotAdvancing,   "ASE_SPNotAdvancing" },
                                                           {          ASE_NoClock,          "ASE_NoClock" },
                                                           {         ASE_NoMemory,         "ASE_NoMemory" },
        });
    }

    std::string GetASIOSampleTypeString(ASIOSampleType sampleType)
    {
        return ::dechamps_cpputil::EnumToString(sampleType, {
                                                                {    ASIOSTInt16MSB,    "ASIOSTInt16MSB" },
                                                                {    ASIOSTInt24MSB,    "ASIOSTInt24MSB" },
                                                                {    ASIOSTInt32MSB,    "ASIOSTInt32MSB" },
                                                                {  ASIOSTFloat32MSB,  "ASIOSTFloat32MSB" },
                                                                {  ASIOSTFloat64MSB,  "ASIOSTFloat64MSB" },
                                                                {  ASIOSTInt32MSB16,  "ASIOSTInt32MSB16" },
                                                                {  ASIOSTInt32MSB18,  "ASIOSTInt32MSB18" },
                                                                {  ASIOSTInt32MSB20,  "ASIOSTInt32MSB20" },
                                                                {  ASIOSTInt32MSB24,  "ASIOSTInt32MSB24" },
                                                                {    ASIOSTInt16LSB,    "ASIOSTInt16LSB" },
                                                                {    ASIOSTInt24LSB,    "ASIOSTInt24LSB" },
                                                                {    ASIOSTInt32LSB,    "ASIOSTInt32LSB" },
                                                                {  ASIOSTFloat32LSB,  "ASIOSTFloat32LSB" },
                                                                {  ASIOSTFloat64LSB,  "ASIOSTFloat64LSB" },
                                                                {  ASIOSTInt32LSB16,  "ASIOSTInt32LSB16" },
                                                                {  ASIOSTInt32LSB18,  "ASIOSTInt32LSB18" },
                                                                {  ASIOSTInt32LSB20,  "ASIOSTInt32LSB20" },
                                                                {  ASIOSTInt32LSB24,  "ASIOSTInt32LSB24" },
                                                                { ASIOSTDSDInt8LSB1, "ASIOSTDSDInt8LSB1" },
                                                                { ASIOSTDSDInt8MSB1, "ASIOSTDSDInt8MSB1" },
                                                                { ASIOSTDSDInt8NER8, "ASIOSTDSDInt8NER8" },
        });
    }

    std::optional<std::size_t> GetASIOSampleSize(ASIOSampleType sampleType)
    {
        return ::dechamps_cpputil::Find(sampleType, std::initializer_list<std::pair<ASIOSampleType, std::size_t>>{
                                                        {   ASIOSTInt16MSB, 2U },
                                                        {   ASIOSTInt24MSB, 3U },
                                                        {   ASIOSTInt32MSB, 4U },
                                                        { ASIOSTFloat32MSB, 4U },
                                                        { ASIOSTFloat64MSB, 8U },
                                                        { ASIOSTInt32MSB16, 4U },
                                                        { ASIOSTInt32MSB18, 4U },
                                                        { ASIOSTInt32MSB20, 4U },
                                                        { ASIOSTInt32MSB24, 4U },
                                                        {   ASIOSTInt16LSB, 2U },
                                                        {   ASIOSTInt24LSB, 3U },
                                                        {   ASIOSTInt32LSB, 4U },
                                                        { ASIOSTFloat32LSB, 4U },
                                                        { ASIOSTFloat64LSB, 8U },
                                                        { ASIOSTInt32LSB16, 4U },
                                                        { ASIOSTInt32LSB18, 4U },
                                                        { ASIOSTInt32LSB20, 4U },
                                                        { ASIOSTInt32LSB24, 4U },
        });
    }

    std::string GetASIOFutureSelectorString(long selector)
    {
        return ::dechamps_cpputil::EnumToString(selector, {
                                                              {       kAsioEnableTimeCodeRead,       "EnableTimeCodeRead" },
                                                              {      kAsioDisableTimeCodeRead,      "DisableTimeCodeRead" },
                                                              {          kAsioSetInputMonitor,          "SetInputMonitor" },
                                                              {                kAsioTransport,                "Transport" },
                                                              {             kAsioSetInputGain,             "SetInputGain" },
                                                              {            kAsioGetInputMeter,            "GetInputMeter" },
                                                              {            kAsioSetOutputGain,            "SetOutputGain" },
                                                              {           kAsioGetOutputMeter,           "GetOutputMeter" },
                                                              {          kAsioCanInputMonitor,          "CanInputMonitor" },
                                                              {              kAsioCanTimeInfo,              "CanTimeInfo" },
                                                              {              kAsioCanTimeCode,              "CanTimeCode" },
                                                              {             kAsioCanTransport,             "CanTransport" },
                                                              {             kAsioCanInputGain,             "CanInputGain" },
                                                              {            kAsioCanInputMeter,            "CanInputMeter" },
                                                              {            kAsioCanOutputGain,            "CanOutputGain" },
                                                              {           kAsioCanOutputMeter,           "CanOutputMeter" },
                                                              {              kAsioOptionalOne,              "OptionalOne" },
                                                              {              kAsioSetIoFormat,              "SetIoFormat" },
                                                              {              kAsioGetIoFormat,              "GetIoFormat" },
                                                              {            kAsioCanDoIoFormat,            "CanDoIoFormat" },
                                                              {        kAsioCanReportOverload,        "CanReportOverload" },
                                                              { kAsioGetInternalBufferSamples, "GetInternalBufferSamples" },
        });
    }

    std::string GetASIOMessageSelectorString(long selector)
    {
        return ::dechamps_cpputil::EnumToString(selector, {
                                                              {    kAsioSelectorSupported,    "kAsioSelectorSupported" },
                                                              {        kAsioEngineVersion,        "kAsioEngineVersion" },
                                                              {         kAsioResetRequest,         "kAsioResetRequest" },
                                                              {     kAsioBufferSizeChange,     "kAsioBufferSizeChange" },
                                                              {        kAsioResyncRequest,        "kAsioResyncRequest" },
                                                              {     kAsioLatenciesChanged,     "kAsioLatenciesChanged" },
                                                              {     kAsioSupportsTimeInfo,     "kAsioSupportsTimeInfo" },
                                                              {     kAsioSupportsTimeCode,     "kAsioSupportsTimeCode" },
                                                              {           kAsioMMCCommand,           "kAsioMMCCommand" },
                                                              { kAsioSupportsInputMonitor, "kAsioSupportsInputMonitor" },
                                                              {    kAsioSupportsInputGain,    "kAsioSupportsInputGain" },
                                                              {   kAsioSupportsInputMeter,   "kAsioSupportsInputMeter" },
                                                              {   kAsioSupportsOutputGain,   "kAsioSupportsOutputGain" },
                                                              {  kAsioSupportsOutputMeter,  "kAsioSupportsOutputMeter" },
                                                              {             kAsioOverload,             "kAsioOverload" },
        });
    }

    std::string GetAsioTimeInfoFlagsString(unsigned long timeInfoFlags)
    {
        return ::dechamps_cpputil::BitfieldToString(timeInfoFlags, {
                                                                       {     kSystemTimeValid,     "kSystemTimeValid" },
                                                                       { kSamplePositionValid, "kSamplePositionValid" },
                                                                       {     kSampleRateValid,     "kSampleRateValid" },
                                                                       {          kSpeedValid,          "kSpeedValid" },
                                                                       {   kSampleRateChanged,   "kSampleRateChanged" },
                                                                       {  kClockSourceChanged,  "kClockSourceChanged" },
        });
    }

    std::string GetASIOTimeCodeFlagsString(unsigned long timeCodeFlags)
    {
        return ::dechamps_cpputil::BitfieldToString(timeCodeFlags, {
                                                                       {      kTcValid,      "kTcValid" },
                                                                       {    kTcRunning,    "kTcRunning" },
                                                                       {    kTcReverse,    "kTcReverse" },
                                                                       {    kTcOnspeed,    "kTcOnspeed" },
                                                                       {      kTcStill,      "kTcStill" },
                                                                       { kTcSpeedValid, "kTcSpeedValid" },
        });
    }

    std::string DescribeASIOTimeInfo(const AsioTimeInfo& asioTimeInfo)
    {
        std::stringstream result;
        result << "ASIO time info with speed " << asioTimeInfo.speed << ", system time "
               << ASIOToInt64(asioTimeInfo.systemTime) << ", sample position "
               << ASIOToInt64(asioTimeInfo.samplePosition) << ", sample rate "
               << asioTimeInfo.sampleRate << " Hz, flags "
               << GetAsioTimeInfoFlagsString(asioTimeInfo.flags) << ", reserved "
               << ::dechamps_cpputil::Join(asioTimeInfo.reserved, " ", ::dechamps_cpputil::CharAsNumber());
        return result.str();
    }

    std::string DescribeASIOTimeCode(const ASIOTimeCode& asioTimeCode)
    {
        std::stringstream result;
        result << "ASIO time code with speed " << asioTimeCode.speed << ", samples "
               << ASIOToInt64(asioTimeCode.timeCodeSamples) << ", flags "
               << GetASIOTimeCodeFlagsString(asioTimeCode.flags) << ", future "
               << ::dechamps_cpputil::Join(asioTimeCode.future, " ", ::dechamps_cpputil::CharAsNumber());
        return result.str();
    }

    std::string DescribeASIOTime(const ASIOTime& asioTime)
    {
        std::stringstream result;
        result << "ASIO time with reserved " << ::dechamps_cpputil::Join(asioTime.reserved, " ") << ", time info ("
               << DescribeASIOTimeInfo(asioTime.timeInfo) << "), time code ("
               << DescribeASIOTimeCode(asioTime.timeCode) << ")";
        return result.str();
    }

}