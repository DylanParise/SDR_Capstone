#ifndef SDR_CAPSTONE_MATHCONSTANTS_H
#define SDR_CAPSTONE_MATHCONSTANTS_H

// One shared definition of pi.
// M_PI is not part of standard C++ (MSVC needs _USE_MATH_DEFINES for it),
// so we define our own and use it everywhere.
namespace sdr {

constexpr double PI = 3.14159265358979323846;
constexpr float PI_F = static_cast<float>(PI);

}

#endif //SDR_CAPSTONE_MATHCONSTANTS_H
