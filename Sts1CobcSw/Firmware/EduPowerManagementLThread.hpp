#pragma once


#include <Sts1CobcSw/Firmware/StartupAndSpiSupervisorThread.hpp>
#include <Sts1CobcSw/Vocabulary/Time.hpp>

#include <strong_type/affine_point.hpp>
#include <strong_type/difference.hpp>
#include <strong_type/type.hpp>

#include <utility>


namespace sts1cobcsw
{
inline constexpr auto eduPowerManagementThreadStartDelay = 15 * s;


class EduPowerManagementLThread
{
public:
    static constexpr auto startTime =
        RodosTime(0) + totalStartupTestTimeout + eduPowerManagementThreadStartDelay;

    auto Initialize() -> void;
    [[nodiscard]] auto Execute() -> RodosTime;
};


auto ResetEdu() -> void;
}
